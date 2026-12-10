#include <e32base.h>
#include <e32math.h>
#include <gdi.h>
#include <fbs.h>
#include <w32std.h>
#include "model_data.h"

// Step188: first real-time 3D scene, using the validated goblin mesh renderer and a procedural dungeon room.

struct TProjectedPoint
    {
    TPoint iPoint;
    // Reciprocal camera depth: larger values are closer to the camera.
    TReal iInvDepth;
    };

static void CalculateModelBounds(const TModelData& aModel, TReal& aCenterX,
                                 TReal& aCenterY, TReal& aCenterZ,
                                 TReal& aScale)
    {
    TInt minX = aModel.vertices[0].x, maxX = minX;
    TInt minY = aModel.vertices[0].y, maxY = minY;
    TInt minZ = aModel.vertices[0].z, maxZ = minZ;
    for (TInt i = 1; i < aModel.vertexCount; ++i)
        {
        const TModelVertex& v = aModel.vertices[i];
        if (v.x < minX) minX = v.x;
        if (v.x > maxX) maxX = v.x;
        if (v.y < minY) minY = v.y;
        if (v.y > maxY) maxY = v.y;
        if (v.z < minZ) minZ = v.z;
        if (v.z > maxZ) maxZ = v.z;
        }
    aCenterX = (minX + maxX) / 512.0;
    aCenterY = (minY + maxY) / 512.0;
    aCenterZ = (minZ + maxZ) / 512.0;
    TReal sx = (maxX - minX) / 256.0;
    TReal sy = (maxY - minY) / 256.0;
    TReal sz = (maxZ - minZ) / 256.0;
    TReal span = sx;
    if (sy > span) span = sy;
    if (sz > span) span = sz;
    if (span < 0.01) span = 1.0;
    aScale = 1.8 / span;
    }

static void ProjectModel(const TModelData& aModel,
                         const TModelVertex* aVerticesA,
                         const TModelVertex* aVerticesB, TReal aBlend,
                         TProjectedPoint* aOut,
                         TReal aCX, TReal aCY, TReal aCZ, TReal aScale,
                         TInt aWidth, TInt aHeight, TReal aSinYaw, TReal aCosYaw,
                         TReal aCameraX, TReal aCameraY, TReal aCameraZ,
                         TReal aCameraPitch)
    {
    const TReal focal = (aWidth < aHeight ? aWidth : aHeight) * 1.05;
    for (TInt i = 0; i < aModel.vertexCount; ++i)
        {
        // Blend corresponding vertices between adjacent source poses.
        // Topology and vertex order are shared by all embedded animation frames.
        TReal sourceX = aVerticesA[i].x +
                       (aVerticesB[i].x - aVerticesA[i].x) * aBlend;
        TReal sourceY = aVerticesA[i].y +
                       (aVerticesB[i].y - aVerticesA[i].y) * aBlend;
        TReal sourceZ = aVerticesA[i].z +
                       (aVerticesB[i].z - aVerticesA[i].z) * aBlend;
        TReal x = (sourceX / 256.0 - aCX) * aScale;
        TReal y = (sourceY / 256.0 - aCY) * aScale;
        TReal z = (sourceZ / 256.0 - aCZ) * aScale;
        // Transform the fixed world-space NPC into the first-person camera.
        TReal dx = x - aCameraX;
        TReal dy = y - aCameraY;
        TReal dz = z + 4.0 - aCameraZ;
        TReal rx = dx * aCosYaw - dz * aSinYaw;
        TReal rz = dx * aSinYaw + dz * aCosYaw;
        TReal cp = 1.0;
        TReal sp = aCameraPitch;
        TReal ry = dy * cp - rz * sp;
        TReal rz2 = dy * sp + rz * cp;
        TReal depth = rz2;
        if (depth < 0.7) depth = 0.7;
        TReal f = focal / depth;
        aOut[i].iPoint = TPoint(aWidth / 2 + (TInt)(rx * f),
                                aHeight / 2 - (TInt)(ry * f));
        aOut[i].iInvDepth = 1.0 / depth;
        }
    }

static TInt ClampInt(TInt aValue, TInt aMin, TInt aMax)
    {
    if (aValue < aMin) return aMin;
    if (aValue > aMax) return aMax;
    return aValue;
    }

static TUint16 Convert444To565(TUint16 aPixel)
    {
    TInt r = (aPixel >> 8) & 15;
    TInt g = (aPixel >> 4) & 15;
    TInt b = aPixel & 15;
    return (TUint16)(((r << 1 | r >> 3) << 11) |
                     ((g << 2 | g >> 2) << 5) |
                     (b << 1 | b >> 3));
    }

static TInt WrapTextureCoordinate(TInt aCoordinate, TInt aSize)
    {
    if (aSize <= 0) return 0;
    TInt result = aCoordinate % aSize;
    if (result < 0) result += aSize;
    return result;
    }

/*
 * Approximate (numerator * 65536) / denominator using a normalized
 * reciprocal table. The 10-bit mantissa table replaces ARMv5 64-bit
 * division in the scanline texture mapper. About 0.2% mantissa error
 * is acceptable for texture sampling at N95 display resolution.
 */
static TInt64 FastDivideQ16(TInt64 numerator, TInt64 denominator)
    {
    static TInt reciprocal[1024];
    static TBool initialized = EFalse;
    if (!initialized)
        {
        for (TInt i=512; i<1024; ++i)
            reciprocal[i]=(1<<26)/i;
        initialized=ETrue;
        }
    if (denominator <= 0) denominator=1;
    TInt shift=0;
    while (denominator >= 1024)
        {
        denominator >>= 1;
        ++shift;
        }
    while (denominator < 512)
        {
        denominator <<= 1;
        --shift;
        }
    TInt64 product=numerator*(TInt64)reciprocal[(TInt)denominator];
    TInt rightShift=10+shift;
    if (rightShift >= 0) return product >> rightShift;
    return product << (-rightShift);
    }

// Fixed-function software scene backdrop: a small dungeon room around the
// validated goblin mesh. The background depth is deliberately very small so
// the existing perspective-correct model rasterizer draws the NPC in front.
static TPoint ProjectScenePoint(TReal x, TReal y, TReal z,
                                TInt width, TInt height)
    {
    TReal rx = x * 0.8660254 + z * 0.5;
    TReal rz = -x * 0.5 + z * 0.8660254;
    TReal ry = y * 0.9063078 - rz * 0.4226183;
    TReal rz2 = y * 0.4226183 + rz * 0.9063078;
    TReal depth = rz2 + 3.6;
    if (depth < 0.7) depth = 0.7;
    TReal focal = (width < height ? width : height) * 1.05;
    TReal f = focal / depth;
    return TPoint(width / 2 + (TInt)(rx * f),
                  height / 2 - (TInt)(ry * f));
    }

static void DrawSceneLine(TUint16* pixels, TInt stride,
                          TInt width, TInt height,
                          const TPoint& a, const TPoint& b,
                          TUint16 color)
    {
    TInt x0=a.iX, y0=a.iY, x1=b.iX, y1=b.iY;
    TInt dx=Abs(x1-x0), sx=(x0<x1?1:-1);
    TInt dy=-Abs(y1-y0), sy=(y0<y1?1:-1);
    TInt err=dx+dy;
    for (;;)
        {
        if (x0>=0 && x0<width && y0>=0 && y0<height)
            pixels[y0*stride+x0]=color;
        if (x0==x1 && y0==y1) break;
        TInt e2=2*err;
        if (e2>=dy) { err+=dy; x0+=sx; }
        if (e2<=dx) { err+=dx; y0+=sy; }
        }
    }

static void DrawDungeonBackdrop(TUint16* pixels, TInt stride,
                                TInt width, TInt height)
    {
    // Screen-space perspective room: broad, high-contrast wall planes remain
    // visible on the N95's small display even with its narrow viewing area.
    const TInt left=width/7;
    const TInt right=width-left;
    const TInt top=height/5;
    const TInt horizon=height*2/5;
    const TInt floorTop=height*3/5;
    const TInt bottom=height*9/10;
    const TInt center=width/2;

    // Rear wall and two receding side walls, built from bright stone courses.
    DrawSceneLine(pixels,stride,width,height,TPoint(left,top),TPoint(right,top),0x8C51);
    DrawSceneLine(pixels,stride,width,height,TPoint(left,top),TPoint(left,floorTop),0x7BEF);
    DrawSceneLine(pixels,stride,width,height,TPoint(right,top),TPoint(right,floorTop),0x7BEF);
    DrawSceneLine(pixels,stride,width,height,TPoint(left,floorTop),TPoint(right,floorTop),0x7BEF);
    DrawSceneLine(pixels,stride,width,height,TPoint(0,horizon),TPoint(left,top),0x9CD3);
    DrawSceneLine(pixels,stride,width,height,TPoint(width,horizon),TPoint(right,top),0x9CD3);
    DrawSceneLine(pixels,stride,width,height,TPoint(0,bottom),TPoint(left,floorTop),0x7BEF);
    DrawSceneLine(pixels,stride,width,height,TPoint(width,bottom),TPoint(right,floorTop),0x7BEF);

    // Rear-wall masonry courses and vertical joints.
    for (TInt row=0; row<=5; ++row)
        {
        TInt y=top+(floorTop-top)*row/5;
        DrawSceneLine(pixels,stride,width,height,TPoint(left,y),TPoint(right,y),0x632C);
        }
    for (TInt col=0; col<=4; ++col)
        {
        TInt x=left+(right-left)*col/4;
        DrawSceneLine(pixels,stride,width,height,TPoint(x,top),TPoint(x,floorTop),0x632C);
        }

    // Side-wall courses converge toward the rear corners.
    for (TInt row=1; row<=5; ++row)
        {
        TInt y=horizon+(bottom-horizon)*row/5;
        TInt lx=left*row/5;
        TInt rx=width-(width-right)*row/5;
        DrawSceneLine(pixels,stride,width,height,TPoint(lx,y),TPoint(left,top+(floorTop-top)*row/5),0x632C);
        DrawSceneLine(pixels,stride,width,height,TPoint(right,top+(floorTop-top)*row/5),TPoint(rx,y),0x632C);
        }
    for (TInt row=1; row<=4; ++row)
        {
        TInt y=horizon+(bottom-horizon)*row/5;
        DrawSceneLine(pixels,stride,width,height,TPoint(0,y),TPoint(left,y-(y-horizon)/3),0x4A49);
        DrawSceneLine(pixels,stride,width,height,TPoint(width,y),TPoint(right,y-(y-horizon)/3),0x4A49);
        }

    // Stone floor with perspective seams, using a brighter neutral palette.
    DrawSceneLine(pixels,stride,width,height,TPoint(0,bottom),TPoint(width,bottom),0x7BEF);
    for (TInt col=0; col<=8; ++col)
        {
        TInt x=width*col/8;
        TInt nearX=x;
        TInt farX=center+(x-center)/3;
        DrawSceneLine(pixels,stride,width,height,TPoint(farX,floorTop),TPoint(nearX,bottom),0x5ACB);
        }
    for (TInt row=1; row<=6; ++row)
        {
        TInt y=floorTop+(bottom-floorTop)*row/6;
        DrawSceneLine(pixels,stride,width,height,TPoint(0,y),TPoint(width,y),0x39E7);
        }
    }
static void RasterizeDepthTriangle(TReal* aDepth, TInt aWidth, TInt aHeight,
                                     TInt aStride, const TProjectedPoint& p0,
                                     const TProjectedPoint& p1,
                                     const TProjectedPoint& p2)
    {
    TInt x0=p0.iPoint.iX, y0=p0.iPoint.iY;
    TInt x1=p1.iPoint.iX, y1=p1.iPoint.iY;
    TInt x2=p2.iPoint.iX, y2=p2.iPoint.iY;
    TReal area=(TReal)(x1-x0)*(y2-y0)-(TReal)(y1-y0)*(x2-x0);
    if (Abs((TInt)area) < 1) return;
    TInt minX=ClampInt(Min(x0,Min(x1,x2)),0,aWidth-1);
    TInt maxX=ClampInt(Max(x0,Max(x1,x2)),0,aWidth-1);
    TInt minY=ClampInt(Min(y0,Min(y1,y2)),0,aHeight-1);
    TInt maxY=ClampInt(Max(y0,Max(y1,y2)),0,aHeight-1);
    for (TInt y=minY; y<=maxY; ++y)
        for (TInt x=minX; x<=maxX; ++x)
            {
            TReal px=x+0.5, py=y+0.5;
            TReal w0=((x1-px)*(y2-py)-(y1-py)*(x2-px))/area;
            TReal w1=((x2-px)*(y0-py)-(y2-py)*(x0-px))/area;
            TReal w2=1.0-w0-w1;
            if (w0 < -0.001 || w1 < -0.001 || w2 < -0.001) continue;
            TReal invDepth=w0*p0.iInvDepth+w1*p1.iInvDepth+w2*p2.iInvDepth;
            TInt index=y*aStride+x;
            if (invDepth > aDepth[index]) aDepth[index]=invDepth;
            }
    }

static void DrawDepthLine(TUint16* aPixels, const TReal* aDepth,
                          TInt aStride, TInt aWidth, TInt aHeight,
                          const TProjectedPoint& p0, const TProjectedPoint& p1)
    {
    TInt x0=p0.iPoint.iX, y0=p0.iPoint.iY;
    TInt x1=p1.iPoint.iX, y1=p1.iPoint.iY;
    TInt dx=Abs(x1-x0), sx=(x0<x1?1:-1);
    TInt dy=-Abs(y1-y0), sy=(y0<y1?1:-1);
    TInt err=dx+dy;
    TInt steps=Max(dx,-dy);
    TInt step=0;
    for (;;)
        {
        if (x0>=0 && x0<aWidth && y0>=0 && y0<aHeight)
            {
            TReal t=(steps>0?(TReal)step/steps:0.0);
            TReal invDepth=p0.iInvDepth+(p1.iInvDepth-p0.iInvDepth)*t;
            TInt index=y0*aStride+x0;
            // Small tolerance keeps shared triangle edges stable despite
            // integer pixel rounding during depth rasterization.
            if (invDepth+0.012 >= aDepth[index])
                aPixels[index]=0xFFFF;
            }
        if (x0==x1 && y0==y1) break;
        TInt e2=2*err;
        if (e2>=dy) { err+=dy; x0+=sx; }
        if (e2<=dx) { err+=dx; y0+=sy; }
        ++step;
        }
    }

static TInt ProjectedFaceFacing(const TModelFace& aFace,
                                    const TProjectedPoint* aProjected,
                                    TInt aVertexCount)
    {
    if (aFace.a < 0 || aFace.b < 0 || aFace.c < 0 ||
        aFace.a >= aVertexCount || aFace.b >= aVertexCount ||
        aFace.c >= aVertexCount) return 0;
    TInt x0=aProjected[aFace.a].iPoint.iX;
    TInt y0=aProjected[aFace.a].iPoint.iY;
    TInt x1=aProjected[aFace.b].iPoint.iX;
    TInt y1=aProjected[aFace.b].iPoint.iY;
    TInt x2=aProjected[aFace.c].iPoint.iX;
    TInt y2=aProjected[aFace.c].iPoint.iY;
    TInt64 area = (TInt64)(x1-x0)*(y2-y0) - (TInt64)(y1-y0)*(x2-x0);
    if (area > 0) return 1;
    if (area < 0) return -1;
    return 0;
    }

static TBool FacesShareEdge(const TModelFace& a, const TModelFace& b,
                            TInt v0, TInt v1)
    {
    TInt matches = 0;
    TInt av[3] = {a.a, a.b, a.c};
    TInt bv[3] = {b.a, b.b, b.c};
    TBool has0 = EFalse, has1 = EFalse;
    for (TInt i=0; i<3; ++i)
        {
        if (av[i] == v0) has0 = ETrue;
        if (av[i] == v1) has1 = ETrue;
        }
    if (!has0 || !has1) return EFalse;
    for (TInt i=0; i<3; ++i)
        for (TInt k=0; k<3; ++k)
            if (bv[k] == av[i]) ++matches;
    return (matches >= 2);
    }


static TUint16 TinyGlyph(char c)
    {
    switch (c)
        {
        case 'F': return 0x79E4;
        case 'P': return 0x7BE4;
        case 'S': return 0x79CF;
        case 'C': return 0x79E6;
        case 'U': return 0x6B6F;
        case 'M': return 0x6F6F;
        case 'A': return 0x7BED;
        case 'E': return 0x79E6;
        case 'R': return 0x7BE9;
        case '0': return 0x7B6F;
        case '1': return 0x2C97;
        case '2': return 0x73E7;
        case '3': return 0x73CF;
        case '4': return 0x5BE9;
        case '5': return 0x7DCF; 
        case '6': return 0x79EF;
        case '7': return 0x7249;
        case '8': return 0x7DEF;
        case '9': return 0x7DE7;
        default: return 0;
        }
    }

static void DrawStatsOverlay(TUint16* pixels, TInt stride, TInt width,
                              TInt height, TInt fps, TInt cpuPercent,
                              TInt memoryKb)
    {
    if (!pixels || width < 64 || height < 38) return;
    if (fps < 0) fps = 0;
    if (fps > 99) fps = 99;
    if (cpuPercent < 0) cpuPercent = 0;
    if (cpuPercent > 99) cpuPercent = 99;
    if (memoryKb < 0) memoryKb = 0;
    TInt memoryMb = memoryKb / 1024;
    if (memoryMb > 999) memoryMb = 999;
    char lines[3][6] = {
        {'F','P','S',(char)('0'+fps/10),(char)('0'+fps%10),0},
        {'C','P','U',(char)('0'+cpuPercent/10),(char)('0'+cpuPercent%10),0},
        {'M','E','M',(char)('0'+memoryMb/100),(char)('0'+(memoryMb/10)%10),(char)('0'+memoryMb%10)}
    };
    for (TInt py=0; py<38 && py<height; ++py)
        for (TInt px=0; px<64 && px<width; ++px)
            pixels[py*stride+px]=0x0000;
    for (TInt line=0; line<3; ++line)
        {
        TInt x=2, y=1+line*12;
        for (TInt n=0; n<6 && lines[line][n]; ++n)
            {
            TUint16 bits=TinyGlyph(lines[line][n]);
            for (TInt gy=0; gy<5; ++gy)
                for (TInt gx=0; gx<3; ++gx)
                    if (bits & (1 << (14-(gy*3+gx))))
                        {
                        TInt px=x+gx*2, py=y+gy*2;
                        if (px+1<width && py+1<height)
                            {
                            pixels[py*stride+px]=0x07E0;
                            pixels[py*stride+px+1]=0x07E0;
                            pixels[(py+1)*stride+px]=0x07E0;
                            pixels[(py+1)*stride+px+1]=0x07E0;
                            }
                        }
            x+=8;
            }
        }
    }

static void DrawTexturedModel(CFbsBitmap& aBitmap, const TModelData& aModel,
                               TInt aWidth, TInt aHeight,
                               TReal aSinYaw, TReal aCosYaw, TReal aAnimationPosition,
                               TInt aFps, TInt aCpuPercent, TInt aMemoryKb,
                               TReal aCameraX, TReal aCameraY, TReal aCameraZ,
                               TReal aCameraPitch,
                               TProjectedPoint* projected, TUint16* depth)
    {
    if (aModel.vertexCount <= 0 || aModel.vertexCount > 2048 ||
        aModel.faceCount <= 0 || aModel.faceCount > 8192 ||
        aModel.textureWidth <= 0 || aModel.textureHeight <= 0 ||
        aWidth <= 0 || aHeight <= 0) return;
    TReal cx=0.0, cy=0.0, cz=0.0, scale=1.0;
    CalculateModelBounds(aModel,cx,cy,cz,scale);
    // Scratch arrays are allocated once by RunViewer and reused for every frame.
    // Avoiding per-frame heap allocation/free reduces allocator overhead and fragmentation.
    if (!projected || !depth) return;
    TInt stride=CFbsBitmap::ScanLineLength(aWidth,EColor64K)/2;

    // Select one of the source model's embedded geometry poses.
    TInt poseCount = Max(1, aModel.animationFrameCount);
    // Keep animation position in a continuous source-frame coordinate.
    TReal wrappedPosition = aAnimationPosition;
    while (wrappedPosition >= poseCount) wrappedPosition -= poseCount;
    while (wrappedPosition < 0.0) wrappedPosition += poseCount;
    TInt pose = (TInt)wrappedPosition;
    TInt nextPose = (pose + 1) % poseCount;
    TReal blend = wrappedPosition - pose;
    const TModelVertex* poseA = aModel.animationFrames + pose*aModel.vertexCount;
    const TModelVertex* poseB = aModel.animationFrames + nextPose*aModel.vertexCount;
    // Interpolate model-space vertices before projection. This inserts smooth
    // in-between poses without changing the source animation's playback speed.
    ProjectModel(aModel,poseA,poseB,blend,projected,cx,cy,cz,scale,
                 aWidth,aHeight,aSinYaw,aCosYaw,
                 aCameraX,aCameraY,aCameraZ,aCameraPitch);
    aBitmap.LockHeap(ETrue);
    TUint16* pixels=reinterpret_cast<TUint16*>(aBitmap.DataAddress());
    if (!pixels)
        {
        aBitmap.UnlockHeap(ETrue);
        return;
        }
    // Only visible pixels are sampled by the rasterizer. Do not clear scanline
    // padding: it is never addressed as a screen pixel or depth sample.
    for (TInt y=0;y<aHeight;++y)
        {
        TInt row=y*stride;
        for (TInt x=0;x<aWidth;++x)
            {
            pixels[row+x]=0x0841;
            depth[row+x]=0;
            }
        }

    DrawDungeonBackdrop(pixels,stride,aWidth,aHeight);

    for (TInt i=0;i<aModel.faceCount;++i)
        {
        const TModelFace& face=aModel.faces[i];
        if (face.a<0 || face.b<0 || face.c<0 ||
            face.a>=aModel.vertexCount || face.b>=aModel.vertexCount ||
            face.c>=aModel.vertexCount) continue;

        const TProjectedPoint& p0=projected[face.a];
        const TProjectedPoint& p1=projected[face.b];
        const TProjectedPoint& p2=projected[face.c];
        TReal x0=p0.iPoint.iX, y0=p0.iPoint.iY;
        TReal x1=p1.iPoint.iX, y1=p1.iPoint.iY;
        TReal x2=p2.iPoint.iX, y2=p2.iPoint.iY;
        TReal area=(x1-x0)*(y2-y0)-(y1-y0)*(x2-x0);
        if (area > -0.001 && area < 0.001) continue;

        TInt minX=ClampInt(Min((TInt)x0,Min((TInt)x1,(TInt)x2)),0,aWidth-1);
        TInt maxX=ClampInt(Max((TInt)x0,Max((TInt)x1,(TInt)x2)),0,aWidth-1);
        TInt minY=ClampInt(Min((TInt)y0,Min((TInt)y1,(TInt)y2)),0,aHeight-1);
        TInt maxY=ClampInt(Max((TInt)y0,Max((TInt)y1,(TInt)y2)),0,aHeight-1);

        // Fixed-point barycentric coverage and depth, with perspective-correct
        // UVs interpolated across each scanline. Only four 64-bit divisions
        // are performed per triangle row, not per pixel or every few pixels.
        const TInt64 areaI=(TInt64)(x1-x0)*(y2-y0)-(TInt64)(y1-y0)*(x2-x0);
        if (areaI == 0) continue;
        const TInt64 q=65536;
        const TInt w0dx=(TInt)(((TInt64)(y1-y2)*q)/areaI);
        const TInt w0dy=(TInt)(((TInt64)(x2-x1)*q)/areaI);
        const TInt w1dx=(TInt)(((TInt64)(y2-y0)*q)/areaI);
        const TInt w1dy=(TInt)(((TInt64)(x0-x2)*q)/areaI);
        const TInt64 sx2=(TInt64)minX*2+1;
        const TInt64 sy2=(TInt64)minY*2+1;
        const TInt64 den=areaI*4;
        TInt rowW0=(TInt)((((TInt64)(2*x1-sx2)*(2*y2-sy2)-
                            (TInt64)(2*y1-sy2)*(2*x2-sx2))*q)/den);
        TInt rowW1=(TInt)((((TInt64)(2*x2-sx2)*(2*y0-sy2)-
                            (TInt64)(2*y2-sy2)*(2*x0-sx2))*q)/den);
        const TInt64 u0=face.u0, u1=face.u1, u2=face.u2;
        const TInt64 v0=face.v0, v1=face.v1, v2=face.v2;
        const TInt d0=(TInt)(p0.iInvDepth*20000.0);
        const TInt d1=(TInt)(p1.iInvDepth*20000.0);
        const TInt d2=(TInt)(p2.iInvDepth*20000.0);
        const TInt64 w0StepX=(TInt64)w0dx;
        const TInt64 w1StepX=(TInt64)w1dx;
        for (TInt y=minY;y<=maxY;++y)
            {
            TInt w0=rowW0, w1=rowW1;
            TInt endW0=w0+w0dx*(maxX-minX);
            TInt endW1=w1+w1dx*(maxX-minX);
            TInt startW2=65536-w0-w1;
            TInt endW2=65536-endW0-endW1;
            TInt64 startDen=(TInt64)w0*d0+(TInt64)w1*d1+(TInt64)startW2*d2;
            TInt64 endDen=(TInt64)endW0*d0+(TInt64)endW1*d1+(TInt64)endW2*d2;
            if (startDen<=0) startDen=1;
            if (endDen<=0) endDen=1;
            TInt64 uNumerator=(TInt64)w0*u0*d0+(TInt64)w1*u1*d1+(TInt64)startW2*u2*d2;
            TInt64 vNumerator=(TInt64)w0*v0*d0+(TInt64)w1*v1*d1+(TInt64)startW2*v2*d2;
            TInt64 uEndNumerator=(TInt64)endW0*u0*d0+(TInt64)endW1*u1*d1+(TInt64)endW2*u2*d2;
            TInt64 vEndNumerator=(TInt64)endW0*v0*d0+(TInt64)endW1*v1*d1+(TInt64)endW2*v2*d2;
            TInt64 uStart=FastDivideQ16(uNumerator,startDen);
            TInt64 vStart=FastDivideQ16(vNumerator,startDen);
            TInt64 uEnd=FastDivideQ16(uEndNumerator,endDen);
            TInt64 vEnd=FastDivideQ16(vEndNumerator,endDen);
            TInt span=Max(1,maxX-minX);
            TInt spanReciprocal=(1<<24)/span;
            TInt64 uStep=((uEnd-uStart)*spanReciprocal)>>24;
            TInt64 vStep=((vEnd-vStart)*spanReciprocal)>>24;
            TInt64 uq=uStart, vq=vStart;
            TInt64 dQ=((TInt64)d2<<16)+(TInt64)w0*(d0-d2)+(TInt64)w1*(d1-d2);
            TInt64 dDx=(w0StepX*(d0-d2)+w1StepX*(d1-d2));
            TInt index=y*stride+minX;
            for (TInt x=minX;x<=maxX;++x)
                {
                TInt w2=65536-w0-w1;
                TInt depthKey=(TInt)(dQ>>16);
                if (w0>=-66 && w1>=-66 && w2>=-66 && depthKey>depth[index])
                    {
                    TInt tx=WrapTextureCoordinate((TInt)(uq>>24),aModel.textureWidth);
                    TInt ty=WrapTextureCoordinate((TInt)(vq>>24),aModel.textureHeight);
                    TUint16 texel=aModel.texture[ty*aModel.textureWidth+tx];
                    if (texel!=0x0F0F)
                        {
                        pixels[index]=Convert444To565(texel);
                        depth[index]=(TUint16)Min(depthKey,65535);
                        }
                    }
                ++w0; // overwritten below by exact fixed-point x-step
                w0-=1;
                w0+=w0dx; w1+=w1dx;
                uq+=uStep; vq+=vStep; dQ+=dDx;
                ++index;
                }
            rowW0+=w0dy; rowW1+=w1dy;
            }
        }
    DrawStatsOverlay(pixels,stride,aWidth,aHeight,aFps,aCpuPercent,aMemoryKb);
    aBitmap.UnlockHeap(ETrue);
    }

static void DrawCurrentFrame(RWindow& aWindow, CWindowGc& aGc,
                             const TRect& aRect, CFbsBitmap& aBitmap)
    {
    aWindow.BeginRedraw(aRect);
    aGc.Activate(aWindow);
    aGc.BitBlt(TPoint(0,0), &aBitmap);
    aGc.Deactivate();
    aWindow.EndRedraw();
    }

static TInt RunViewer()
    {
    CTrapCleanup* cleanup = CTrapCleanup::New();
    if (!cleanup) return KErrNoMemory;
    RWsSession session;
    TInt error = session.Connect();
    if (error != KErrNone) { delete cleanup; return error; }
    error = RFbsSession::Connect();
    if (error != KErrNone) { session.Close(); delete cleanup; return error; }

    {
    CWsScreenDevice screen(session);
    error = screen.Construct();
    if (error == KErrNone)
        {
        CWindowGc gc(&screen);
        error = gc.Construct();
        if (error == KErrNone)
            {
            TSize size = screen.SizeInPixels();
            RWindowGroup group(session);
            error = group.Construct(1, ETrue);
            if (error == KErrNone)
                {
                RWindow window(session);
                error = window.Construct(group, 2);
                if (error == KErrNone)
                    {
                    group.SetOrdinalPosition(0);
                    window.SetExtent(TPoint(0,0), size);
                    window.SetBackgroundColor(TRgb(5,9,17));
                    window.SetVisible(ETrue);
                    window.Activate();

                    TBool running = ETrue;
                    const TRect full(0,0,size.iWidth,size.iHeight);
                    // First-person camera. D-pad up/down moves, left/right turns.
                    TReal cameraYaw = 0.0;
                    TReal sinYaw = 0.0;
                    TReal cosYaw = 1.0;
                    TReal cameraX = 0.0;
                    TReal cameraY = -0.15;
                    TReal cameraZ = 0.0;
                    TReal cameraPitch = 0.0;
                    TInt interactionPulse = 0;
                    TReal animationPosition = 0.0;

                    // The goblin is placed inside a procedural stone room. The room is rendered into the same framebuffer first.
                    CFbsBitmap frame;
                    error = frame.Create(size, EColor64K);
                    TProjectedPoint* projected = NULL;
                    TUint16* depth = NULL;
                    TInt stride = CFbsBitmap::ScanLineLength(size.iWidth,EColor64K)/2;
                    if (error == KErrNone)
                        {
                        projected = static_cast<TProjectedPoint*>(
                            User::Alloc(sizeof(TProjectedPoint)*KModels[0].vertexCount));
                        depth = static_cast<TUint16*>(
                            User::Alloc(sizeof(TUint16)*stride*size.iHeight));
                        if (!projected || !depth)
                            error = KErrNoMemory;
                        }
                    if (error == KErrNone)
                        {
                        DrawTexturedModel(frame, KModels[0],
                                          size.iWidth, size.iHeight,
                                          sinYaw, cosYaw, animationPosition, 0, 0, 0,
                                          cameraX,cameraY,cameraZ,cameraPitch,
                                          projected, depth);
                        window.Invalidate(full);
                        session.Flush();
                        }

                    // Keep servicing Window Server events while the diagnostic timer
                    // refreshes the textured framebuffer.
                    RTimer timer;
                    error = timer.CreateLocal();
                    if (error == KErrNone)
                        {
                        TRequestStatus eventStatus;
                        TRequestStatus redrawStatus;
                        TRequestStatus timerStatus;
                        TTime fpsWindowStart;
                        fpsWindowStart.UniversalTime();
                        TInt fpsFrames = 0;
                        TInt displayedFps = 0;
                        TInt displayedCpu = 0;
                        TInt displayedMemoryKb = 0;
                        session.EventReady(&eventStatus);
                        session.RedrawReady(&redrawStatus);
                        timer.After(timerStatus, 50000);

                        while (running)
                            {
                            User::WaitForAnyRequest();

                            if (redrawStatus != KRequestPending)
                                {
                                TWsRedrawEvent redrawEvent;
                                session.GetRedraw(redrawEvent);
                                TRect redraw = redrawEvent.Rect();
                                TTime fpsNow;
                                fpsNow.UniversalTime();
                                ++fpsFrames;
                                TInt64 fpsElapsed = fpsNow.Int64() - fpsWindowStart.Int64();
                                if (fpsElapsed >= 1000000)
                                    {
                                    displayedFps = (TInt)(((TInt64)fpsFrames * 1000000) / fpsElapsed);
                                    fpsFrames = 0;
                                    fpsWindowStart = fpsNow;
                                    }
                                DrawCurrentFrame(window, gc, redraw, frame);
                                session.Flush();
                                session.RedrawReady(&redrawStatus);
                                }

                            if (eventStatus != KRequestPending)
                                {
                                TWsEvent event;
                                session.GetEvent(event);
                                if (event.Type() == EEventKey)
                                    {
                                    const TKeyEvent* key = event.Key();
                                    if (key)
                                        {
                                        switch (key->iCode)
                                            {
                                            case EKeyUpArrow:
                                                cameraX += sinYaw * 0.22;
                                                cameraZ += cosYaw * 0.22;
                                                break;
                                            case EKeyDownArrow:
                                                cameraX -= sinYaw * 0.22;
                                                cameraZ -= cosYaw * 0.22;
                                                break;
                                            case EKeyLeftArrow:
                                                cameraYaw -= 0.12;
                                                break;
                                            case EKeyRightArrow:
                                                cameraYaw += 0.12;
                                                break;
                                            case EKeyEnter:
                                            case EKeyDevice3:
                                                interactionPulse = 20;
                                                break;
                                            case EKeyEscape:
                                            case EKeyBackspace:
                                                running = EFalse;
                                                break;
                                            default:
                                                break;
                                            }
                                        }
                                    }
                                session.EventReady(&eventStatus);
                                }

                            if (timerStatus != KRequestPending)
                                {
                                // Update camera direction only when the player turns.
                                Math::Sin(sinYaw,cameraYaw);
                                Math::Cos(cosYaw,cameraYaw);
                                // Half a source frame per rendered update gives
                                // one interpolated midpoint between each original pose.
                                animationPosition += 0.9; // restore Step195 playback rate while isolating the FPS HUD
                                if (animationPosition >= Max(1, KModels[0].animationFrameCount))
                                    animationPosition -= Max(1, KModels[0].animationFrameCount);
                                TTime renderStart;
                                TTime renderEnd;
                                renderStart.UniversalTime();
                                DrawTexturedModel(frame, KModels[0],
                                                  size.iWidth, size.iHeight,
                                                  sinYaw, cosYaw, animationPosition,
                                                  displayedFps, displayedCpu, displayedMemoryKb,
                                                  cameraX,cameraY,cameraZ,cameraPitch,
                                                  projected, depth);
                                renderEnd.UniversalTime();
                                TInt64 renderUs=renderEnd.Int64()-renderStart.Int64();
                                // CPU is the viewer's render-thread busy share of
                                // the 25 ms update budget, not whole-device CPU load.
                                displayedCpu=(TInt)Min((TInt64)99,(renderUs*100)/25000);
                                TInt totalAlloc=0;
                                User::AllocSize(totalAlloc);
                                displayedMemoryKb=totalAlloc/1024;
                                window.Invalidate(full);
                                session.Flush();
                                timer.After(timerStatus, 25000);
                                }
                            }
                        timer.Cancel();
                        timer.Close();
                        }
                    if (depth) User::Free(depth);
                    if (projected) User::Free(projected);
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

int main()
    {
    return RunViewer();
    }
