#include "Object2D.h"

Object2D::Object2D(vtkRenderer* renderer, QObject *parent) : QObject(parent), m_renderer(renderer), m_dZValue(0)
{
    m_coord = vtkSmartPointer<vtkCoordinate>::New();
    m_coord->SetCoordinateSystemToViewport();
}

Object2D::~Object2D()
{

}

