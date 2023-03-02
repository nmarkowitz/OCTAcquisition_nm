#ifndef WIDGETPHASEVIEW_H
#define WIDGETPHASEVIEW_H

#include <QFrame>

namespace Ui {
class WidgetPhaseView;
}

class WidgetPhaseView : public QFrame
{
    Q_OBJECT

public:
    explicit WidgetPhaseView(QWidget *parent = 0);
    ~WidgetPhaseView();

public slots:
    void SetPhaseData(float *processed, int nsize_in, int frame_number);

private:
    Ui::WidgetPhaseView *ui;
};

#endif // WIDGETPHASEVIEW_H
