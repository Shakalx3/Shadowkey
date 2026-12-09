#include "window_server.h"
#include <w32std.h>
#include <e32keys.h>
#include <gdi.h>
#include <eikenv.h>
#include <EGL/egl.h>
#include "model.h"

namespace {
typedef shadowkey_gui::Layout Layout;
typedef shadowkey_gui::Model Model;
typedef shadowkey_gui::Rect Rect;

TRect NativeRect(const Rect& r) {
    return TRect(r.x, r.y, r.x+r.width, r.y+r.height);
}
void Fill(CWindowGc* g, const Rect& r, TUint c) {
    g->SetBrushColor(TRgb(c));
    g->DrawRect(NativeRect(r));
}
TUint StageColor(int s) {
    switch(s) {
    case -1: return 0x00e03030;
    case -2: return 0x00e08030;
    case -3: return 0x00e0c030;
    case -4: return 0x003080e0;
    case -5: return 0x00a050c0;
    case 1: return 0x0000d060;
    case 2: return 0x00e0c030;
    case 3: return 0x003080e0;
    case 4: return 0x00a050c0;
    default: return 0x008fa6c7;
    }
}
void Draw(CWindowGc* g, const Layout& l, const Model& m) {
    const TUint on=0x00e7c56b, off=0x004b9b78;
    g->SetPenStyle(CGraphicsContext::ENullPen);
    g->SetBrushStyle(CGraphicsContext::ESolidBrush);
    Fill(g, Rect(0,0,l.width,l.height), 0x00151b28);
    Fill(g,l.up,m.up()?on:off);
    Fill(g,l.down,m.down()?on:off);
    Fill(g,l.left,m.left()?on:off);
    Fill(g,l.right,m.right()?on:off);
    Fill(g,l.center,m.egl_tested()?StageColor(m.egl_stage()):0x008fa6c7);
    Fill(g,l.exit,0x00b94f5d);
    Fill(g,Rect(l.exit.x+l.exit.width/2-2,l.exit.y+8,4,l.exit.height-16),0x00ffffff);
}
bool IsExitKey(TInt k) { return k==EKeyEscape || k==EKeyBackspace; }
bool IsSelectKey(TInt k) { return k==EKeyEnter || k==EKeyDevice3; }
bool HandleDirection(TInt k, Model& m) {
    switch(k) {
    case EKeyUpArrow: m.PressUp(); return true;
    case EKeyDownArrow: m.PressDown(); return true;
    case EKeyLeftArrow: m.PressLeft(); return true;
    case EKeyRightArrow: m.PressRight(); return true;
    default: return false;
    }
}
struct EglState {
    EGLDisplay display;
    EGLConfig config;
    EGLSurface surface;
    EGLContext context;
    EglState() : display(EGL_NO_DISPLAY), config(0),
        surface(EGL_NO_SURFACE), context(EGL_NO_CONTEXT) {}
};
EglState gEgl;

// Each center-key press performs exactly one EGL stage.
// 1: display/init/config; 2: window surface; 3: context; 4: make-current.
TInt RunNextEglStage(RWindow& w, int completed) {
    if(completed==0) {
        gEgl.display=eglGetDisplay(EGL_DEFAULT_DISPLAY);
        EGLint major=0, minor=0;
        if(gEgl.display==EGL_NO_DISPLAY ||
           eglInitialize(gEgl.display,&major,&minor)!=EGL_TRUE) return -1;
        const EGLint attrs[]={EGL_SURFACE_TYPE,EGL_WINDOW_BIT,
            EGL_BUFFER_SIZE,16,EGL_DEPTH_SIZE,16,EGL_NONE};
        EGLint count=0;
        if(eglChooseConfig(gEgl.display,attrs,&gEgl.config,1,&count)!=EGL_TRUE ||
           count<1) return -2;
        return 1;
    }
    if(completed==1) {
        gEgl.surface=eglCreateWindowSurface(gEgl.display,gEgl.config,&w,0);
        return gEgl.surface==EGL_NO_SURFACE ? -3 : 2;
    }
    if(completed==2) {
        const EGLint attrs[]={EGL_NONE};
        gEgl.context=eglCreateContext(gEgl.display,gEgl.config,EGL_NO_CONTEXT,attrs);
        return gEgl.context==EGL_NO_CONTEXT ? -4 : 3;
    }
    if(completed==3) {
        return eglMakeCurrent(gEgl.display,gEgl.surface,gEgl.surface,gEgl.context)==EGL_TRUE ? 4 : -5;
    }
    return completed;
}

TInt RunWindow(RWsSession& s, CWsScreenDevice& screen, CWindowGc& gc) {
    const TSize size=screen.SizeInPixels();
    if(size.iWidth<120 || size.iHeight<160 || size.iWidth>8192 || size.iHeight>8192)
        return KErrNotSupported;
    RWindowGroup group(s);
    TInt err=group.Construct(3,ETrue);
    if(err!=KErrNone) return err;
    RWindow w(s);
    err=w.Construct(group,4);
    if(err!=KErrNone) { group.Close(); return err; }
    const Layout layout=shadowkey_gui::MakeLayout(size.iWidth,size.iHeight);
    Model m;
    group.SetOrdinalPosition(0);
    group.EnableReceiptOfFocus(ETrue);
    w.SetExtent(TPoint(0,0),size);
    w.SetVisible(ETrue);
    w.Activate();
    TRequestStatus events, redraws;
    s.EventReady(&events);
    s.RedrawReady(&redraws);
    w.Invalidate();
    s.Flush();
    while(m.running()) {
        if(events==KRequestPending && redraws==KRequestPending)
            User::WaitForAnyRequest();
        if(events!=KRequestPending) {
            if(events.Int()!=KErrNone) { err=events.Int(); break; }
            TWsEvent e;
            s.GetEvent(e);
            if(e.Type()==EEventKey) {
                TInt k=e.Key()->iCode;
                if(IsExitKey(k)) m.Exit();
                else if(IsSelectKey(k) && m.egl_stage()!=4 && m.egl_stage()>=0)
                    m.SetEglStage(RunNextEglStage(w,m.egl_stage()));
                else HandleDirection(k,m);
                if(m.running()) w.Invalidate();
            }
            if(m.running()) s.EventReady(&events);
        }
        if(redraws!=KRequestPending) {
            if(redraws.Int()!=KErrNone) { err=redraws.Int(); break; }
            TWsRedrawEvent r;
            s.GetRedraw(r);
            if(r.Handle()==4) {
                w.BeginRedraw(r.Rect());
                gc.Activate(w);
                Draw(&gc,layout,m);
                gc.Deactivate();
                w.EndRedraw();
            }
            if(m.running()) s.RedrawReady(&redraws);
        }
        s.Flush();
    }
    s.EventReadyCancel();
    s.RedrawReadyCancel();
    if(events==KRequestPending) User::WaitForRequest(events);
    if(redraws==KRequestPending) User::WaitForRequest(redraws);
    w.Close();
    group.Close();
    s.Flush();
    return err;
}
}

int GuiWindowServerMain() {
    // Use the same Window Server session owned by the active Eikon/CONE
    // environment; EGL's Symbian backend obtains its session from that env.
    CEikonEnv* env=CEikonEnv::Static();
    if(!env) return KErrNotReady;
    RWsSession& s=env->WsSession();
    CWsScreenDevice screen(s);
    TInt r=screen.Construct();
    if(r==KErrNone) {
        CWindowGc gc(&screen);
        r=gc.Construct();
        if(r==KErrNone) r=RunWindow(s,screen,gc);
    }
    return r;
}
