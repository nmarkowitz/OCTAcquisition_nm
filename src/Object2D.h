#ifndef OBJECT2D_H
#define OBJECT2D_H

#include <QObject>
#include <vtkSmartPointer.h>
#include <vtkCoordinate.h>
#include <vtkRenderer.h>

class Object2D : public QObject
{
    Q_OBJECT
public:
    explicit Object2D(vtkRenderer* renderer, QObject *parent = 0);
    ~Object2D();

    virtual int HitArea(int x, int y) { return -1; }
    virtual bool GrabAt(int x, int y) { return false; }
    virtual void MoveTo(int x, int y) {}
    virtual void Release() {}

    void SetZValue(double val)
    {
        m_dZValue = val;
    }

signals:
    void Modified();

public slots:
    virtual void UpdateActor() {}

protected:
    vtkRenderer* m_renderer;
    vtkSmartPointer<vtkCoordinate>  m_coord;
    double      m_dZValue;

};

#endif // OBJECT2D_H
