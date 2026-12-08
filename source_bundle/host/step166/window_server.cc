#include "window_server.h"
#include <w32std.h>
#include "async_bridge.h"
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
void Draw(CWindowGc* gc, const Layout& layout, bool pulse) {
  gc->SetPenStyle(CGraphicsContext::ENullPen);
  gc->SetBrushStyle(CGraphicsContext::ESolidBrush);
  Fill(gc, {0,0,layout.width,layout.height}, 0x00151b28);
  const int cx=layout.width/2, cy=layout.height/2;
  Fill(gc, {cx-52,cy-42,104,10}, 0x004b9b78);
  Fill(gc, {cx-52,cy-32,10,74}, 0x004b9b78);
  Fill(gc, {cx+42,cy-32,10,74}, 0x004b9b78);
  Fill(gc, {cx-52,cy+32,104,10}, 0x004b9b78);
  Fill(gc, {cx-24,cy-10,48,8}, pulse ? 0x00e7c56b : 0x008fa6c7);
  Fill(gc, {cx-24,cy+2,48,8}, 0x008fa6c7);
  Fill(gc, layout.exit, 0x00b94f5d);
  Fill(gc, {layout.exit.x+layout.exit.width/2-2,layout.exit.y+8,4,layout.exit.height-16}, 0x00ffffff);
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
  GuiAsync* async=GuiAsyncCreate();
  if(!async){window.Close();group.Close();return KErrNoMemory;}
  err=GuiAsyncOpen(async);
  if(err!=KErrNone){GuiAsyncDestroy(async);window.Close();group.Close();return err;}
  bool pulse=false;
  group.SetOrdinalPosition(0);
  window.SetExtent(TPoint(0,0),size);
  window.SetVisible(ETrue);
  window.Activate();
  TRequestStatus events, redraws;
  session.EventReady(&events);
  session.RedrawReady(&redraws);
  window.Invalidate();
  session.Flush();
  while(model.running()) {
    const int due=GuiAsyncDispatch(async);
    if(due<0){err=due;break;}
    if(due>0){pulse=true;window.Invalidate();}
    if(due==0 && events==KRequestPending && redraws==KRequestPending) GuiAsyncPark(async);
    if(events!=KRequestPending) {
      if(events.Int()!=KErrNone){err=events.Int();break;}
      TWsEvent event;
      session.GetEvent(event);
      if(event.Handle()==2 && event.Type()==EEventPointer &&
         event.Pointer()->iType==TPointerEvent::EButton1Down) {
        const TPoint p=event.Pointer()->iPosition;
        if(model.Tap(layout,p.iX,p.iY)){GuiAsyncCancel(async);window.Invalidate();}
        else if(p.iY<layout.exit.y){pulse=false;GuiAsyncSchedule(async);window.Invalidate();}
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
        Draw(&gc,layout,pulse);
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
  GuiAsyncDestroy(async);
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
