#ifndef INTERACTORCROP_H
#define INTERACTORCROP_H

#include "Interactor.h"

class InteractorCrop : public Interactor
{
    Q_OBJECT
public:
    InteractorCrop();
    ~InteractorCrop();

    bool ProcessMousePressEvent(QMouseEvent *event, RenderView *view);
    bool ProcessMouseReleaseEvent(QMouseEvent *event, RenderView *view);
    bool ProcessMouseMoveEvent(QMouseEvent *event, RenderView *view);


};

#endif // INTERACTORCROP_H
