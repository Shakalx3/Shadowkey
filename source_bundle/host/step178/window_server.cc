#include "window_server.h"
#include <w32std.h>
#include <e32keys.h>
#include <EGL/egl.h>
#include "model.h"
namespace {
using shadowkey_gui::Layout; using shadowkey_gui::Model; using shadowkey_gui::Rect;
TRect NativeRect(const Rect&r){return TRect(r.x,r.y,r.x+r.width,r.y+r.height);}
void Fill(CWindowGc*gc,const Rect&r,TUint c){gc->SetBrushColor(TRgb(c));gc->DrawRect(NativeRect(r));}
void Draw(CWindowGc*gc,const Layout&l,const Model&m){
 gc->SetPenStyle(CGraphicsContext::ENullPen);gc->SetBrushStyle(CGraphicsContext::ESolidBrush);
 Fill(gc,{0,0,l.width,l.height},0x00151b28);
 const TUint on=0x00e7c56b,off=0x004b9b78;
 Fill(gc,l.up,m.up()?on:off);Fill(gc,l.down,m.down()?on:off);
 Fill(gc,l.left,m.left()?on:off);Fill(gc,l.right,m.right()?on:off);
 TUint c=0x008fa6c7;
 if(m.tested()) c=m.result()==1?0x0000d060:(m.result()==2?0x00e03030:0x00e08030);
 Fill(gc,l.center,c);Fill(gc,l.exit,0x00b94f5d);
 Fill(gc,{l.exit.x+l.exit.width/2-2,l.exit.y+8,4,l.exit.height-16},0x00ffffff);
}
bool ExitKey(TInt k){return k==EKeyEscape||k==EKeyBackspace;}
bool SelectKey(TInt k){return k==EKeyEnter||k==EKeyDevice3;}
bool Direction(TInt k,Model&m){switch(k){case EKeyUpArrow:m.PressUp();return true;case EKeyDownArrow:m.PressDown();return true;case EKeyLeftArrow:m.PressLeft();return true;case EKeyRightArrow:m.PressRight();return true;default:return false;}}
TInt TestConfig(){
 EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY); EGLint major=0,minor=0;
 if(d==EGL_NO_DISPLAY||eglInitialize(d,&major,&minor)!=EGL_TRUE)return 2;
 const EGLint attrs[]={EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_NONE};
 EGLConfig config=0; EGLint count=0;
 const EGLBoolean ok=eglChooseConfig(d,attrs,&config,1,&count);
 return ok==EGL_TRUE&&count>0?1:3;
}
TInt RunWindow(RWsSession&s,CWsScreenDevice&screen,CWindowGc&gc){
 const TSize size=screen.SizeInPixels();
 if(size.iWidth<120||size.iHeight<160||size.iWidth>8192||size.iHeight>8192)return KErrNotSupported;
 RWindowGroup group(s);TInt err=group.Construct(1,ETrue);if(err!=KErrNone)return err;
 RWindow window(s);err=window.Construct(group,2);if(err!=KErrNone){group.Close();return err;}
 const Layout layout=shadowkey_gui::MakeLayout(size.iWidth,size.iHeight);Model model;
 group.SetOrdinalPosition(0);group.EnableReceiptOfFocus(ETrue);window.SetExtent(TPoint(0,0),size);window.SetVisible(ETrue);window.Activate();
 TRequestStatus events,redraws;s.EventReady(&events);s.RedrawReady(&redraws);window.Invalidate();s.Flush();
 while(model.running()){
  if(events==KRequestPending&&redraws==KRequestPending)User::WaitForAnyRequest();
  if(events!=KRequestPending){if(events.Int()!=KErrNone){err=events.Int();break;}TWsEvent e;s.GetEvent(e);
   if(e.Type()==EEventKey){TInt k=e.Key()->iCode;if(ExitKey(k))model.Exit();else if(SelectKey(k)&&!model.tested())model.SetResult(TestConfig());else Direction(k,model);if(model.running())window.Invalidate();}
   if(model.running())s.EventReady(&events);
  }
  if(redraws!=KRequestPending){if(redraws.Int()!=KErrNone){err=redraws.Int();break;}TWsRedrawEvent r;s.GetRedraw(r);
   if(r.Handle()==2){window.BeginRedraw(r.Rect());gc.Activate(window);Draw(&gc,layout,model);gc.Deactivate();window.EndRedraw();}
   if(model.running())s.RedrawReady(&redraws);
  }s.Flush();
 }
 s.EventReadyCancel();s.RedrawReadyCancel();if(events==KRequestPending)User::WaitForRequest(events);if(redraws==KRequestPending)User::WaitForRequest(redraws);
 window.Close();group.Close();s.Flush();return err;
}
}
int GuiWindowServerMain(){CTrapCleanup*cleanup=CTrapCleanup::New();if(!cleanup)return KErrNoMemory;RWsSession s;TInt result=s.Connect();if(result==KErrNone){CWsScreenDevice screen(s);result=screen.Construct();if(result==KErrNone){CWindowGc gc(&screen);result=gc.Construct();if(result==KErrNone)result=RunWindow(s,screen,gc);}s.Close();}delete cleanup;return result;}

// Step178 intentionally stops after eglChooseConfig; no native window or context API is called.
