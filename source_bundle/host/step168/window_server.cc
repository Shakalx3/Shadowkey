#include "window_server.h"
#include <e32base.h>
#include <w32std.h>
#include <e32keys.h>
#include <gdi.h>
#include <EGL/egl.h>
#include <GLES/gl.h>

namespace {
enum TStage {
    EWindowReady,
    EGetDisplay,
    EInitialize,
    EChooseConfig,
    ECreateSurface,
    ECreateContext,
    EMakeCurrent,
    EGlesDraw
};

void DrawDiagnostic(CWindowGc& gc, RWindow& window, const TSize& size,
                    const TDesC& line1, const TDesC& line2, TBool success)
{
    window.BeginRedraw(TRect(TPoint(0,0),size));
    gc.Activate(window);
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.SetBrushColor(success ? TRgb(0,90,45) : TRgb(125,20,20));
    gc.Clear();
    gc.SetBrushStyle(CGraphicsContext::ENullBrush);
    gc.SetPenColor(TRgb(255,255,255));
    gc.DrawText(line1,TPoint(8,28));
    gc.DrawText(line2,TPoint(8,52));
    gc.Deactivate();
    window.EndRedraw();
}

void DrawTriangle(TInt angle, TInt width, TInt height)
{
    static const GLfixed vertices[] = {
        0, 36045,
        -45875, -36045,
        45875, -36045
    };
    static const GLfixed colors[] = {
        65536, 0, 0, 65536,
        0, 65536, 0, 65536,
        0, 0, 65536, 65536
    };
    glViewport(0,0,width,height);
    glClearColorx(0x0800,0x0C00,0x1800,65536);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotatex(angle*65536,0,0,65536);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(2,GL_FIXED,0,vertices);
    glColorPointer(4,GL_FIXED,0,colors);
    glDrawArrays(GL_TRIANGLES,0,3);
}

void CleanupEgl(EGLDisplay display, EGLSurface surface, EGLContext context)
{
    if(display!=EGL_NO_DISPLAY) {
        eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
        if(context!=EGL_NO_CONTEXT) eglDestroyContext(display,context);
        if(surface!=EGL_NO_SURFACE) eglDestroySurface(display,surface);
        eglTerminate(display);
    }
}

TInt RunWindow(RWsSession& session, CWsScreenDevice& screen, CWindowGc& gc)
{
    const TSize size=screen.SizeInPixels();
    RWindowGroup group(session);
    TInt err=group.Construct(1,ETrue);
    if(err!=KErrNone) return err;
    RWindow window(session);
    err=window.Construct(group,2);
    if(err!=KErrNone) { group.Close(); return err; }

    group.EnableReceiptOfFocus(ETrue);
    group.SetOrdinalPosition(0);
    window.SetExtent(TPoint(0,0),size);
    window.SetBackgroundColor(TRgb(125,20,20));
    window.SetVisible(ETrue);
    window.Activate();
    session.Flush();

    TStage stage=EWindowReady;
    EGLDisplay display=EGL_NO_DISPLAY;
    EGLSurface surface=EGL_NO_SURFACE;
    EGLContext context=EGL_NO_CONTEXT;
    EGLConfig config;
    EGLint count=0, major=0, minor=0;
    TBool glesReady=EFalse;

    DrawDiagnostic(gc,window,size,_L("STEP168 WINDOW SERVER OK"),
                   _L("Starting EGL 1.1 test..."),EFalse);
    session.Flush();

    stage=EGetDisplay;
    display=eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if(display!=EGL_NO_DISPLAY) {
        stage=EInitialize;
        if(eglInitialize(display,&major,&minor)) {
            const EGLint attrs[] = {
                EGL_SURFACE_TYPE,EGL_WINDOW_BIT,
                EGL_BUFFER_SIZE,16,
                EGL_DEPTH_SIZE,16,
                EGL_NONE
            };
            stage=EChooseConfig;
            if(eglChooseConfig(display,attrs,&config,1,&count) && count>0) {
                stage=ECreateSurface;
                surface=eglCreateWindowSurface(display,config,
                    reinterpret_cast<EGLNativeWindowType>(&window),0);
                if(surface!=EGL_NO_SURFACE) {
                    const EGLint contextAttrs[]={EGL_NONE};
                    stage=ECreateContext;
                    context=eglCreateContext(display,config,EGL_NO_CONTEXT,contextAttrs);
                    if(context!=EGL_NO_CONTEXT) {
                        stage=EMakeCurrent;
                        if(eglMakeCurrent(display,surface,surface,context)) {
                            stage=EGlesDraw;
                            DrawTriangle(0,size.iWidth,size.iHeight);
                            glesReady=eglSwapBuffers(display,surface);
                        }
                    }
                }
            }
        }
    }

    if(!glesReady) {
        TBuf<64> message;
        switch(stage) {
            case EGetDisplay: message.Copy(_L("FAILED: eglGetDisplay")); break;
            case EInitialize: message.Copy(_L("FAILED: eglInitialize")); break;
            case EChooseConfig: message.Copy(_L("FAILED: eglChooseConfig")); break;
            case ECreateSurface: message.Copy(_L("FAILED: eglCreateWindowSurface")); break;
            case ECreateContext: message.Copy(_L("FAILED: eglCreateContext")); break;
            case EMakeCurrent: message.Copy(_L("FAILED: eglMakeCurrent")); break;
            case EGlesDraw: message.Copy(_L("FAILED: GLES draw / swap")); break;
            default: message.Copy(_L("FAILED: unknown stage")); break;
        }
        DrawDiagnostic(gc,window,size,_L("STEP168 EGL TEST FAILED"),
                       message,EFalse);
    } else {
        DrawDiagnostic(gc,window,size,_L("STEP168 GLES1 OK"),
                       _L("Triangle rendered; arrows rotate"),ETrue);
        // Restore the GLES frame after the diagnostic GDI redraw.
        DrawTriangle(0,size.iWidth,size.iHeight);
        eglSwapBuffers(display,surface);
    }
    session.Flush();

    TInt angle=0;
    TRequestStatus events;
    session.EventReady(&events);
    TBool running=ETrue;
    while(running) {
        User::WaitForRequest(events);
        if(events.Int()!=KErrNone) break;
        TWsEvent event;
        session.GetEvent(event);
        if(event.Type()==EEventKey) {
            const TInt key=event.Key()->iCode;
            if(key==EKeyEscape || key==EKeyBackspace) running=EFalse;
            else if(key==EKeyLeftArrow) angle-=10;
            else if(key==EKeyRightArrow) angle+=10;
            else if(key==EKeyEnter || key==EKeyDevice3) angle=0;
            if(glesReady) {
                DrawTriangle(angle,size.iWidth,size.iHeight);
                eglSwapBuffers(display,surface);
            }
        }
        if(running) session.EventReady(&events);
    }
    session.EventReadyCancel();
    if(events==KRequestPending) User::WaitForRequest(events);
    CleanupEgl(display,surface,context);
    window.Close();
    group.Close();
    session.Flush();
    return KErrNone;
}
}

TInt GuiWindowServerMain()
{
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
