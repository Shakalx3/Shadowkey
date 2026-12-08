#include <e32base.h>
#include <w32std.h>
#include <e32keys.h>
#include <fbs.h>
#include <gdi.h>
#include <EGL/egl.h>
#include <GLES/gl.h>
#include "goblin_model_data.h"

class TGoblinGLES
    {
public:
    TGoblinGLES() : iDisplay(EGL_NO_DISPLAY), iSurface(EGL_NO_SURFACE),
        iContext(EGL_NO_CONTEXT), iTexture(0), iVertices(NULL),
        iTexCoords(NULL), iReady(EFalse), iYaw(0), iPitch(0), iFrame(0),
        iPaused(EFalse), iCenterX(0), iCenterY(0), iCenterZ(0), iScale(65536)
        {}

    TInt Create(RWindow& aWindow, TInt aWidth, TInt aHeight)
        {
        iDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        if (iDisplay == EGL_NO_DISPLAY) return KErrNotSupported;
        EGLint major=0, minor=0;
        if (!eglInitialize(iDisplay, &major, &minor)) return KErrNotSupported;

        // EGL 1.1-compatible config selection: do not call eglBindAPI and
        // do not request EGL_RENDERABLE_TYPE (both caused N95 startup failures).
        const EGLint attrs[] = {
            EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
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
        const EGLint contextAttrs[] = { EGL_NONE };
        iContext = eglCreateContext(iDisplay, config, EGL_NO_CONTEXT, contextAttrs);
        if (iContext == EGL_NO_CONTEXT) return KErrNotSupported;
        if (!eglMakeCurrent(iDisplay, iSurface, iSurface, iContext))
            return KErrNotSupported;

        const TInt cornerCount = KGoblinFaceCount * 3;
        iVertices = static_cast<GLfixed*>(User::Alloc(sizeof(GLfixed) * cornerCount * 3));
        iTexCoords = static_cast<GLfixed*>(User::Alloc(sizeof(GLfixed) * cornerCount * 2));
        if (!iVertices || !iTexCoords) return KErrNoMemory;

        CalculateBounds();
        BuildPose(0);
        glViewport(0, 0, aWidth, aHeight);
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_TEXTURE_2D);
        glDisable(GL_CULL_FACE);

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        GLfixed nearp=6554; // 0.1
        GLfixed top=2715;   // near * tan(22.5 degrees)
        GLfixed aspect=(aHeight>0) ? (GLfixed)(((long long)aWidth<<16)/aHeight) : 65536;
        GLfixed right=(GLfixed)(((long long)top*aspect)>>16);
        glFrustumx(-right,right,-top,top,nearp,40*65536);

        glGenTextures(1,&iTexture);
        glBindTexture(GL_TEXTURE_2D,iTexture);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
        TUint16* rgba=static_cast<TUint16*>(User::Alloc(sizeof(TUint16)*KGoblinTextureWidth*KGoblinTextureHeight));
        if (!rgba) return KErrNoMemory;
        for (TInt i=0;i<KGoblinTextureWidth*KGoblinTextureHeight;++i)
            {
            TUint16 p=KGoblinTextureRGB444[i];
            TInt r=(p>>8)&15, g=(p>>4)&15, b=p&15;
            TInt a=(p==0x0F0F)?0:15;
            rgba[i]=(TUint16)((r<<12)|(g<<8)|(b<<4)|a);
            }
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,KGoblinTextureWidth,
            KGoblinTextureHeight,0,GL_RGBA,GL_UNSIGNED_SHORT_4_4_4_4,rgba);
        User::Free(rgba);
        // Do not import glGetError here: the working Step166 GLES baseline
        // uses the same fixed-function pipeline without this extra GLES entry point.
        // On the N95 this extra static import can prevent the E32 image from loading.
        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glVertexPointer(3,GL_FIXED,0,iVertices);
        glTexCoordPointer(2,GL_FIXED,0,iTexCoords);
        iReady=ETrue;
        return KErrNone;
        }

    void Key(TInt aKey)
        {
        switch(aKey)
            {
            case EKeyLeftArrow:  iYaw-=8; break;
            case EKeyRightArrow: iYaw+=8; break;
            case EKeyUpArrow:    iPitch-=5; if(iPitch < -25) iPitch=-25; break;
            case EKeyDownArrow:  iPitch+=5; if(iPitch > 25) iPitch=25; break;
            case EKeyEnter:
            case EKeyDevice3: iPaused=!iPaused; break;
            }
        }

    void Advance()
        {
        if (!iPaused) iFrame=(iFrame+1)%KGoblinFrameCount;
        }

    void Draw()
        {
        if (!iReady) return;
        BuildPose(iFrame);
        glClearColorx(0x0800,0x0C00,0x1400,65536);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glTranslatex(0,0,-4*65536);
        glRotatex(iPitch*65536,65536,0,0);
        glRotatex(iYaw*65536,0,65536,0);
        glBindTexture(GL_TEXTURE_2D,iTexture);
        glColor4x(65536,65536,65536,65536);
        glDrawArrays(GL_TRIANGLES,0,KGoblinFaceCount*3);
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
        if (iVertices) User::Free(iVertices);
        if (iTexCoords) User::Free(iTexCoords);
        iVertices=NULL; iTexCoords=NULL; iTexture=0;
        iContext=EGL_NO_CONTEXT; iSurface=EGL_NO_SURFACE; iDisplay=EGL_NO_DISPLAY;
        }

private:
    void CalculateBounds()
        {
        const TModelVertex* v=KGoblinFrames;
        TInt minX=v[0].x,maxX=v[0].x,minY=v[0].y,maxY=v[0].y,minZ=v[0].z,maxZ=v[0].z;
        for(TInt i=1;i<KGoblinVertexCount;++i)
            {
            if(v[i].x<minX)minX=v[i].x; if(v[i].x>maxX)maxX=v[i].x;
            if(v[i].y<minY)minY=v[i].y; if(v[i].y>maxY)maxY=v[i].y;
            if(v[i].z<minZ)minZ=v[i].z; if(v[i].z>maxZ)maxZ=v[i].z;
            }
        TInt span=Max(maxX-minX,Max(maxY-minY,maxZ-minZ));
        if(span<1)span=1;
        iCenterX=(minX+maxX)*128;
        iCenterY=(minY+maxY)*128;
        iCenterZ=(minZ+maxZ)*128;
        iScale=(GLfixed)(((long long)117965*256)/span); // 1.8 * 65536 * 256 / span
        }

    void BuildPose(TInt aFrame)
        {
        const TModelVertex* pose=KGoblinFrames+aFrame*KGoblinVertexCount;
        TInt out=0,uv=0;
        for(TInt f=0;f<KGoblinFaceCount;++f)
            for(TInt c=0;c<3;++c)
                {
                const TModelCorner& corner=KGoblinFaces[f].c[c];
                const TModelVertex& p=pose[corner.vertex];
                iVertices[out++]=(GLfixed)(((long long)(p.x*256-iCenterX)*iScale)>>16);
                iVertices[out++]=(GLfixed)(((long long)(p.y*256-iCenterY)*iScale)>>16);
                iVertices[out++]=(GLfixed)(((long long)(p.z*256-iCenterZ)*iScale)>>16);
                iTexCoords[uv++]=corner.u*256;
                iTexCoords[uv++]=corner.v*256;
                }
        }

    EGLDisplay iDisplay;
    EGLSurface iSurface;
    EGLContext iContext;
    GLuint iTexture;
    GLfixed* iVertices;
    GLfixed* iTexCoords;
    TBool iReady;
    TInt iYaw;
    TInt iPitch;
    TInt iFrame;
    TBool iPaused;
    GLfixed iCenterX,iCenterY,iCenterZ,iScale;
    };

static TInt RunViewer()
    {
    CTrapCleanup* cleanup=CTrapCleanup::New();
    if(!cleanup)return KErrNoMemory;
    RWsSession session;
    TInt error=session.Connect();
    if(error!=KErrNone){delete cleanup;return error;}
    error=RFbsSession::Connect();
    if(error!=KErrNone){session.Close();delete cleanup;return error;}
    {
    CWsScreenDevice screen(session);
    error=screen.Construct();
    if(error==KErrNone)
        {
        CWindowGc gc(&screen);
        error=gc.Construct();
        if(error==KErrNone)
        {
        TSize size=screen.SizeInPixels();
        RWindowGroup group(session);
        error=group.Construct(1,ETrue);
        if(error==KErrNone)
            {
            RWindow window(session);
            error=window.Construct(group,2);
            if(error==KErrNone)
                {
                group.SetOrdinalPosition(0);
                window.SetExtent(TPoint(0,0),size);
                // Show a visible red Window Server screen before touching EGL.
                // If the phone remains completely blank, failure is before this point.
                window.SetBackgroundColor(TRgb(180,0,0));
                window.SetVisible(ETrue);
                window.Activate();
                window.BeginRedraw(TRect(TPoint(0,0),size));
                gc.Activate(window);
                gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
                gc.SetBrushColor(TRgb(180,0,0));
                gc.Clear();
                gc.SetBrushStyle(CGraphicsContext::ENullBrush);
                gc.SetPenColor(TRgb(255,255,255));
                gc.DrawText(_L("SHADOWKEY GLES START"),TPoint(8,24));
                gc.Deactivate();
                window.EndRedraw();
                session.Flush();
                TGoblinGLES gpu;
                error=gpu.Create(window,size.iWidth,size.iHeight);
                if(error==KErrNone)
                    {
                    window.SetBackgroundColor(TRgb(8,12,20));
                    window.Invalidate();
                    session.Flush();
                    RTimer timer;
                    error=timer.CreateLocal();
                    if(error==KErrNone)
                        {
                        TRequestStatus eventStatus,timerStatus;
                        session.EventReady(&eventStatus);
                        timer.After(timerStatus,33333);
                        TBool running=ETrue;
                        while(running)
                            {
                            User::WaitForAnyRequest();
                            if(eventStatus!=KRequestPending)
                                {
                                if(eventStatus.Int()!=KErrNone){error=eventStatus.Int();break;}
                                TWsEvent event;
                                session.GetEvent(event);
                                if(event.Type()==EEventKey)
                                    {
                                    TInt key=event.Key()->iCode;
                                    if(key==EKeyEscape||key==EKeyBackspace)running=EFalse;
                                    else gpu.Key(key);
                                    }
                                if(running)session.EventReady(&eventStatus);
                                }
                            if(timerStatus!=KRequestPending)
                                {
                                gpu.Advance();
                                gpu.Draw();
                                timer.After(timerStatus,33333);
                                }
                            }
                        timer.Cancel();
                        timer.Close();
                        }
                    gpu.Close();
                    }
                else
                    {
                    // Keep the diagnostic screen alive after EGL failure.
                    // Back/Exit dismisses it; the process no longer vanishes silently.
                    TRequestStatus diagnosticStatus;
                    session.EventReady(&diagnosticStatus);
                    TBool dismiss=EFalse;
                    while(!dismiss)
                        {
                        User::WaitForRequest(diagnosticStatus);
                        if(diagnosticStatus==KErrNone)
                            {
                            TWsEvent diagnosticEvent;
                            session.GetEvent(diagnosticEvent);
                            if(diagnosticEvent.Type()==EEventKey)
                                {
                                TInt key=diagnosticEvent.Key()->iCode;
                                if(key==EKeyEscape||key==EKeyBackspace||key==EKeyEnter||key==EKeyDevice3)
                                    dismiss=ETrue;
                                }
                            session.EventReady(&diagnosticStatus);
                            }
                        else dismiss=ETrue;
                        }
                    }
                window.Close();
                }
            group.Close();
            }
        }
        }
    }
    RFbsSession::Disconnect();
    session.Close();
    delete cleanup;
    return error;
    }

int main(){return RunViewer();}
