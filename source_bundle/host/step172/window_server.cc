#include "window_server.h"
#include <w32std.h>
#include <e32keys.h>
#include "model.h"
#include <EGL/egl.h>
#include <GLES/gl.h>

// Keep one unresolved reference from each graphics import library in the E32 image.
// These pointers are never called or read; the test remains GDI-only at runtime.
__attribute__((used)) EGLDisplay (* volatile gStep172EglImportProbe)(EGLNativeDisplayType) = &eglGetDisplay;
__attribute__((used)) void (* volatile gStep172GlesImportProbe)(GLbitfield) = &glClear;

namespace {
EGLDisplay gStep172Display = EGL_NO_DISPLAY;
TBool gStep172DisplayAvailable = EFalse;
TBool gStep172TestDone = EFalse;
TBool gStep172FirstDrawDone = EFalse;

using shadowkey_gui::Layout;
using shadowkey_gui::Model;
using shadowkey_gui::Rect;

TRect NativeRect(const Rect& r) { return TRect(r.x, r.y, r.x+r.width, r.y+r.height); }
void Fill(CWindowGc* gc, const Rect& r, TUint color) {
  gc->SetBrushColor(TRgb(color));
  gc->DrawRect(NativeRect(r));
}
TUint SegmentColor(bool active) {
  return active ? 0x00e7c56b : 0x004b9b78;
}
void Draw(CWindowGc* gc, const Layout& layout, const Model& model) {
  gc->SetPenStyle(CGraphicsContext::ENullPen);
  gc->SetBrushStyle(CGraphicsContext::ESolidBrush);
  Fill(gc, {0,0,layout.width,layout.height}, 0x00151b28);
  Fill(gc, layout.up, SegmentColor(model.up()));
  Fill(gc, layout.down, SegmentColor(model.down()));
  Fill(gc, layout.left, SegmentColor(model.left()));
  Fill(gc, layout.right, SegmentColor(model.right()));
  Fill(gc, layout.center, model.center() ? 0x00f2f2f2 : 0x008fa6c7);
  Fill(gc, layout.exit, 0x00b94f5d);
  Fill(gc, {layout.exit.x+layout.exit.width/2-2,layout.exit.y+8,4,layout.exit.height-16}, 0x00ffffff);
  gc->SetPenStyle(CGraphicsContext::ESolidPen);
  gc->SetPenColor(TRgb(255,255,255));
  gc->SetBrushStyle(CGraphicsContext::ENullBrush);
  if (!gStep172TestDone)
    gc->DrawText(_L("CENTER: RUN EGL GET DISPLAY"), TPoint(8,24));
  else
    gc->DrawText(gStep172DisplayAvailable ? _L("EGL GET DISPLAY: OK") : _L("EGL GET DISPLAY: NO DISPLAY"), TPoint(8,24));
}
bool IsExitKey(TInt key) {
  return key == EKeyEscape || key == EKeyBackspace;
}
bool IsSelectKey(TInt key) {
  return key == EKeyEnter || key == EKeyDevice3;
}
bool HandleDirection(TInt key, Model& model) {
  switch(key) {
    case EKeyUpArrow: model.PressUp(); return true;
    case EKeyDownArrow: model.PressDown(); return true;
    case EKeyLeftArrow: model.PressLeft(); return true;
    case EKeyRightArrow: model.PressRight(); return true;
    default: return false;
  }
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
  // Defer the only EGL call until the GDI interface is already visible.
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
    if(events==KRequestPending && redraws==KRequestPending)
      User::WaitForAnyRequest();
    if(events!=KRequestPending) {
      if(events.Int()!=KErrNone){err=events.Int();break;}
      TWsEvent event;
      session.GetEvent(event);
      if(event.Type()==EEventKey) {
        const TInt key=event.Key()->iCode;
        if(IsExitKey(key)) model.Exit();
        else if(IsSelectKey(key)) {
          if (gStep172FirstDrawDone && !gStep172TestDone) {
            // Single EGL operation, deliberately invoked only after a successful GDI redraw.
            gStep172Display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
            gStep172DisplayAvailable = (gStep172Display != EGL_NO_DISPLAY);
            gStep172TestDone = ETrue;
          } else {
            model.Activate();
          }
        }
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
        gStep172FirstDrawDone = ETrue;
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
