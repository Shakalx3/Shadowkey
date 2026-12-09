#include "window_server.h"
#include <w32std.h>
#include <e32keys.h>
#include <EGL/egl.h>
#include "model.h"

namespace {
using shadowkey_gui::Layout;
using shadowkey_gui::Model;
using shadowkey_gui::Rect;

TRect NativeRect(const Rect& r) { return TRect(r.x, r.y, r.x+r.width, r.y+r.height); }
void Fill(CWindowGc* gc, const Rect& r, TUint color) {
  gc->SetBrushColor(TRgb(color));
  gc->DrawRect(NativeRect(r));
}
TUint SegmentColor(bool active) { return active ? 0x00e7c56b : 0x004b9b78; }
TUint EglStageColor(int stage) {
  switch(stage) {
    case 1: return 0x00e03030; // display/init failed
    case 2: return 0x00e08030; // no matching config
    case 3: return 0x00e0c030; // window surface failed
    case 4: return 0x003080e0; // context failed
    case 5: return 0x00a050c0; // make-current failed
    case 6: return 0x0000d060; // make-current succeeded
    default: return 0x008fa6c7;
  }
}
void Draw(CWindowGc* gc, const Layout& layout, const Model& model) {
  gc->SetPenStyle(CGraphicsContext::ENullPen);
  gc->SetBrushStyle(CGraphicsContext::ESolidBrush);
  Fill(gc, {0,0,layout.width,layout.height}, 0x00151b28);
  Fill(gc, layout.up, SegmentColor(model.up()));
  Fill(gc, layout.down, SegmentColor(model.down()));
  Fill(gc, layout.left, SegmentColor(model.left()));
  Fill(gc, layout.right, SegmentColor(model.right()));
  Fill(gc, layout.center, model.egl_tested() ? EglStageColor(model.egl_stage()) : 0x008fa6c7);
  Fill(gc, layout.exit, 0x00b94f5d);
  Fill(gc, {layout.exit.x+layout.exit.width/2-2,layout.exit.y+8,4,layout.exit.height-16}, 0x00ffffff);
}
bool IsExitKey(TInt key) { return key == EKeyEscape || key == EKeyBackspace; }
bool IsSelectKey(TInt key) { return key == EKeyEnter || key == EKeyDevice3; }
bool HandleDirection(TInt key, Model& model) {
  switch(key) {
    case EKeyUpArrow: model.PressUp(); return true;
    case EKeyDownArrow: model.PressDown(); return true;
    case EKeyLeftArrow: model.PressLeft(); return true;
    case EKeyRightArrow: model.PressRight(); return true;
    default: return false;
  }
}

// Stage numbers are deliberately visible in the center square:
// 1=display/init, 2=config, 3=window surface, 4=context, 5=make-current failed, 6=success.
TInt RunEglTest(RWindow& window) {
  EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
  EGLint major = 0, minor = 0;
  if(display == EGL_NO_DISPLAY || eglInitialize(display, &major, &minor) != EGL_TRUE)
    return 1;

  const EGLint configAttrs[] = { EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_NONE };
  EGLConfig config = 0;
  EGLint configCount = 0;
  if(eglChooseConfig(display, configAttrs, &config, 1, &configCount) != EGL_TRUE ||
     configCount < 1)
    return 2;

  EGLSurface surface = eglCreateWindowSurface(
      display, config, reinterpret_cast<EGLNativeWindowType>(&window), nullptr);
  if(surface == EGL_NO_SURFACE) return 3;

  const EGLint contextAttrs[] = { EGL_NONE };
  EGLContext context = eglCreateContext(display, config, EGL_NO_CONTEXT, contextAttrs);
  if(context == EGL_NO_CONTEXT) return 4;

  if(eglMakeCurrent(display, surface, surface, context) != EGL_TRUE) return 5;
  return 6;
}

TInt RunWindow(RWsSession& session, CWsScreenDevice& screen, CWindowGc& gc) {
  const TSize size=screen.SizeInPixels();
  if(size.iWidth<120 || size.iHeight<160 || size.iWidth>8192 || size.iHeight>8192) return KErrNotSupported;
  RWindowGroup group(session);
  TInt err=group.Construct(1,ETrue);
  if(err!=KErrNone) return err;
  RWindow window(session);
  err=window.Construct(group,2);
  if(err!=KErrNone){group.Close();return err;}
  const Layout layout=shadowkey_gui::MakeLayout(size.iWidth,size.iHeight);
  Model model;
  group.SetOrdinalPosition(0);
  group.EnableReceiptOfFocus(ETrue);
  window.SetExtent(TPoint(0,0),size);
  window.SetVisible(ETrue);
  window.Activate();
  TRequestStatus events, redraws;
  session.EventReady(&events);
  session.RedrawReady(&redraws);
  window.Invalidate();
  session.Flush();
  while(model.running()) {
    if(events==KRequestPending && redraws==KRequestPending) User::WaitForAnyRequest();
    if(events!=KRequestPending) {
      if(events.Int()!=KErrNone){err=events.Int();break;}
      TWsEvent event;
      session.GetEvent(event);
      if(event.Type()==EEventKey) {
        const TInt key=event.Key()->iCode;
        if(IsExitKey(key)) model.Exit();
        else if(IsSelectKey(key) && !model.egl_tested()) model.SetEglStage(RunEglTest(window));
        else HandleDirection(key,model);
        if(model.running()) window.Invalidate();
      }
      if(model.running()) session.EventReady(&events);
    }
    if(redraws!=KRequestPending) {
      if(redraws.Int()!=KErrNone){err=redraws.Int();break;}
      TWsRedrawEvent redraw;
      session.GetRedraw(redraw);
      if(redraw.Handle()==2) {
        window.BeginRedraw(redraw.Rect());
        gc.Activate(window);
        Draw(&gc,layout,model);
        gc.Deactivate();
        window.EndRedraw();
      }
      if(model.running()) session.RedrawReady(&redraws);
    }
    session.Flush();
  }
  session.EventReadyCancel();
  session.RedrawReadyCancel();
  if(events==KRequestPending) User::WaitForRequest(events);
  if(redraws==KRequestPending) User::WaitForRequest(redraws);
  window.Close(); group.Close(); session.Flush();
  return err;
}
}
int GuiWindowServerMain() {
  CTrapCleanup* cleanup=CTrapCleanup::New();
  if(!cleanup) return KErrNoMemory;
  RWsSession session;
  TInt result=session.Connect();
  if(result==KErrNone) {
    CWsScreenDevice screen(session);
    result=screen.Construct();
    if(result==KErrNone) {
      CWindowGc gc(&screen);
      result=gc.Construct();
      if(result==KErrNone) result=RunWindow(session,screen,gc);
    }
    session.Close();
  }
  delete cleanup;
  return result;
}
