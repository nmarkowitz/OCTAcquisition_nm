#include "Object2DRectangle.h"

Object2DRectangle::Object2DRectangle(vtkRenderer* renderer, QObject* parent) : Object2D(renderer, parent)
{
    m_rect = QRectF(0, 0, 1, 1);
    m_nGrabbedSide = -1;
}

Object2DRectangle::~Object2DRectangle()
{

}

void Object2DRectangle::SetRect(int x, int y, int w, int h)
{
    m_coord->SetValue(x, y, 0);
    double top_left[3], bottom_right[3];
    memcpy(top_left, m_coord->GetComputedWorldValue(m_renderer), sizeof(double)*3);
    m_coord->SetValue(x+w, y+h, 0);
    memcpy(bottom_right, m_coord->GetComputedWorldValue(m_renderer), sizeof(double)*3);
    m_rect.setTopLeft(QPointF(top_left[0], top_left[1]));
    m_rect.setBottomRight(QPointF(bottom_right[0], bottom_right[1]));
    UpdateActor();
}

void Object2DRectangle::SetRectInWorld(double x, double y, double w, double h)
{
    m_rect.setRect(x, y, w, h);
    UpdateActor();
}

bool Object2DRectangle::GrabAt(int x, int y)
{
    m_coord->SetValue(x, y, 0);
    double pt[3];
    memcpy(pt, m_coord->GetComputedWorldValue(m_renderer), sizeof(double)*3);
 //   if (qAbs(pt[0]-m_rect.x()) <

    return false;
}

int Object2DRectangle::HitArea(int x, int y)
{

    return -1;
}

void Object2DRectangle::MoveTo(int x, int y)
{

}

void Object2DRectangle::Release()
{

}

void Object2DRectangle::UpdateActor()
{

}
