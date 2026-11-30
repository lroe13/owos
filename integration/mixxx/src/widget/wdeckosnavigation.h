#pragma once

#include <QVector>
#include "widget/wwidget.h"

class ControlProxy;
class QPushButton;
class QDomNode;
class SkinContext;

// Touch navigation shares category/page state across the Browser and Sources.
// Library owns category routing; this widget never replaces its track model.
class WDeckOSNavigation final : public WWidget {
    Q_OBJECT
  public:
    explicit WDeckOSNavigation(QWidget* parent = nullptr);
    void setup(const QDomNode& node, const SkinContext& context);
    bool hasCategoryFocus() const;
    void focusSelectedCategory();
    void moveCategoryFocus(int steps);
    void activateFocusedCategory();

  signals:
    void categoryRequested(const QString& category);

  private:
    void updateSelection();
    ControlProxy* m_category;
    ControlProxy* m_page;
    QVector<QPushButton*> m_buttons;
};
