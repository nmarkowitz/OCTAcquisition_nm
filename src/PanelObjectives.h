#ifndef PANELOBJECTIVES_H
#define PANELOBJECTIVES_H

#include <QFrame>

namespace Ui {
class PanelObjectives;
}

class PanelObjectives : public QFrame
{
    Q_OBJECT

public:
    explicit PanelObjectives(QWidget *parent = 0);
    ~PanelObjectives();

    int GetCurrentObjective();

signals:
    void ObjectiveChanged(int nSel);

private:
    Ui::PanelObjectives *ui;
};

#endif // PANELOBJECTIVES_H
