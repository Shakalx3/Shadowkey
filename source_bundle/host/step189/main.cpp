#include <e32base.h>
#include <e32math.h>
#include <gdi.h>
#include <fbs.h>
#include <w32std.h>
#include <e32keys.h>
#include "level_data.h"

// Crypt3 first-person grid renderer. The original floor/ceiling/wall textures
// are deliberately omitted in this lightweight N95 test; walls use flat RGB565.
static const TReal KMoveStep = 0.34;
static const TReal KTurnSin = 0.139543;
static const TReal KTurnCos = 0.990216;
static const TReal KFarClip = 13.0;

static TInt Clamp(TInt v, TInt lo, TInt hi)
    { return v < lo ? lo : (v > hi ? hi : v); }

static TBool IsWalkable(TReal x, TReal y)
    {
    TInt ix=(TInt)x, iy=(TInt)y;
    if (ix<0 || iy<0 || ix>=KLevelWidth || iy>=KLevelHeight) return EFalse;
    return KLevelWalkable[iy*KLevelWidth+ix] != 0;
    }

static TUint16 WallColor(TReal distance, TInt side)
    {
    // Cheap distance fog and side shading; no texture sampling or per-pixel RGB math.
    TInt shade=Clamp(220-(TInt)(distance*13.0)-(side?28:0),24,220);
    TInt r=shade*3/4, g=shade*4/5, b=shade;
    return (TUint16)(((r>>3)<<11)|((g>>2)<<5)|(b>>3));
    }

static void DrawCrypt3(CFbsBitmap& bitmap, TInt width, TInt height,
                       TReal posX, TReal posY, TReal dirX, TReal dirY,
                       TUint16* pixels)
    {
    if (!pixels || width<=0 || height<=0) return;
    TInt stride=CFbsBitmap::ScanLineLength(width,EColor64K)/2;
    const TInt horizon=height/2;
    // Flat untextured ceiling and floor: texture decoding and sampling are disabled.
    for (TInt y=0;y<height;++y)
        {
        TUint16 color=(y<horizon)?0x0841:0x10A2;
        TUint16* row=pixels+y*stride;
        for (TInt x=0;x<width;++x) row[x]=color;
        }

    TReal planeX=-dirY*0.66;
    TReal planeY= dirX*0.66;
    for (TInt x=0;x<width;++x)
        {
        TReal cameraX=(2.0*x/width)-1.0;
        TReal rayX=dirX+planeX*cameraX;
        TReal rayY=dirY+planeY*cameraX;
        TInt mapX=(TInt)posX, mapY=(TInt)posY;
        TReal deltaX=(rayX==0.0)?1.0e30:Abs(1.0/rayX);
        TReal deltaY=(rayY==0.0)?1.0e30:Abs(1.0/rayY);
        TInt stepX,stepY,side=0;
        TReal sideX,sideY;
        if (rayX<0) { stepX=-1; sideX=(posX-mapX)*deltaX; }
        else { stepX=1; sideX=(mapX+1.0-posX)*deltaX; }
        if (rayY<0) { stepY=-1; sideY=(posY-mapY)*deltaY; }
        else { stepY=1; sideY=(mapY+1.0-posY)*deltaY; }
        TBool hit=EFalse;
        for (TInt step=0;step<64;++step)
            {
            if (sideX<sideY) { sideX+=deltaX; mapX+=stepX; side=0; }
            else { sideY+=deltaY; mapY+=stepY; side=1; }
            if (mapX<0 || mapY<0 || mapX>=KLevelWidth || mapY>=KLevelHeight)
                { hit=ETrue; break; }
            if (!KLevelWalkable[mapY*KLevelWidth+mapX])
                { hit=ETrue; break; }
            }
        if (!hit) continue;
        TReal distance=(side==0)?(sideX-deltaX):(sideY-deltaY);
        if (distance<0.08) distance=0.08;
        if (distance>KFarClip) continue;
        TInt wallHeight=(TInt)(height/distance);
        TInt top=Clamp(horizon-wallHeight/2,0,height-1);
        TInt bottom=Clamp(horizon+wallHeight/2,0,height-1);
        TUint16 color=WallColor(distance,side);
        for (TInt y=top;y<=bottom;++y) pixels[y*stride+x]=color;
        }
    }

static void DrawFrame(RWindow& window, CWindowGc& gc, const TRect& full,
                      CFbsBitmap& bitmap)
    {
    window.BeginRedraw(full);
    gc.Activate(window);
    gc.BitBlt(TPoint(0,0),&bitmap);
    gc.Deactivate();
    window.EndRedraw();
    }

static TInt RunViewer()
    {
    CTrapCleanup* cleanup=CTrapCleanup::New();
    if (!cleanup) return KErrNoMemory;
    RWsSession session;
    TInt error=session.Connect();
    if (error!=KErrNone) { delete cleanup; return error; }
    error=RFbsSession::Connect();
    if (error!=KErrNone) { session.Close(); delete cleanup; return error; }
    {
    CWsScreenDevice screen(session);
    error=screen.Construct();
    if (error==KErrNone)
        {
        CWindowGc gc(&screen);
        error=gc.Construct();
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
                    group.EnableReceiptOfFocus(ETrue);
                    window.SetExtent(TPoint(0,0),size);
                    window.SetBackgroundColor(TRgb(5,8,14));
                    window.SetVisible(ETrue);
                    window.Activate();

                    // Start at the first Crypt3 path point, facing toward point two.
                    TReal posX=108.40, posY=69.70;
                    TReal dirX=-0.995, dirY=0.020;
                    CFbsBitmap frame;
                    error=frame.Create(size,EColor64K);
                    if (error==KErrNone)
                        {
                        frame.LockHeap(ETrue);
                        TUint16* pixels=reinterpret_cast<TUint16*>(frame.DataAddress());
                        if (!pixels) error=KErrNoMemory;
                        else DrawCrypt3(frame,size.iWidth,size.iHeight,posX,posY,dirX,dirY,pixels);
                        frame.UnlockHeap(ETrue);
                        }
                    const TRect full(0,0,size.iWidth,size.iHeight);
                    window.Invalidate(full);
                    session.Flush();

                    RTimer timer;
                    if (error==KErrNone) error=timer.CreateLocal();
                    if (error==KErrNone)
                        {
                        TRequestStatus eventStatus,redrawStatus,timerStatus;
                        session.EventReady(&eventStatus);
                        session.RedrawReady(&redrawStatus);
                        timer.After(timerStatus,50000);
                        TBool running=ETrue;
                        while (running)
                            {
                            User::WaitForAnyRequest();
                            if (eventStatus!=KRequestPending)
                                {
                                TWsEvent event;
                                session.GetEvent(event);
                                if (event.Type()==EEventKey)
                                    {
                                    TInt key=event.Key()->iCode;
                                    if (key==EKeyEscape || key==EKeyBackspace) running=EFalse;
                                    else if (key==EKeyLeftArrow || key==EKeyRightArrow)
                                        {
                                        TReal s=(key==EKeyLeftArrow)?KTurnSin:-KTurnSin;
                                        TReal ndx=dirX*KTurnCos-dirY*s;
                                        TReal ndy=dirX*s+dirY*KTurnCos;
                                        dirX=ndx; dirY=ndy;
                                        }
                                    else if (key==EKeyUpArrow || key==EKeyDownArrow)
                                        {
                                        TReal sign=(key==EKeyUpArrow)?1.0:-1.0;
                                        TReal nx=posX+dirX*KMoveStep*sign;
                                        TReal ny=posY+dirY*KMoveStep*sign;
                                        // Small-radius collision against the original walkability mask.
                                        if (IsWalkable(nx+0.18,ny) && IsWalkable(nx-0.18,ny) &&
                                            IsWalkable(nx,ny+0.18) && IsWalkable(nx,ny-0.18))
                                            { posX=nx; posY=ny; }
                                        }
                                    window.Invalidate(full);
                                    }
                                if (running) session.EventReady(&eventStatus);
                                }
                            if (redrawStatus!=KRequestPending)
                                {
                                TWsRedrawEvent redraw;
                                session.GetRedraw(redraw);
                                DrawFrame(window,gc,redraw.Rect(),frame);
                                if (running) session.RedrawReady(&redrawStatus);
                                }
                            if (timerStatus!=KRequestPending && running)
                                {
                                frame.LockHeap(ETrue);
                                TUint16* pixels=reinterpret_cast<TUint16*>(frame.DataAddress());
                                if (pixels) DrawCrypt3(frame,size.iWidth,size.iHeight,posX,posY,dirX,dirY,pixels);
                                frame.UnlockHeap(ETrue);
                                window.Invalidate(full);
                                session.Flush();
                                timer.After(timerStatus,50000);
                                }
                            }
                        timer.Cancel();
                        timer.Close();
                        }
                    frame.Reset();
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

int main() { return RunViewer(); }
