#ifndef WINDOWMAPVIEW_H
#define WINDOWMAPVIEW_H

#include <QWidget>

namespace Ui {
class WindowMapView;
}

class WindowMapView : public QWidget
{
    Q_OBJECT

public:
    explicit WindowMapView(QWidget *parent = 0);
    ~WindowMapView();

public slots:
    void LoadMaps(const QString& fn_aip, const QString& fn_mip);

private:
    Ui::WindowMapView *ui;
};

#endif // WINDOWMAPVIEW_H
