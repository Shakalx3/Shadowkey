#include "window_server.h"
#include <w32std.h>
#include <e32keys.h>
#include <EGL/egl.h>
#include <e32std.h>
#include "model.h"
namespace {
using shadowkey_gui::Layout; using shadowkey_gui::Model; using shadowkey_gui::Rect;
TRect NativeRect(const Rect&r){return TRect(r.x,r.y,r.x+r.width,r.y+r.height);}
void Fill(CWindowGc*g,const Rect&r,TUint c){g->SetBrushColor(TRgb(c));g->DrawRect(NativeRect(r));}

void DrawDigit(CWindowGc*g,int x,int y,int digit){
 static const TUint8 masks[]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
 const TUint8 m=(digit>=0&&digit<=9)?masks[digit]:0;
 const TUint32 white=0x00ffffff;
 if(m&0x01)Fill(g,{x+2,y,4,2},white);
 if(m&0x02)Fill(g,{x+6,y+1,2,6},white);
 if(m&0x04)Fill(g,{x+6,y+8,2,6},white);
 if(m&0x08)Fill(g,{x+2,y+14,4,2},white);
 if(m&0x10)Fill(g,{x,y+8,2,6},white);
 if(m&0x20)Fill(g,{x,y+1,2,6},white);
 if(m&0x40)Fill(g,{x+2,y+7,4,2},white);
}
void DrawStageNumber(CWindowGc*g,const Rect&r,int stage){
 int value=stage>=0?stage:80+(-stage);
 if(value>99)value=99;
 const int x=r.x+(r.width-18)/2;
 const int y=r.y+(r.height-16)/2;
 DrawDigit(g,x,y,value/10);
 DrawDigit(g,x+10,y,value%10);
}

void Draw(CWindowGc*g,const Layout&l,const Model&m){
 g->SetPenStyle(CGraphicsContext::ENullPen);g->SetBrushStyle(CGraphicsContext::ESolidBrush);
 Fill(g,{0,0,l.width,l.height},0x00151b28);
 const TUint on=0x00e7c56b,off=0x004b9b78;
 Fill(g,l.up,m.up()?on:off);Fill(g,l.down,m.down()?on:off);Fill(g,l.left,m.left()?on:off);Fill(g,l.right,m.right()?on:off);
 Fill(g,l.center,0x00304050);DrawStageNumber(g,l.center,m.egl_tested()?m.egl_stage():0);
 Fill(g,l.exit,0x00b94f5d);Fill(g,{l.exit.x+l.exit.width/2-2,l.exit.y+8,4,l.exit.height-16},0x00ffffff);
}
bool IsExitKey(TInt k){return k==EKeyEscape||k==EKeyBackspace;}
bool IsSelectKey(TInt k){return k==EKeyEnter||k==EKeyDevice3;}
bool HandleDirection(TInt k,Model&m){switch(k){case EKeyUpArrow:m.PressUp();return true;case EKeyDownArrow:m.PressDown();return true;case EKeyLeftArrow:m.PressLeft();return true;case EKeyRightArrow:m.PressRight();return true;default:return false;}}
struct EglState { EGLDisplay display=EGL_NO_DISPLAY; EGLConfig config=0; EGLSurface surface=EGL_NO_SURFACE; EGLContext context=EGL_NO_CONTEXT; };
EglState gEgl;
RLibrary gGlesLibrary;
// Keep the already device-confirmed EGL imports static, but load the GLES DLL
// dynamically. Resolve one GLES ordinal per keypress; do not call GL yet.
// 1-4: proven EGL pbuffer sequence; 5: RLibrary::Load; 6-14: GLES ordinals.
// Step187 continues after a missing GLES export so later ordinals can still be tested.
const TInt KGlesOrdinals[]={117,118,142,146,162,194,243,449,556};
TInt ResolveNextGlesOrdinal(int completed){
 if(completed==4){
  _LIT(KGlesDll,"libgles_cm.dll");
  return gGlesLibrary.Load(KGlesDll)==KErrNone?5:-6;
 }
 const TInt index=completed-5;
 if(index<0||index>=9)return completed;
 return gGlesLibrary.Lookup(KGlesOrdinals[index])!=0?completed+1:-(7+index);
}
TInt RunNextEglStage(int completed){
 if(completed==0){
  gEgl.display=eglGetDisplay(EGL_DEFAULT_DISPLAY);
  EGLint major=0,minor=0;
  if(gEgl.display==EGL_NO_DISPLAY||eglInitialize(gEgl.display,&major,&minor)!=EGL_TRUE)return -1;
  const EGLint attrs[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_NONE}; EGLint count=0;
  if(eglChooseConfig(gEgl.display,attrs,&gEgl.config,1,&count)!=EGL_TRUE||count<1)return -2;
  return 1;
 }
 if(completed==1){
  const EGLint pbufferAttrs[]={EGL_WIDTH,128,EGL_HEIGHT,128,EGL_NONE};
  gEgl.surface=eglCreatePbufferSurface(gEgl.display,gEgl.config,pbufferAttrs);
  return gEgl.surface==EGL_NO_SURFACE?-3:2;
 }
 if(completed==2){
  const EGLint attrs[]={EGL_NONE};
  gEgl.context=eglCreateContext(gEgl.display,gEgl.config,EGL_NO_CONTEXT,attrs);
  return gEgl.context==EGL_NO_CONTEXT?-4:3;
 }
 if(completed==3){
  return eglMakeCurrent(gEgl.display,gEgl.surface,gEgl.surface,gEgl.context)==EGL_TRUE?4:-5;
 }
 if(completed>=4&&completed<=13){return ResolveNextGlesOrdinal(completed);}
 return completed;
}
TInt RunWindow(RWsSession&s,CWsScreenDevice&screen,CWindowGc&gc){
 TInt nextCompleted=0; bool halted=false;
 const TSize size=screen.SizeInPixels(); if(size.iWidth<120||size.iHeight<160||size.iWidth>8192||size.iHeight>8192)return KErrNotSupported;
 RWindowGroup group(s);TInt err=group.Construct(1,ETrue);if(err!=KErrNone)return err;
 RWindow w(s);err=w.Construct(group,2);if(err!=KErrNone){group.Close();return err;}
 const Layout layout=shadowkey_gui::MakeLayout(size.iWidth,size.iHeight);Model m;
 group.SetOrdinalPosition(0);group.EnableReceiptOfFocus(ETrue);w.SetExtent(TPoint(0,0),size);w.SetVisible(ETrue);w.Activate();
 TRequestStatus events,redraws;s.EventReady(&events);s.RedrawReady(&redraws);w.Invalidate();s.Flush();
 while(m.running()){
  if(events==KRequestPending&&redraws==KRequestPending)User::WaitForAnyRequest();
  if(events!=KRequestPending){if(events.Int()!=KErrNone){err=events.Int();break;}TWsEvent e;s.GetEvent(e);
   if(e.Type()==EEventKey){TInt k=e.Key()->iCode;if(IsExitKey(k))m.Exit();else if(IsSelectKey(k)&&!halted&&nextCompleted<=13){TInt result=RunNextEglStage(nextCompleted);m.SetEglStage(result);if(result<0&&nextCompleted<=4)halted=true;++nextCompleted;}else HandleDirection(k,m);if(m.running())w.Invalidate();}
   if(m.running())s.EventReady(&events);
  }
  if(redraws!=KRequestPending){if(redraws.Int()!=KErrNone){err=redraws.Int();break;}TWsRedrawEvent r;s.GetRedraw(r);
   if(r.Handle()==2){w.BeginRedraw(r.Rect());gc.Activate(w);Draw(&gc,layout,m);gc.Deactivate();w.EndRedraw();}
   if(m.running())s.RedrawReady(&redraws);
  }s.Flush();
 }
 s.EventReadyCancel();s.RedrawReadyCancel();if(events==KRequestPending)User::WaitForRequest(events);if(redraws==KRequestPending)User::WaitForRequest(redraws);
 w.Close();group.Close();s.Flush();return err;
}
}
int GuiWindowServerMain(){CTrapCleanup*c=CTrapCleanup::New();if(!c)return KErrNoMemory;RWsSession s;TInt r=s.Connect();if(r==KErrNone){CWsScreenDevice screen(s);r=screen.Construct();if(r==KErrNone){CWindowGc gc(&screen);r=gc.Construct();if(r==KErrNone)r=RunWindow(s,screen,gc);}s.Close();}gGlesLibrary.Close();delete c;return r;}