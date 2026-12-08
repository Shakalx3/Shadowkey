#include <e32base.h>
#include <fbs.h>
#include <w32std.h>
#include <EGL/egl.h>
#include <GLES/gl.h>
#include "level_data.h"

static const GLfixed KRoomVertices[] = {
    // Floor
    -4*65536,-2*65536,-4*65536,  4*65536,-2*65536,-4*65536,  4*65536,-2*65536, 4*65536,
    -4*65536,-2*65536,-4*65536,  4*65536,-2*65536, 4*65536, -4*65536,-2*65536, 4*65536,
    // Ceiling
    -4*65536,2*65536,4*65536, 4*65536,2*65536,4*65536, 4*65536,2*65536,-4*65536,
    -4*65536,2*65536,4*65536, 4*65536,2*65536,-4*65536,-4*65536,2*65536,-4*65536,
    // Back wall
    -4*65536,-2*65536,-4*65536, 4*65536,-2*65536,-4*65536, 4*65536,2*65536,-4*65536,
    -4*65536,-2*65536,-4*65536, 4*65536,2*65536,-4*65536,-4*65536,2*65536,-4*65536,
    // Left wall
    -4*65536,-2*65536,4*65536, -4*65536,-2*65536,-4*65536, -4*65536,2*65536,-4*65536,
    -4*65536,-2*65536,4*65536, -4*65536,2*65536,-4*65536, -4*65536,2*65536,4*65536,
    // Right wall
    4*65536,-2*65536,-4*65536, 4*65536,-2*65536,4*65536, 4*65536,2*65536,4*65536,
    4*65536,-2*65536,-4*65536, 4*65536,2*65536,4*65536, 4*65536,2*65536,-4*65536
};
static const GLfixed KRoomTex[] = {
    0,0, 4*65536,0, 4*65536,4*65536, 0,0, 4*65536,4*65536, 0,4*65536,
    0,0, 4*65536,0, 4*65536,4*65536, 0,0, 4*65536,4*65536, 0,4*65536,
    0,0, 4*65536,0, 4*65536,4*65536, 0,0, 4*65536,4*65536, 0,4*65536,
    0,0, 4*65536,0, 4*65536,4*65536, 0,0, 4*65536,4*65536, 0,4*65536,
    0,0, 4*65536,0, 4*65536,4*65536, 0,0, 4*65536,4*65536, 0,4*65536
};

class TGpuRoom
    {
public:
    TGpuRoom() : iDisplay(EGL_NO_DISPLAY), iSurface(EGL_NO_SURFACE),
                 iContext(EGL_NO_CONTEXT), iTexture(0), iReady(EFalse) {}
    TInt Create(RWindow& aWindow, TInt aWidth, TInt aHeight)
        {
        iDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        if (iDisplay == EGL_NO_DISPLAY) return KErrNotSupported;
        EGLint major=0, minor=0;
        if (!eglInitialize(iDisplay, &major, &minor)) return KErrNotSupported;
        if (!eglBindAPI(EGL_OPENGL_ES_API)) return KErrNotSupported;
        const EGLint attrs[] = {
            EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
            EGL_RENDERABLE_TYPE, EGL_OPENGL_ES_BIT,
            EGL_BUFFER_SIZE, 16, EGL_DEPTH_SIZE, 16,
            EGL_NONE
        };
        EGLConfig config;
        EGLint count=0;
        if (!eglChooseConfig(iDisplay, attrs, &config, 1, &count) || count < 1)
            return KErrNotSupported;
        iSurface = eglCreateWindowSurface(iDisplay, config,
            reinterpret_cast<EGLNativeWindowType>(&aWindow), 0);
        if (iSurface == EGL_NO_SURFACE) return KErrNotSupported;
        iContext = eglCreateContext(iDisplay, config, EGL_NO_CONTEXT, 0);
        if (iContext == EGL_NO_CONTEXT) return KErrNotSupported;
        if (!eglMakeCurrent(iDisplay, iSurface, iSurface, iContext))
            return KErrNotSupported;

        glViewport(0, 0, aWidth, aHeight);
        glEnable(GL_TEXTURE_2D);
        glEnable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        GLfixed aspect = (aHeight > 0) ? (GLfixed)(((long long)aWidth << 16) / aHeight) : 65536;
        GLfixed nearp=6554, farp=40*65536;
        GLfixed top=nearp*65536/ (GLfixed)113512; // tan(45 degrees) ~= 0.4142
        if (top < 1000) top=2715;
        GLfixed right=(GLfixed)(((long long)top*aspect)>>16);
        glFrustumx(-right,right,-top,top,nearp,farp);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        glGenTextures(1, &iTexture);
        glBindTexture(GL_TEXTURE_2D, iTexture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, KWallTextureWidth,
            KWallTextureHeight, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5,
            KWallTexture);
        glVertexPointer(3, GL_FIXED, 0, KRoomVertices);
        glTexCoordPointer(2, GL_FIXED, 0, KRoomTex);
        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        iReady=ETrue;
        return KErrNone;
        }
    void Draw(TInt aAngle)
        {
        if (!iReady) return;
        glClearColorx(0x0800,0x0C00,0x1400,65536);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glTranslatex(0,0,-5*65536);
        glRotatex(aAngle*65536/10,0,65536,0);
        glBindTexture(GL_TEXTURE_2D,iTexture);
        glColor4x(65536,65536,65536,65536);
        glDrawArrays(GL_TRIANGLES,0,30);
        eglSwapBuffers(iDisplay,iSurface);
        }
    void Close()
        {
        iReady=EFalse;
        if (iDisplay!=EGL_NO_DISPLAY)
            {
            if (iTexture) glDeleteTextures(1,&iTexture);
            eglMakeCurrent(iDisplay,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
            if (iContext!=EGL_NO_CONTEXT) eglDestroyContext(iDisplay,iContext);
            if (iSurface!=EGL_NO_SURFACE) eglDestroySurface(iDisplay,iSurface);
            eglTerminate(iDisplay);
            }
        iTexture=0; iContext=EGL_NO_CONTEXT; iSurface=EGL_NO_SURFACE; iDisplay=EGL_NO_DISPLAY;
        }
private:
    EGLDisplay iDisplay;
    EGLSurface iSurface;
    EGLContext iContext;
    GLuint iTexture;
    TBool iReady;
    };

static TInt RunViewer()
    {
    CTrapCleanup* cleanup=CTrapCleanup::New();
    if (!cleanup) return KErrNoMemory;
    RWsSession session;
    TInt error=session.Connect();
    if (error!=KErrNone) { delete cleanup; return error; }
    {
    CWsScreenDevice screen(session);
    error=screen.Construct();
    if (error==KErrNone)
        {
        TSize size=screen.SizeInPixels();
        RWindowGroup group(session);
        error=group.Construct(1,ETrue);
        if (error==KErrNone)
            {
            RWindow window(session);
            error=window.Construct(group,2);
            if (error==KErrNone)
                {
                group.SetOrdinalPosition(0);
                window.SetExtent(TPoint(0,0),size);
                window.SetBackgroundColor(TRgb(5,9,17));
                window.SetVisible(ETrue);
                window.Activate();
                TGpuRoom gpu;
                error=gpu.Create(window,size.iWidth,size.iHeight);
                if (error==KErrNone)
                    {
                    RTimer timer;
                    error=timer.CreateLocal();
                    if (error==KErrNone)
                        {
                        TRequestStatus status;
                        TInt angle=0;
                        while (angle<3600)
                            {
                            gpu.Draw(angle++);
                            timer.After(status,33333);
                            User::WaitForRequest(status);
                            }
                        timer.Close();
                        }
                    gpu.Close();
                    }
                window.Close();
                }
            group.Close();
            }
        }
    }
    session.Close();
    delete cleanup;
    return error;
    }
int main() { return RunViewer(); }
