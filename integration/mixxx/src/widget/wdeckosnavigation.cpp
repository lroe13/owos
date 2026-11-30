#include "widget/wdeckosnavigation.h"

#include <QApplication>
#include <QPushButton>
#include <QStringList>

#include "control/controlproxy.h"
#include "moc_wdeckosnavigation.cpp"

WDeckOSNavigation::WDeckOSNavigation(QWidget* parent)
        : WWidget(parent),
          m_category(new ControlProxy("[DeckOS]", "category", this)),
          m_page(new ControlProxy("[DeckOS]", "page", this)) {
    setObjectName("DeckOSNavigation");
    setStyleSheet("#DeckOSNavigation { background:#191e24; }"
                  "QPushButton { color:#edf0f4; background:transparent; border:0;"
                  "border-radius:3px; text-align:left; padding-left:10px;"
                  "font-size:18px; font-weight:normal; }"
                  "QPushButton:checked { background:#2b5d8c; font-weight:bold; }"
                  "QPushButton:pressed { background:#284f80; }"
                  "QPushButton:focus { border:1px solid #edf0f4; }");
    const QStringList categories = {"Sources", "Playlists", "Artists", "Albums",
            "Tracks", "Folders", "History", "Search"};
    for (int index = 0; index < categories.size(); ++index) {
        const QString category = categories.at(index);
        auto* button = new QPushButton(category, this);
        button->setGeometry(4, 6 + index * 46, 147, 42);
        button->setCheckable(true);
        m_buttons.append(button);
        connect(button, &QPushButton::clicked, this, [this, index, category] {
            m_category->set(index);
            m_page->set(index == 0 ? 3 : 1);
            updateSelection();
            emit categoryRequested(category);
        });
    }
    m_category->connectValueChanged(this, [this](double) { updateSelection(); });
    m_page->connectValueChanged(this, [this](double) { updateSelection(); });
    updateSelection();
}

void WDeckOSNavigation::setup(const QDomNode&, const SkinContext&) {
    updateSelection();
}

void WDeckOSNavigation::updateSelection() {
    // Opening Sources from the bottom navigation also selects its category.
    const int selected = m_page->get() == 3 ? 0 : static_cast<int>(m_category->get());
    for (int index = 0; index < m_buttons.size(); ++index) {
        m_buttons.at(index)->setChecked(index == selected);
    }
}

bool WDeckOSNavigation::hasCategoryFocus() const {
    return m_buttons.contains(qobject_cast<QPushButton*>(QApplication::focusWidget()));
}

void WDeckOSNavigation::focusSelectedCategory() {
    const int selected = m_page->get() == 3 ? 0 : static_cast<int>(m_category->get());
    if (selected >= 0 && selected < m_buttons.size()) {
        m_buttons.at(selected)->setFocus(Qt::OtherFocusReason);
    }
}

void WDeckOSNavigation::moveCategoryFocus(int steps) {
    const int current = m_buttons.indexOf(qobject_cast<QPushButton*>(QApplication::focusWidget()));
    if (current < 0 || m_buttons.isEmpty()) {
        focusSelectedCategory();
        return;
    }
    const int count = m_buttons.size();
    const int next = (current + steps % count + count) % count;
    m_buttons.at(next)->setFocus(Qt::OtherFocusReason);
}

void WDeckOSNavigation::activateFocusedCategory() {
    auto* focused = qobject_cast<QPushButton*>(QApplication::focusWidget());
    if (m_buttons.contains(focused)) {
        focused->click();
    }
}
