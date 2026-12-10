#include <e32base.h>
#include <e32math.h>
#include <gdi.h>
#include <fbs.h>
#include <w32std.h>
#include <e32keys.h>
#include "level_data.h"

struct TModelVertex { TInt x; TInt y; TInt z; };
struct TModelFace { TInt a; TInt u0; TInt v0; TInt b; TInt u1; TInt v1; TInt c; TInt u2; TInt v2; };
struct TModelData {
    const TModelVertex* vertices; TInt vertexCount;
    const TModelFace* faces; TInt faceCount;
    const TUint16* texture; TInt textureWidth; TInt textureHeight;
    const TModelVertex* animationFrames; TInt animationFrameCount;
    const char* name;
};
#include "crypt3_prop_data.h"

// Crypt3 first-person renderer with original wall-atlas and prop textures.
// Floor and ceiling remain flat to keep the N95 workload manageable.
static const TReal KMoveStep = 0.34;
static const TReal KTurnSin = 0.139543;
static const TReal KTurnCos = 0.990216;
static const TReal KFarClip = 13.0;
static const TReal KPropFarClip = 9.0;
static const TReal KPropFocal = 125.0;

static TInt Clamp(TInt v, TInt lo, TInt hi)
    { return v < lo ? lo : (v > hi ? hi : v); }

static TBool IsWalkable(TReal x, TReal y)
    {
    TInt ix=(TInt)x, iy=(TInt)y;
    if (ix<0 || iy<0 || ix>=KLevelWidth || iy>=KLevelHeight) return EFalse;
    return KLevelWalkable[iy*KLevelWidth+ix] != 0;
    }

static TUint16 Convert444To565(TUint16 p)
    { TInt r=(p>>8)&15,g=(p>>4)&15,b=p&15; return (TUint16)((((r<<1)|(r>>3))<<11)|(((g<<2)|(g>>2))<<5)|((b<<1)|(b>>3))); }
static TInt WrapTex(TInt v,TInt n) { if(n<=0)return 0; v%=n; return v<0?v+n:v; }

static void DrawCrypt3(CFbsBitmap& bitmap, TInt width, TInt height,
                       TReal posX, TReal posY, TReal dirX, TReal dirY,
                       TUint16* pixels, TReal* wallDepth)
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

    for (TInt x=0;x<width;++x) wallDepth[x]=KFarClip;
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
        wallDepth[x]=distance;
        TInt wallHeight=(TInt)(height/distance);
        TInt top=Clamp(horizon-wallHeight/2,0,height-1);
        TInt bottom=Clamp(horizon+wallHeight/2,0,height-1);
        TReal wallX=(side==0)?(posY+distance*rayY):(posX+distance*rayX);
        wallX-=((TInt)wallX);
        TInt texX=WrapTex((TInt)(wallX*KWallTextureWidth),KWallTextureWidth);
        if ((side==0 && rayX>0) || (side==1 && rayY<0)) texX=KWallTextureWidth-1-texX;
        for (TInt y=top;y<=bottom;++y)
            {
            TInt texY=Clamp((y-top)*KWallTextureHeight/Max(1,bottom-top+1),0,KWallTextureHeight-1);
            TUint16 texel=KWallTexture[texY*KWallTextureWidth+texX];
            TInt shade=Clamp(250-(TInt)(distance*10.0)-(side?24:0),50,250);
            TInt r=((texel>>11)&31)*shade/250, g=((texel>>5)&63)*shade/250, b=(texel&31)*shade/250;
            pixels[y*stride+x]=(TUint16)((r<<11)|(g<<5)|b);
            }
        }
    }


struct TPropVertex2D { TReal x; TReal y; TReal depth; TReal invDepth; };
struct TPropClipVertex { TReal lateral; TReal vertical; TReal depth; TReal u; TReal v; };

static TPropClipVertex InterpolatePropVertex(const TPropClipVertex& a,
                                              const TPropClipVertex& b,TReal t)
    {
    TPropClipVertex r;
    r.lateral=a.lateral+(b.lateral-a.lateral)*t;
    r.vertical=a.vertical+(b.vertical-a.vertical)*t;
    r.depth=a.depth+(b.depth-a.depth)*t;
    r.u=a.u+(b.u-a.u)*t;
    r.v=a.v+(b.v-a.v)*t;
    return r;
    }

static TPropVertex2D ProjectPropVertex(const TPropClipVertex& v,TInt width,TInt height)
    {
    TPropVertex2D r;
    r.depth=v.depth;
    r.invDepth=1.0/v.depth;
    r.x=width*0.5+v.lateral*KPropFocal/v.depth;
    r.y=height*0.5-v.vertical*KPropFocal/v.depth;
    return r;
    }

static void DrawPropTriangle(TUint16* pixels, TInt stride, TInt width, TInt height,
                             const TReal* wallDepth, const TModelData& model,
                             const TPropVertex2D& a, const TPropVertex2D& b,
                             const TPropVertex2D& c, TInt u0,TInt v0,TInt u1,TInt v1,TInt u2,TInt v2)
    {
    TReal area=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
    if (area>-0.01 && area<0.01) return;
    TInt minX=Clamp((TInt)Min(a.x,Min(b.x,c.x)),0,width-1), maxX=Clamp((TInt)Max(a.x,Max(b.x,c.x)),0,width-1);
    TInt minY=Clamp((TInt)Min(a.y,Min(b.y,c.y)),0,height-1), maxY=Clamp((TInt)Max(a.y,Max(b.y,c.y)),0,height-1);
    TReal uz0=(u0/256.0)*a.invDepth,vz0=(v0/256.0)*a.invDepth;
    TReal uz1=(u1/256.0)*b.invDepth,vz1=(v1/256.0)*b.invDepth;
    TReal uz2=(u2/256.0)*c.invDepth,vz2=(v2/256.0)*c.invDepth;
    for(TInt y=minY;y<=maxY;++y) for(TInt x=minX;x<=maxX;++x)
        {
        TReal px=x+0.5,py=y+0.5;
        TReal w0=((b.x-px)*(c.y-py)-(b.y-py)*(c.x-px))/area;
        TReal w1=((c.x-px)*(a.y-py)-(c.y-py)*(a.x-px))/area;
        TReal w2=1.0-w0-w1;
        if(w0<0.0||w1<0.0||w2<0.0) continue;
        TReal inv=w0*a.invDepth+w1*b.invDepth+w2*c.invDepth;
        if(inv<=0.0) continue;
        TReal depth=1.0/inv;
        if(depth>=wallDepth[x]||!model.texture) continue;
        TReal u=(w0*uz0+w1*uz1+w2*uz2)/inv,v=(w0*vz0+w1*vz1+w2*vz2)/inv;
        TInt tx=WrapTex((TInt)(u+0.5),model.textureWidth),ty=WrapTex((TInt)(v+0.5),model.textureHeight);
        TUint16 texel=model.texture[ty*model.textureWidth+tx];
        if(texel!=0x0F0F) pixels[y*stride+x]=Convert444To565(texel);
        }
    }
static void DrawCrypt3Props(TUint16* pixels, TInt width, TInt height,
                            TReal posX, TReal posY, TReal dirX, TReal dirY,
                            const TReal* wallDepth)
    {
    if (!pixels || !wallDepth) return;
    TInt stride=CFbsBitmap::ScanLineLength(width,EColor64K)/2;
    TReal rightX=-dirY, rightY=dirX;
    TInt order[64];
    TReal distances[64];
    TInt count=Min(KCrypt3PropCount,64);
    for (TInt i=0;i<count;++i)
        {
        const TCrypt3PropPlacement& p=KCrypt3PropPlacements[i];
        TReal dx=p.x-posX, dy=p.y-posY;
        distances[i]=dx*dx+dy*dy;
        order[i]=i;
        }
    for (TInt i=0;i<count;++i)
        for (TInt j=i+1;j<count;++j)
            if (distances[order[j]]>distances[order[i]])
                { TInt t=order[i]; order[i]=order[j]; order[j]=t; }

    for (TInt n=0;n<count;++n)
        {
        const TCrypt3PropPlacement& p=KCrypt3PropPlacements[order[n]];
        TReal dx=p.x-posX, dy=p.y-posY;
        TReal centerDepth=dx*dirX+dy*dirY;
        if (centerDepth<=0.25 || centerDepth>KPropFarClip) continue;
        const TModelData& model=KCrypt3PropModels[p.modelIndex];
        if (!model.vertices || !model.faces || model.vertexCount<=0 || model.vertexCount>64) continue;
        TPropClipVertex camera[64];
        TReal cs=1.0, sn=0.0;
        Math::Sin(sn,p.yaw);
        Math::Cos(cs,p.yaw);
        for (TInt v=0;v<model.vertexCount;++v)
            {
            const TModelVertex& src=model.vertices[v];
            TReal lx=src.x/256.0, ly=src.y/256.0, lz=src.z/256.0;
            TReal rx=lx*cs-lz*sn;
            TReal ry=lx*sn+lz*cs;
            TReal vx=(p.x+rx)-posX, vy=(p.y+ry)-posY;
            camera[v].depth=vx*dirX+vy*dirY;
            camera[v].lateral=vx*rightX+vy*rightY;
            camera[v].vertical=ly+p.z-1.35;
            }
        for (TInt f=0;f<model.faceCount;++f)
            {
            const TModelFace& face=model.faces[f];
            if (face.a<0 || face.b<0 || face.c<0 ||
                face.a>=model.vertexCount || face.b>=model.vertexCount || face.c>=model.vertexCount) continue;
            TPropClipVertex input[3], output[4];
            TInt indices[3]={face.a,face.b,face.c};
            TInt uv[3][2]={{face.u0,face.v0},{face.u1,face.v1},{face.u2,face.v2}};
            for(TInt k=0;k<3;++k)
                {
                input[k]=camera[indices[k]];
                input[k].u=uv[k][0]/256.0;
                input[k].v=uv[k][1]/256.0;
                }
            TInt outCount=0;
            const TReal nearDepth=0.28;
            for(TInt k=0;k<3;++k)
                {
                const TPropClipVertex& a=input[k];
                const TPropClipVertex& b=input[(k+1)%3];
                TBool aInside=(a.depth>=nearDepth), bInside=(b.depth>=nearDepth);
                if(aInside && bInside) output[outCount++]=b;
                else if(aInside && !bInside)
                    {
                    TReal t=(nearDepth-a.depth)/(b.depth-a.depth);
                    output[outCount++]=InterpolatePropVertex(a,b,t);
                    }
                else if(!aInside && bInside)
                    {
                    TReal t=(nearDepth-a.depth)/(b.depth-a.depth);
                    output[outCount++]=InterpolatePropVertex(a,b,t);
                    output[outCount++]=b;
                    }
                }
            if(outCount<3) continue;
            TPropVertex2D projected[4];
            for(TInt k=0;k<outCount;++k) projected[k]=ProjectPropVertex(output[k],width,height);
            for(TInt k=1;k<outCount-1;++k)
                DrawPropTriangle(pixels,stride,width,height,wallDepth,model,
                    projected[0],projected[k],projected[k+1],
                    (TInt)(output[0].u*256.0),(TInt)(output[0].v*256.0),
                    (TInt)(output[k].u*256.0),(TInt)(output[k].v*256.0),
                    (TInt)(output[k+1].u*256.0),(TInt)(output[k+1].v*256.0));
            }
        }
    }

static const TUint8 KSmallGlyphs[13][5] = {
    {7,5,5,5,7}, // 0
    {2,6,2,2,7}, // 1
    {7,1,7,4,7}, // 2
    {7,1,7,1,7}, // 3
    {5,5,7,1,1}, // 4
    {7,4,7,1,7}, // 5
    {7,4,7,5,7}, // 6
    {7,1,1,1,1}, // 7
    {7,5,7,5,7}, // 8
    {7,5,7,1,7}, // 9
    {6,5,6,5,5}, // F
    {6,5,6,4,4}, // P
    {3,4,2,1,6}  // S
};

static void DrawFpsOverlay(TUint16* pixels, TInt width, TInt height, TInt fps)
    {
    if (!pixels || width<40 || height<12) return;
    TInt stride=CFbsBitmap::ScanLineLength(width,EColor64K)/2;
    const TUint16 green=0x07E0;
    TInt x=5, y=5;
    const TInt scale=2;
    const TInt text[4]={10,11,12, -1};
    for(TInt n=0;n<4;++n)
        {
        TInt glyph=text[n];
        if(glyph<0) { x+=2*scale; continue; }
        for(TInt gy=0;gy<5;++gy)
            for(TInt gx=0;gx<3;++gx)
                if(KSmallGlyphs[glyph][gy]&(1<<(2-gx)))
                    for(TInt sy=0;sy<scale;++sy)
                        for(TInt sx=0;sx<scale;++sx)
                            {
                            TInt px=x+gx*scale+sx, py=y+gy*scale+sy;
                            if(px>=0&&px<width&&py>=0&&py<height) pixels[py*stride+px]=green;
                            }
        x+=4*scale;
        }
    if(fps<0) fps=0;
    if(fps>999) fps=999;
    TInt divisor=(fps>=100)?100:((fps>=10)?10:1);
    TInt digits=(fps>=100)?3:((fps>=10)?2:1);
    for(TInt d=0;d<digits;++d)
        {
        TInt digit=(fps/divisor)%10;
        for(TInt gy=0;gy<5;++gy)
            for(TInt gx=0;gx<3;++gx)
                if(KSmallGlyphs[digit][gy]&(1<<(2-gx)))
                    for(TInt sy=0;sy<scale;++sy)
                        for(TInt sx=0;sx<scale;++sx)
                            {
                            TInt px=x+gx*scale+sx, py=y+gy*scale+sy;
                            if(px>=0&&px<width&&py>=0&&py<height) pixels[py*stride+px]=green;
                            }
        x+=4*scale;
        divisor/=10;
        if(divisor<1) divisor=1;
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
                    TReal* wallDepth=new TReal[size.iWidth];
                    TInt fpsValue=0, fpsFrames=0;
                    TTime fpsWindowStart; fpsWindowStart.HomeTime();
                    if (!wallDepth) error=KErrNoMemory;
                    if (error==KErrNone) error=frame.Create(size,EColor64K);
                    if (error==KErrNone)
                        {
                        frame.LockHeap(ETrue);
                        TUint16* pixels=reinterpret_cast<TUint16*>(frame.DataAddress());
                        if (!pixels) error=KErrNoMemory;
                        else { DrawCrypt3(frame,size.iWidth,size.iHeight,posX,posY,dirX,dirY,pixels,wallDepth); DrawCrypt3Props(pixels,size.iWidth,size.iHeight,posX,posY,dirX,dirY,wallDepth); }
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
                                        TReal s=(key==EKeyLeftArrow)?-KTurnSin:KTurnSin;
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
                                if (pixels) { DrawCrypt3(frame,size.iWidth,size.iHeight,posX,posY,dirX,dirY,pixels,wallDepth); DrawCrypt3Props(pixels,size.iWidth,size.iHeight,posX,posY,dirX,dirY,wallDepth); fpsFrames++; TTime fpsNow; fpsNow.HomeTime(); TInt64 fpsElapsed=(fpsNow.MicroSecondsFrom(fpsWindowStart)).Int64(); if(fpsElapsed>=1000000) { fpsValue=(TInt)((fpsFrames*1000000LL)/fpsElapsed); fpsFrames=0; fpsWindowStart=fpsNow; } DrawFpsOverlay(pixels,size.iWidth,size.iHeight,fpsValue); }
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
                    delete[] wallDepth;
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
