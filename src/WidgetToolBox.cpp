#include "WidgetToolBox.h"
#include <QLayout>

ToolBoxTitleBar::ToolBoxTitleBar(const QString &text, QWidget *parent) :
    QLabel(text, parent), m_bExpanded(true)
{
    this->setFrameShape(QFrame::Panel);
    this->setFrameShadow(QFrame::Raised);
    setStyleSheet("padding: 3px");
    m_strTitle = text;
    UpdateTitle();
}

void ToolBoxTitleBar::mousePressEvent(QMouseEvent *ev)
{
    m_bExpanded = !m_bExpanded;
    emit Expanded(m_bExpanded);
    UpdateTitle();
}

void ToolBoxTitleBar::UpdateTitle()
{
    if (m_bExpanded)
        setText(QString("<img src=\":/resource/triangle_on.png\"/>%1").arg(m_strTitle));
    else
        setText(QString("<img src=\":/resource/triangle_off.png\"/>%1").arg(m_strTitle));
}

WidgetToolBox::WidgetToolBox(QWidget *parent) :
    QWidget(parent)
{
    mainLayout = new QVBoxLayout();
    mainLayout->setMargin(0);
    this->setLayout(mainLayout);
    mainLayout->addStretch(2);
}

void WidgetToolBox::AddWidget(const QString &title, QWidget *w)
{
    ToolBoxTitleBar* tbar = new ToolBoxTitleBar(title, this);
    mainLayout->insertWidget(mainLayout->count()-1, tbar);
    mainLayout->insertWidget(mainLayout->count()-1, w, 0);
    connect(tbar, SIGNAL(Expanded(bool)), w, SLOT(setVisible(bool)));
}
