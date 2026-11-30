#include <QApplication>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPushButton>
#include <QPointer>
#include <QWidget>
#include <memory>

#include "test/mixxxtest.h"
#include "widget/deckossearchkeyboard.h"
#include "widget/wsearchlineedit.h"

namespace {
class DeckOSSearchTest : public MixxxTest {
  protected:
    void SetUp() override {
        m_browser = std::make_unique<QWidget>();
        m_browser->setObjectName(QStringLiteral("BrowserPage"));
        m_browser->resize(800, 448);
        m_row = new QWidget(m_browser.get());
        m_row->setGeometry(156, 0, 644, 36);
        m_search = new WSearchLineEdit(m_row, config());
        m_search->setObjectName(QStringLiteral("BrowserSearch"));
        m_search->setGeometry(0, 0, 556, 36);
        configureDeckOSSearch(m_search);
        QObject::connect(m_search, &WSearchLineEdit::search, m_browser.get(), [this](const QString& text) {
            m_lastQuery = text;
            ++m_searchCount;
        });
        m_browser->show();
        QApplication::processEvents();
    }

    void TearDown() override {
        m_browser.reset();
        QApplication::processEvents();
    }

    void click(const char* name) {
        auto* button = m_browser->findChild<QPushButton*>(QString::fromLatin1(name));
        ASSERT_NE(button, nullptr) << name;
        ASSERT_TRUE(button->isEnabled()) << name;
        button->click();
        QApplication::processEvents();
    }

    QWidget* panel() {
        return m_browser->findChild<QWidget*>(QStringLiteral("DeckOSSearchKeyboard"));
    }

    std::unique_ptr<QWidget> m_browser;
    QWidget* m_row = nullptr;
    WSearchLineEdit* m_search = nullptr;
    QString m_lastQuery;
    int m_searchCount = 0;
};

TEST_F(DeckOSSearchTest, FocusDoesNotOpenButTouchAndToggleDo) {
    ASSERT_NE(panel(), nullptr);
    EXPECT_FALSE(panel()->isVisible());
    m_search->lineEdit()->setFocus();
    QApplication::processEvents();
    EXPECT_FALSE(panel()->isVisible());
    QMouseEvent press(QEvent::MouseButtonPress, QPointF(10, 10),
            Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(m_search->lineEdit(), &press);
    QApplication::processEvents();
    EXPECT_TRUE(panel()->isVisible());
    EXPECT_TRUE(m_browser->rect().contains(panel()->geometry()));
    click("SearchKeyboardToggle");
    EXPECT_FALSE(panel()->isVisible());
    click("SearchKeyboardToggle");
    EXPECT_TRUE(panel()->isVisible());
    for (auto* key : panel()->findChildren<QPushButton*>()) {
        EXPECT_EQ(key->focusPolicy(), Qt::NoFocus);
    }
}

TEST_F(DeckOSSearchTest, NativeEditingSupportsLettersNumbersPunctuationAndDone) {
    click("SearchKeyboardToggle");
    click("SearchKey0"); // q
    click("SearchKeyShift");
    click("SearchKey10"); // A
    click("SearchKeyboardMode");
    click("SearchKey0"); // 1
    click("SearchKey18"); // :
    click("SearchKey19"); // backspace
    click("SearchKeyboardSpace");
    EXPECT_QSTRING_EQ(QStringLiteral("qA1 "), m_search->lineEdit()->text());
    click("SearchKeyboardDone");
    EXPECT_FALSE(panel()->isVisible());
    EXPECT_QSTRING_EQ(QStringLiteral("qA1 "), m_search->lineEdit()->text());
    EXPECT_GT(m_searchCount, 0);
    EXPECT_QSTRING_EQ(QStringLiteral("qA1 "), m_lastQuery);
}

TEST_F(DeckOSSearchTest, CancelRestoresQueryAndSelectionThroughNativeSearch) {
    m_search->lineEdit()->setText(QStringLiteral("bpm:128"));
    m_search->lineEdit()->setFocus();
    m_search->lineEdit()->setSelection(0, 3);
    click("SearchKeyboardToggle");
    click("SearchKeyboardClear");
    click("SearchKey0");
    EXPECT_QSTRING_EQ(QStringLiteral("q"), m_search->lineEdit()->text());
    click("SearchKeyboardCancel");
    EXPECT_QSTRING_EQ(QStringLiteral("bpm:128"), m_search->lineEdit()->text());
    EXPECT_QSTRING_EQ(QStringLiteral("bpm:128"), m_lastQuery);
    EXPECT_QSTRING_EQ(QStringLiteral("bpm"), m_search->lineEdit()->selectedText());
    EXPECT_FALSE(panel()->isVisible());
}

TEST_F(DeckOSSearchTest, HidingCategoryDoesNotRestoreAnOldQueryOrReopenOnFocus) {
    m_search->lineEdit()->setText(QStringLiteral("original"));
    click("SearchKeyboardToggle");
    click("SearchKeyboardClear");
    click("SearchKey0");
    m_row->hide();
    QApplication::processEvents();
    EXPECT_FALSE(panel()->isVisible());
    EXPECT_QSTRING_EQ(QStringLiteral("q"), m_search->lineEdit()->text());
    m_search->slotRestoreSearch(QStringLiteral("other category"));
    m_row->show();
    m_search->lineEdit()->setFocus();
    QApplication::processEvents();
    EXPECT_FALSE(panel()->isVisible());
    EXPECT_QSTRING_EQ(QStringLiteral("other category"), m_search->lineEdit()->text());
}

TEST_F(DeckOSSearchTest, LongQueryCanBeClearedAndCancelledWithoutTruncation) {
    const QString original(4096, QChar('x'));
    m_search->lineEdit()->setText(original);
    click("SearchKeyboardToggle");
    click("SearchKeyboardClear");
    EXPECT_TRUE(m_search->lineEdit()->text().isEmpty());
    click("SearchKeyboardCancel");
    EXPECT_QSTRING_EQ(original, m_search->lineEdit()->text());
    click("SearchKeyboardToggle");
    click("SearchKeyboardClear");
    click("SearchKeyboardDone");
    EXPECT_TRUE(m_search->lineEdit()->text().isEmpty());
    EXPECT_TRUE(m_lastQuery.isEmpty());
}

TEST_F(DeckOSSearchTest, DeletingSearchDestroysItsBrowserOwnedPanelAndToggle) {
    click("SearchKeyboardToggle");
    QPointer<QWidget> panelGuard(panel());
    QPointer<QPushButton> toggleGuard(m_browser->findChild<QPushButton*>(
            QStringLiteral("SearchKeyboardToggle")));
    delete m_search;
    m_search = nullptr;
    QApplication::processEvents();
    EXPECT_TRUE(panelGuard.isNull());
    EXPECT_TRUE(toggleGuard.isNull());
}

TEST_F(DeckOSSearchTest, ConfiguringTwiceDoesNotDuplicateControls) {
    configureDeckOSSearch(m_search);
    EXPECT_EQ(m_browser->findChildren<QPushButton*>(
                      QStringLiteral("SearchKeyboardToggle")).size(), 1);
    EXPECT_EQ(m_browser->findChildren<QWidget*>(
                      QStringLiteral("DeckOSSearchKeyboard")).size(), 1);
}
} // namespace
