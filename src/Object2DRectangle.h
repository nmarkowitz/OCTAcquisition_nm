#ifndef OBJECT2DRECTANGLE_H
#define OBJECT2DRECTANGLE_H

#include "Object2D.h"
#include <QRectF>
#include <vtkSmartPointer.h>

class vtkActor2D;

class Object2DRectangle : public Object2D
{
    Q_OBJECT
public:
    Object2DRectangle(vtkRenderer* render, QObject* parent = NULL);
    ~Object2DRectangle();

    void SetRect(int x, int y, int w, int h);
    void SetRectInWorld(double x, double y, double w, double h);

    int HitArea(int x, int y);
    bool GrabAt(int x, int y);
    void MoveTo(int x, int y);
    void Release();

public slots:
    void UpdateActor();

private:
    QRectF  m_rect;
    vtkSmartPointer<vtkActor2D> m_actor;
    int     m_nGrabbedSide;
};

#endif // OBJECT2DRECTANGLE_H
