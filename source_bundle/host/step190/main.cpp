#include <e32base.h>
#include <e32std.h>
#include <gdi.h>
#include <fbs.h>
#include <w32std.h>
#include <e32keys.h>
#include <e32math.h>
#include <EGL/egl.h>
#include <GLES/gl.h>

// Step190: prove the N95 GLES 1.1 call path before moving the complete scene.
// EGL uses the already device-verified import path. GLES core entry points are
// resolved dynamically using the S60 libgles_cm export definition.
namespace {
struct TGlesApi {
    typedef void (GL_APIENTRY *TglClearColor)(GLclampf,GLclampf,GLclampf,GLclampf);
    typedef void (GL_APIENTRY *TglClear)(GLbitfield);
    typedef void (GL_APIENTRY *TglViewport)(GLint,GLint,GLsizei,GLsizei);
    typedef void (GL_APIENTRY *TglFinish)(void);
    typedef GLenum (GL_APIENTRY *TglGetError)(void);
    typedef void (GL_APIENTRY *TglReadPixels)(GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,GLvoid*);
    typedef void (GL_APIENTRY *TglEnableClientState)(GLenum);
    typedef void (GL_APIENTRY *TglVertexPointer)(GLint,GLenum,GLsizei,const GLvoid*);
    typedef void (GL_APIENTRY *TglColor4f)(GLfloat,GLfloat,GLfloat,GLfloat);
    typedef void (GL_APIENTRY *TglDrawArrays)(GLenum,GLint,GLsizei);
    RLibrary library;
    TglClearColor clearColor;
    TglClear clear;
    TglViewport viewport;
    TglFinish finish;
    TglGetError getError;
    TglReadPixels readPixels;
    TglEnableClientState enableClientState;
    TglVertexPointer vertexPointer;
    TglColor4f color4f;
    TglDrawArrays drawArrays;
    TInt Load() {
        _LIT(KDll,"libgles_cm.dll");
        TInt e=library.Load(KDll); if(e!=KErrNone)return e;
        clearColor=(TglClearColor)library.Lookup(32);
        clear=(TglClear)library.Lookup(31);
        viewport=(TglViewport)library.Lookup(131);
        finish=(TglFinish)library.Lookup(58);
        getError=(TglGetError)library.Lookup(68);
        readPixels=(TglReadPixels)library.Lookup(107);
        enableClientState=(TglEnableClientState)library.Lookup(57);
        vertexPointer=(TglVertexPointer)library.Lookup(130);
        color4f=(TglColor4f)library.Lookup(38);
        drawArrays=(TglDrawArrays)library.Lookup(54);
        if(!clearColor||!clear||!viewport||!finish||!getError||!readPixels||
           !enableClientState||!vertexPointer||!color4f||!drawArrays)return KErrNotSupported;
        return KErrNone;
    }
    void Close(){library.Close();}
};
static TUint16 To565(TUint8 r,TUint8 g,TUint8 b) {
    return (TUint16)(((r>>3)<<11)|((g>>2)<<5)|(b>>3));
}
static TInt PresentPixels(CFbsBitmap& bitmap,TGlesApi& gl,TInt w,TInt h) {
    const TInt bytes=w*h*4;
    TUint8* rgba=(TUint8*)User::Alloc(bytes);
    if(!rgba)return KErrNoMemory;
    gl.readPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
    gl.finish();
    GLenum ge=gl.getError();
    if(ge!=GL_NO_ERROR){User::Free(rgba);return KErrGeneral;}
    bitmap.LockHeap(ETrue);
    TUint16* dst=(TUint16*)bitmap.DataAddress();
    if(!dst){bitmap.UnlockHeap(ETrue);User::Free(rgba);return KErrNoMemory;}
    const TInt stride=CFbsBitmap::ScanLineLength(w,EColor64K)/2;
    for(TInt y=0;y<h;++y) {
        const TInt srcY=h-1-y;
        for(TInt x=0;x<w;++x) {
            const TInt si=(srcY*w+x)*4;
            dst[y*stride+x]=To565(rgba[si],rgba[si+1],rgba[si+2]);
        }
    }
    bitmap.UnlockHeap(ETrue);
    User::Free(rgba);
    return KErrNone;
}
static void DrawDiagnostic(TGlesApi& gl,TInt w,TInt h) {
    gl.viewport(0,0,w,h);
    gl.clearColor(0.035f,0.075f,0.12f,1.0f);
    gl.clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    // A native GLES client-array triangle confirms that commands execute,
    // rather than merely confirming that EGL can create a context.
    static const GLfloat tri[]={-0.72f,-0.62f, 0.72f,-0.62f, 0.0f,0.78f};
    gl.enableClientState(GL_VERTEX_ARRAY);
    gl.vertexPointer(2,GL_FLOAT,0,tri);
    gl.color4f(0.22f,0.86f,0.48f,1.0f);
    gl.drawArrays(GL_TRIANGLES,0,3);
    gl.finish();
}
static TInt Run() {
    CTrapCleanup* cleanup=CTrapCleanup::New();
    if(!cleanup)return KErrNoMemory;
    TInt err=KErrNone;
    RWsSession ws;
    err=ws.Connect();
    if(err!=KErrNone){delete cleanup;return err;}
    err=RFbsSession::Connect();
    if(err!=KErrNone){ws.Close();delete cleanup;return err;}
    {
        CWsScreenDevice screen(ws);
        err=screen.Construct();
        if(err==KErrNone) {
            const TSize size=screen.SizeInPixels();
            CWindowGc gc(&screen);
            err=gc.Construct();
            if(err==KErrNone) {
                RWindowGroup group(ws);
                err=group.Construct(1,ETrue);
                if(err==KErrNone) {
                    RWindow window(ws);
                    err=window.Construct(group,2);
                    if(err==KErrNone) {
                        group.SetOrdinalPosition(0);
                        window.SetExtent(TPoint(0,0),size);
                        window.SetBackgroundColor(TRgb(8,18,30));
                        window.SetVisible(ETrue);
                        window.Activate();
                        CFbsBitmap frame;
                        err=frame.Create(size,EColor64K);
                        if(err==KErrNone) {
                            TGlesApi gl;
                            err=gl.Load();
                            if(err==KErrNone) {
                                EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);
                                EGLint major=0,minor=0,count=0;
                                if(d==EGL_NO_DISPLAY||eglInitialize(d,&major,&minor)!=EGL_TRUE)err=KErrNotSupported;
                                EGLConfig cfg=0;
                                const EGLint ca[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_NONE};
                                if(err==KErrNone&&(eglChooseConfig(d,ca,&cfg,1,&count)!=EGL_TRUE||count<1))err=KErrNotSupported;
                                EGLSurface surf=EGL_NO_SURFACE;
                                if(err==KErrNone) {
                                    const EGLint pa[]={EGL_WIDTH,size.iWidth,EGL_HEIGHT,size.iHeight,EGL_NONE};
                                    surf=eglCreatePbufferSurface(d,cfg,pa);
                                    if(surf==EGL_NO_SURFACE)err=KErrNotSupported;
                                }
                                EGLContext ctx=EGL_NO_CONTEXT;
                                if(err==KErrNone) {
                                    const EGLint xa[]={EGL_NONE};
                                    ctx=eglCreateContext(d,cfg,EGL_NO_CONTEXT,xa);
                                    if(ctx==EGL_NO_CONTEXT)err=KErrNotSupported;
                                }
                                if(err==KErrNone&&eglMakeCurrent(d,surf,surf,ctx)!=EGL_TRUE)err=KErrNotSupported;
                                if(err==KErrNone) {
                                    DrawDiagnostic(gl,size.iWidth,size.iHeight);
                                    err=PresentPixels(frame,gl,size.iWidth,size.iHeight);
                                }
                                if(err==KErrNone) {
                                    window.BeginRedraw();
                                    gc.Activate(window);
                                    gc.BitBlt(TPoint(0,0),&frame);
                                    gc.Deactivate();
                                    window.EndRedraw();
                                    ws.Flush();
                                    TRequestStatus es,rs;
                                    ws.EventReady(&es);ws.RedrawReady(&rs);
                                    TBool running=ETrue;
                                    while(running) {
                                        User::WaitForAnyRequest();
                                        if(es!=KRequestPending) {
                                            TWsEvent ev;ws.GetEvent(ev);
                                            if(ev.Type()==EEventKey)running=EFalse;
                                            if(running)ws.EventReady(&es);
                                        }
                                        if(rs!=KRequestPending) {
                                            TWsRedrawEvent re;ws.GetRedraw(re);
                                            window.BeginRedraw(re.Rect());
                                            gc.Activate(window);
                                            gc.BitBlt(TPoint(0,0),&frame);
                                            gc.Deactivate();
                                            window.EndRedraw();
                                            if(running)ws.RedrawReady(&rs);
                                        }
                                        ws.Flush();
                                    }
                                    ws.EventReadyCancel();ws.RedrawReadyCancel();
                                    if(es==KRequestPending)User::WaitForRequest(es);
                                    if(rs==KRequestPending)User::WaitForRequest(rs);
                                } else {
                                    gc.Activate(window);
                                    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
                                    gc.SetBrushColor(TRgb(170,25,35));
                                    gc.Clear();
                                    gc.SetPenColor(KRgbWhite);
                                    gc.DrawText(_L("GLES INIT ERROR"),TPoint(12,30));
                                    gc.Deactivate();ws.Flush();
                                    User::After(1500000);
                                }
                                gl.Close();
                            }
                            frame.Reset();
                        }
                        window.Close();
                    }
                    group.Close();
                }
            }
        }
    }
    RFbsSession::Disconnect();
    ws.Close();
    delete cleanup;
    return err;
}
}
GLDEF_C TInt E32Main(){return Run();}
