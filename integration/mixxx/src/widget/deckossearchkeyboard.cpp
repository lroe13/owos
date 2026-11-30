#include "widget/deckossearchkeyboard.h"

#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPointer>
#include <QPushButton>
#include <QStringList>
#include <QTimer>
#include <QWidget>
#include <array>

#include "widget/wsearchlineedit.h"

namespace {
constexpr int kPanelHeight = 220;

class DeckOSSearchKeyboard final : public QObject {
  public:
    explicit DeckOSSearchKeyboard(WSearchLineEdit* search, QWidget* browser)
            : QObject(search), m_search(search), m_browser(browser) {
        m_panel = new QWidget(browser);
        m_panel->setObjectName(QStringLiteral("DeckOSSearchKeyboard"));
        m_panel->setAttribute(Qt::WA_StyledBackground, true);
        m_panel->setStyleSheet(QStringLiteral(
                "#DeckOSSearchKeyboard { background:#14171c; border-top:1px solid #343a44; }"
                "QPushButton { background:#252932; color:#edf0f4; border:1px solid #343a44;"
                "border-radius:3px; font-family:'DejaVu Sans'; font-size:20px; }"
                "QPushButton:pressed, QPushButton:checked { background:#2b5d8c; }"
                "QPushButton:disabled { color:#727985; }"
                "QPushButton#SearchKeyShift { font-size:13px; }"
                "QPushButton#SearchKeyboardDone { background:#2b5d8c; font-size:16px; }"
                "QPushButton#SearchKeyboardCancel, QPushButton#SearchKeyboardClear,"
                "QPushButton#SearchKeyboardMode { font-size:16px; }"));
        auto* layout = new QGridLayout(m_panel);
        layout->setContentsMargins(6, 6, 6, 6);
        layout->setSpacing(4);
        for (int index = 0; index < 30; ++index) {
            auto* key = new QPushButton(m_panel);
            key->setObjectName(QStringLiteral("SearchKey%1").arg(index));
            key->setFocusPolicy(Qt::NoFocus);
            key->setMinimumSize(0, 44);
            key->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            connect(key, &QPushButton::clicked, this, [this, index] { pressKey(index); });
            m_keys[index] = key;
            layout->addWidget(key, index / 10, index % 10);
        }
        m_keys[20]->setObjectName(QStringLiteral("SearchKeyShift"));
        m_keys[20]->setCheckable(true);
        auto* actions = new QHBoxLayout;
        actions->setSpacing(4);
        m_mode = action(QStringLiteral("123"), QStringLiteral("SearchKeyboardMode"), actions, 14,
                [this] { m_numeric = !m_numeric; updateKeys(); });
        action(QStringLiteral("SPACE"), QStringLiteral("SearchKeyboardSpace"), actions, 30,
                [this] { m_search->lineEdit()->insert(QStringLiteral(" ")); });
        action(QStringLiteral("CLEAR"), QStringLiteral("SearchKeyboardClear"), actions, 13,
                [this] { m_search->lineEdit()->clear(); });
        action(QStringLiteral("CANCEL"), QStringLiteral("SearchKeyboardCancel"), actions, 16,
                [this] { close(true); });
        action(QStringLiteral("DONE"), QStringLiteral("SearchKeyboardDone"), actions, 14,
                [this] { close(false); });
        layout->addLayout(actions, 3, 0, 1, 10);
        m_panel->hide();

        m_toggle = new QPushButton(QStringLiteral("KEYS"), search->parentWidget());
        m_toggle->setObjectName(QStringLiteral("SearchKeyboardToggle"));
        m_toggle->setFocusPolicy(Qt::NoFocus);
        m_toggle->setStyleSheet(QStringLiteral(
                "QPushButton { background:#252932; color:#edf0f4; border:1px solid #343a44;"
                "font:bold 13px 'DejaVu Sans'; } QPushButton:pressed { background:#2b5d8c; }"));
        connect(m_toggle, &QPushButton::clicked, this, [this] {
            if (m_panel->isVisible()) {
                close(false);
            } else {
                open();
            }
        });
        search->installEventFilter(this);
        search->lineEdit()->installEventFilter(this);
        browser->installEventFilter(this);
        search->parentWidget()->installEventFilter(this);
        updateKeys();
        position();
    }

    ~DeckOSSearchKeyboard() override {
        // These widgets belong to the browser tree, not the search widget.
        delete m_panel.data();
        delete m_toggle.data();
    }

  protected:
    bool eventFilter(QObject* watched, QEvent* event) override {
        if (watched == m_search->lineEdit() && event->type() == QEvent::MouseButtonPress &&
                static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton) {
            // Let QLineEdit place its cursor before showing the touch panel.
            QTimer::singleShot(0, this, [this] { open(); });
        }
        if (event->type() == QEvent::Hide &&
                (watched == m_search || watched == m_search->parentWidget() || watched == m_browser)) {
            // Category/page changes keep native per-view query restoration.
            // Only an explicit Cancel restores the editing session's query.
            hidePanel();
        }
        if (event->type() == QEvent::Resize || event->type() == QEvent::Show) {
            position();
        }
        return false;
    }

  private:
    template<typename Action>
    QPushButton* action(const QString& text, const QString& name,
            QHBoxLayout* layout, int stretch, Action callback) {
        auto* button = new QPushButton(text, m_panel);
        button->setObjectName(name);
        button->setFocusPolicy(Qt::NoFocus);
        button->setMinimumSize(0, 44);
        connect(button, &QPushButton::clicked, this, callback);
        layout->addWidget(button, stretch);
        return button;
    }

    void position() {
        if (!m_browser || !m_panel || !m_toggle) {
            return;
        }
        m_panel->setGeometry(0, qMax(0, m_browser->height() - kPanelHeight),
                m_browser->width(), kPanelHeight);
        auto* row = m_search->parentWidget();
        m_toggle->setGeometry(qMax(0, row->width() - 84), 0, 84, row->height());
        m_toggle->setVisible(m_search->isVisible());
        m_toggle->raise();
        if (m_panel->isVisible()) {
            m_panel->raise();
        }
    }

    void open() {
        if (!m_search->isVisible() || !m_search->isEnabled() || m_panel->isVisible()) {
            return;
        }
        auto* edit = m_search->lineEdit();
        m_original = edit->text();
        m_cursor = edit->cursorPosition();
        m_selection = edit->selectionStart();
        m_selectionLength = edit->selectedText().size();
        edit->setFocus(Qt::OtherFocusReason);
        m_panel->show();
        m_panel->raise();
        m_toggle->setText(QStringLiteral("HIDE"));
    }

    void hidePanel() {
        if (m_panel) {
            m_panel->hide();
        }
        if (m_toggle) {
            m_toggle->setText(QStringLiteral("KEYS"));
        }
    }

    void close(bool cancel) {
        auto* edit = m_search->lineEdit();
        if (cancel) {
            edit->setText(m_original);
            if (m_selection >= 0) {
                edit->setSelection(m_selection, m_selectionLength);
            } else {
                edit->setCursorPosition(m_cursor);
            }
        }
        // Invoke the pinned widget's own search action; it stops the debounce
        // timer and maintains its native query-emitted state. No global keys.
        QMetaObject::invokeMethod(m_search, "slotTriggerSearch", Qt::DirectConnection);
        hidePanel();
    }

    void updateKeys() {
        const QStringList letters = {"q", "w", "e", "r", "t", "y", "u", "i", "o", "p",
                "a", "s", "d", "f", "g", "h", "j", "k", "l", "⌫",
                "SHIFT", "z", "x", "c", "v", "b", "n", "m", "'", "-"};
        const QStringList symbols = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0",
                "@", "#", "$", "%", "&", "*", "(", ")", ":", "⌫",
                "SHIFT", ".", ",", "!", "?", "/", "+", "-", "=", ";"};
        m_characters = m_numeric ? symbols : letters;
        for (int index = 0; index < 30; ++index) {
            const QString text = m_upper && !m_numeric && index != 20
                    ? m_characters[index].toUpper() : m_characters[index];
            m_keys[index]->setText(text);
        }
        m_keys[20]->setEnabled(!m_numeric);
        m_keys[20]->setChecked(m_upper && !m_numeric);
        if (m_mode) {
            m_mode->setText(m_numeric ? QStringLiteral("ABC") : QStringLiteral("123"));
        }
    }

    void pressKey(int index) {
        auto* edit = m_search->lineEdit();
        if (index == 19) {
            edit->backspace();
        } else if (index == 20) {
            m_upper = !m_upper;
            updateKeys();
        } else {
            const QString text = m_upper && !m_numeric
                    ? m_characters[index].toUpper() : m_characters[index];
            edit->insert(text);
        }
    }

    WSearchLineEdit* m_search;
    QPointer<QWidget> m_browser;
    QPointer<QWidget> m_panel;
    QPointer<QPushButton> m_toggle;
    QPushButton* m_mode = nullptr;
    std::array<QPushButton*, 30> m_keys{};
    QStringList m_characters;
    QString m_original;
    int m_cursor = 0;
    int m_selection = -1;
    int m_selectionLength = 0;
    bool m_upper = false;
    bool m_numeric = false;
};
} // namespace

void configureDeckOSSearch(WSearchLineEdit* search) {
    if (!search || search->objectName() != QStringLiteral("BrowserSearch") ||
            search->property("deckOSSearchKeyboard").toBool()) {
        return;
    }
    QWidget* browser = search->parentWidget();
    while (browser && browser->objectName() != QStringLiteral("BrowserPage")) {
        browser = browser->parentWidget();
    }
    if (!browser) {
        return;
    }
    search->setProperty("deckOSSearchKeyboard", true);
    new DeckOSSearchKeyboard(search, browser);
}
