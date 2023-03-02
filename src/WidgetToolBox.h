#ifndef WIDGETTOOLBOX_H
#define WIDGETTOOLBOX_H

#include <QWidget>
#include <QLabel>

class QVBoxLayout;

class ToolBoxTitleBar : public QLabel
{
    Q_OBJECT
public:
    explicit ToolBoxTitleBar(const QString &text, QWidget *parent=0);

    virtual void mousePressEvent(QMouseEvent *ev);

signals:
    void Clicked();
    void Expanded(bool bExpanded);

private:
    void UpdateTitle();

    bool m_bExpanded;
    QString m_strTitle;
};

class WidgetToolBox : public QWidget
{
    Q_OBJECT
public:
    explicit WidgetToolBox(QWidget *parent = 0);

signals:

public slots:
    void AddWidget(const QString& title, QWidget* w);

private:
    QVBoxLayout*    mainLayout;
};

#endif // WIDGETTOOLBOX_H
