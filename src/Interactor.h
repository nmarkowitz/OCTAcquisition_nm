/**
 * @file  Interactor.h
 * @brief Base Interactor class manage mouse and key input in render view.
 *
 */
/*
 * Original Author: Ruopeng Wang
 * CVS Revision Info:
 *    $Author: rpwang $
 *    $Date: 2013/02/28 20:35:34 $
 *    $Revision: 1.14 $
 *
 * Copyright © 2011 The General Hospital Corporation (Boston, MA) "MGH"
 *
 * Terms and conditions for use, reproduction, distribution and contribution
 * are found in the 'FreeSurfer Software License Agreement' contained
 * in the file 'LICENSE' found in the FreeSurfer distribution, and here:
 *
 * https://surfer.nmr.mgh.harvard.edu/fswiki/FreeSurferSoftwareLicense
 *
 * Reporting: freesurfer@nmr.mgh.harvard.edu
 *
 *
 */

#ifndef Interactor_h
#define Interactor_h

#include <QObject>
#include <QMouseEvent>
#include <QKeyEvent>

class vtkRenderer;
class RenderView;
class QEvent;
class QWheelEvent;
class QMouseEvent;
class QKeyEvent;

class Interactor : public QObject
{
  Q_OBJECT
public:
  Interactor( QObject* parent = NULL );
  virtual ~Interactor();

  int GetAction();
  void SetAction( int nAction );

  // return true if to have parent interactor continue processing the event
  // return false to stop event from further processing
  virtual bool ProcessMousePressEvent    ( QMouseEvent* event, RenderView* view );
  virtual bool ProcessMouseReleaseEvent  ( QMouseEvent* event, RenderView* view );
  virtual bool ProcessMouseMoveEvent    ( QMouseEvent* event, RenderView* view );
  virtual bool ProcessMouseWheelEvent   ( QWheelEvent* event, RenderView* view );
  virtual bool ProcessMouseEnterEvent   ( QEvent* event, RenderView* view );
  virtual bool ProcessMouseLeaveEvent   ( QEvent* event, RenderView* view );
  virtual bool ProcessKeyDownEvent      ( QKeyEvent* event, RenderView* view );
  virtual bool ProcessKeyUpEvent        ( QKeyEvent* event, RenderView* view );
  virtual void ProcessPostMouseMoveEvent( QMouseEvent* event, RenderView* view )
  {}
  virtual void ProcessPostMouseWheelEvent( QWheelEvent* event, RenderView* view )
  {}

  static void SetUseCommandControl(bool b);

protected:
  virtual void UpdateCursor( QEvent* event, QWidget* wnd );

  int  m_nDownPosX;
  int  m_nDownPosY;

  int  m_nAction;
  static Qt::KeyboardModifier CONTROL_MODIFIER;
  static Qt::Key CONTROL_KEY;
};

#endif
