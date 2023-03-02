#include "InteractorCrop.h"

InteractorCrop::InteractorCrop()
{

}

InteractorCrop::~InteractorCrop()
{

}

bool InteractorCrop::ProcessMousePressEvent(QMouseEvent *event, RenderView *view)
{
    return Interactor::ProcessMousePressEvent(event, view);
}

bool InteractorCrop::ProcessMouseReleaseEvent(QMouseEvent *event, RenderView *view)
{
    return Interactor::ProcessMouseReleaseEvent(event, view);
}

bool InteractorCrop::ProcessMouseMoveEvent(QMouseEvent *event, RenderView *view)
{
    return Interactor::ProcessMouseMoveEvent(event, view);
}
