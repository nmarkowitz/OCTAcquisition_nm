#ifndef MAPVIEW_H
#define MAPVIEW_H

#include "RenderView.h"

class MapView : public RenderView
{
    Q_OBJECT
public:
    explicit MapView(QWidget *parent = 0);

signals:

public slots:
    bool LoadFile(const QString& filename);
};

#endif // MAPVIEW_H
