#include <e32base.h>
#include <e32math.h>
#include <gdi.h>
#include <fbs.h>
#include <w32std.h>
#include "model_data.h"

// Single-model wolf viewer with continuous software-rendered rotation.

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

static void ProjectModel(const TModelData& aModel, TProjectedPoint* aOut,
                         TReal aCX, TReal aCY, TReal aCZ, TReal aScale,
                         TInt aWidth, TInt aHeight, TReal aSinYaw, TReal aCosYaw)
    {
    const TReal focal = (aWidth < aHeight ? aWidth : aHeight) * 1.05;
    for (TInt i = 0; i < aModel.vertexCount; ++i)
        {
        TReal x = (aModel.vertices[i].x / 256.0 - aCX) * aScale;
        TReal y = (aModel.vertices[i].y / 256.0 - aCY) * aScale;
        TReal z = (aModel.vertices[i].z / 256.0 - aCZ) * aScale;
        // Rotate the wolf around its vertical axis before applying the camera angle.
        TReal modelX = x * aCosYaw + z * aSinYaw;
        TReal modelZ = -x * aSinYaw + z * aCosYaw;
        TReal rx = modelX * 0.8660254 + modelZ * 0.5;
        TReal rz = -modelX * 0.5 + modelZ * 0.8660254;
        TReal ry = y * 0.9063078 - rz * 0.4226183;
        TReal rz2 = y * 0.4226183 + rz * 0.9063078;
        TReal depth = rz2 + 3.6;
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

static void RasterTriangle(TUint16* aPixels, TInt aStridePixels,
                           TInt aWidth, TInt aHeight,
                           const TProjectedPoint& p0,
                           const TProjectedPoint& p1,
                           const TProjectedPoint& p2,
                           TReal u0, TReal v0, TReal u1, TReal v1,
                           TReal u2, TReal v2, TReal* aDepthBuffer,
                           const TModelData& aModel)
    {
    TInt minX = ClampInt(Min(Min(p0.iPoint.iX, p1.iPoint.iX), p2.iPoint.iX), 0, aWidth - 1);
    TInt maxX = ClampInt(Max(Max(p0.iPoint.iX, p1.iPoint.iX), p2.iPoint.iX), 0, aWidth - 1);
    TInt minY = ClampInt(Min(Min(p0.iPoint.iY, p1.iPoint.iY), p2.iPoint.iY), 0, aHeight - 1);
    TInt maxY = ClampInt(Max(Max(p0.iPoint.iY, p1.iPoint.iY), p2.iPoint.iY), 0, aHeight - 1);
    TReal x0 = p0.iPoint.iX, y0 = p0.iPoint.iY;
    TReal x1 = p1.iPoint.iX, y1 = p1.iPoint.iY;
    TReal x2 = p2.iPoint.iX, y2 = p2.iPoint.iY;
    TReal denom = (y1-y2)*(x0-x2) + (x2-x1)*(y0-y2);
    if (denom > -0.0001 && denom < 0.0001) return;
    TReal inv = 1.0 / denom;
    for (TInt y = minY; y <= maxY; ++y)
        {
        for (TInt x = minX; x <= maxX; ++x)
            {
            TReal px = x + 0.5, py = y + 0.5;
            TReal w0 = ((y1-y2)*(px-x2) + (x2-x1)*(py-y2)) * inv;
            TReal w1 = ((y2-y0)*(px-x2) + (x0-x2)*(py-y2)) * inv;
            TReal w2 = 1.0 - w0 - w1;
            if (w0 < 0.0 || w1 < 0.0 || w2 < 0.0) continue;
            // Perspective-correct interpolation is required because the wolf
            // mesh has substantial depth variation.
            TReal invDepth = w0*p0.iInvDepth + w1*p1.iInvDepth + w2*p2.iInvDepth;
            TInt depthIndex = y * aWidth + x;
            if (invDepth <= aDepthBuffer[depthIndex]) continue;

            // UV components are unsigned 8.8 fixed-point texel coordinates.
            // Divide the interpolated (UV / Z) values by interpolated (1 / Z).
            TReal u = (w0*u0*p0.iInvDepth + w1*u1*p1.iInvDepth +
                       w2*u2*p2.iInvDepth) / invDepth;
            TReal v = (w0*v0*p0.iInvDepth + w1*v1*p1.iInvDepth +
                       w2*v2*p2.iInvDepth) / invDepth;
            // Match the successful bottle/barrel/tree viewer: UV component
            // values are normalized by their model-specific maxima.
            TReal maxU = (aModel.uvMaxU > 0 ? aModel.uvMaxU : 1);
            TReal maxV = (aModel.uvMaxV > 0 ? aModel.uvMaxV : 1);
            TInt tx = ClampInt((TInt)(u / maxU * (aModel.textureWidth - 1)),
                               0, aModel.textureWidth - 1);
            TInt ty = ClampInt((TInt)(v / maxV * (aModel.textureHeight - 1)),
                               0, aModel.textureHeight - 1);
            TUint16 source = aModel.texture[ty * aModel.textureWidth + tx];
            // Transparent texels must not write depth: the surface behind them
            // remains visible, matching the original texture-key behavior.
            if (source == 0x0F0F) continue;
            aDepthBuffer[depthIndex] = invDepth;
            // Embedded texels are packed RGB444; expand to the EColor64K framebuffer.
            aPixels[y * aStridePixels + x] = Convert444To565(source);
            }
        }
    }

static void DrawWireLine(TUint16* aPixels, TInt aStride, TInt aWidth, TInt aHeight,
                           TInt x0, TInt y0, TInt x1, TInt y1)
    {
    TInt dx = Abs(x1 - x0), sx = (x0 < x1 ? 1 : -1);
    TInt dy = -Abs(y1 - y0), sy = (y0 < y1 ? 1 : -1);
    TInt err = dx + dy;
    for (;;)
        {
        if (x0 >= 0 && x0 < aWidth && y0 >= 0 && y0 < aHeight)
            aPixels[y0 * aStride + x0] = 0xFFFF;
        if (x0 == x1 && y0 == y1) break;
        TInt e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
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

static void DrawWireframeModel(CFbsBitmap& aBitmap, const TModelData& aModel,
                               TInt aWidth, TInt aHeight, TReal aSinYaw, TReal aCosYaw)
    {
    if (aModel.vertexCount <= 0 || aModel.vertexCount > 2048 ||
        aModel.faceCount <= 0 || aModel.faceCount > 8192 ||
        aWidth <= 0 || aHeight <= 0) return;
    TReal cx=0.0, cy=0.0, cz=0.0, scale=1.0;
    CalculateModelBounds(aModel, cx, cy, cz, scale);
    TProjectedPoint* projected = static_cast<TProjectedPoint*>(
        User::Alloc(sizeof(TProjectedPoint) * aModel.vertexCount));
    if (!projected) return;
    ProjectModel(aModel, projected, cx, cy, cz, scale, aWidth, aHeight, aSinYaw, aCosYaw);

    TInt positive=0, negative=0;
    for (TInt i=0; i<aModel.faceCount; ++i)
        {
        TInt facing = ProjectedFaceFacing(aModel.faces[i], projected, aModel.vertexCount);
        if (facing > 0) ++positive;
        else if (facing < 0) ++negative;
        }
    TInt frontSign = (positive >= negative) ? 1 : -1;

    aBitmap.LockHeap(ETrue);
    TUint16* pixels = reinterpret_cast<TUint16*>(aBitmap.DataAddress());
    if (!pixels)
        {
        aBitmap.UnlockHeap(ETrue);
        User::Free(projected);
        return;
        }
    TInt stride = CFbsBitmap::ScanLineLength(aWidth, EColor64K) / 2;
    for (TInt y=0; y<aHeight; ++y)
        for (TInt x=0; x<aWidth; ++x)
            pixels[y*stride+x] = 0x0000;

    // Silhouette diagnostic: keep the original first-wolf vertices and
    // triangles, cull the back-facing half, and draw only edges separating
    // a front-facing triangle from a back-facing triangle or mesh boundary.
    // This removes internal triangulation lines without changing topology.
    for (TInt i=0; i<aModel.faceCount; ++i)
        {
        const TModelFace& f = aModel.faces[i];
        if (ProjectedFaceFacing(f, projected, aModel.vertexCount) != frontSign) continue;
        TInt ev0[3] = {f.a, f.b, f.c};
        TInt ev1[3] = {f.b, f.c, f.a};
        for (TInt e=0; e<3; ++e)
            {
            TInt neighborFront = 0;
            for (TInt j=0; j<aModel.faceCount; ++j)
                {
                if (j == i) continue;
                const TModelFace& other = aModel.faces[j];
                if (!FacesShareEdge(f, other, ev0[e], ev1[e])) continue;
                if (ProjectedFaceFacing(other, projected, aModel.vertexCount) == frontSign)
                    ++neighborFront;
                }
            if (neighborFront == 0)
                DrawWireLine(pixels, stride, aWidth, aHeight,
                    projected[ev0[e]].iPoint.iX, projected[ev0[e]].iPoint.iY,
                    projected[ev1[e]].iPoint.iX, projected[ev1[e]].iPoint.iY);
            }
        }
    aBitmap.UnlockHeap(ETrue);
    User::Free(projected);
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
                    // Begin at a useful three-quarter angle; advance smoothly
                    // around the vertical axis at roughly one full turn per 20 s.
                    TReal sinYaw = 0.3428978;
                    TReal cosYaw = 0.9393727;
                    const TReal stepSin = 0.05233596;
                    const TReal stepCos = 0.9986295;
                    TInt rotationFrames = 0;

                    // This build contains only the wolf mesh.
                    CFbsBitmap frame;
                    error = frame.Create(size, EColor64K);
                    if (error == KErrNone)
                        {
                        DrawWireframeModel(frame, KModels[0],
                                          size.iWidth, size.iHeight,
                                          sinYaw, cosYaw);
                        window.Invalidate(full);
                        session.Flush();
                        }

                    // Keep servicing Window Server events while the timer
                    // advances the wolf's rotation and rebuilds its framebuffer.
                    RTimer timer;
                    error = timer.CreateLocal();
                    if (error == KErrNone)
                        {
                        TRequestStatus eventStatus;
                        TRequestStatus redrawStatus;
                        TRequestStatus timerStatus;
                        session.EventReady(&eventStatus);
                        session.RedrawReady(&redrawStatus);
                        timer.After(timerStatus, 150000);

                        while (running)
                            {
                            User::WaitForAnyRequest();

                            if (redrawStatus != KRequestPending)
                                {
                                TWsRedrawEvent redrawEvent;
                                session.GetRedraw(redrawEvent);
                                TRect redraw = redrawEvent.Rect();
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
                                    // Any key closes the diagnostic viewer.
                                    running = EFalse;
                                    }
                                session.EventReady(&eventStatus);
                                }

                            if (timerStatus != KRequestPending)
                                {
                                // Incremental rotation avoids expensive trig calls
                                // on the N95; renormalize periodically to limit drift.
                                TReal nextSin = sinYaw * stepCos + cosYaw * stepSin;
                                TReal nextCos = cosYaw * stepCos - sinYaw * stepSin;
                                sinYaw = nextSin;
                                cosYaw = nextCos;
                                if ((++rotationFrames & 63) == 0)
                                    {
                                    TReal norm = sinYaw * sinYaw + cosYaw * cosYaw;
                                    TReal correction = 0.5 * (3.0 - norm);
                                    sinYaw *= correction;
                                    cosYaw *= correction;
                                    }
                                DrawWireframeModel(frame, KModels[0],
                                                  size.iWidth, size.iHeight,
                                                  sinYaw, cosYaw);
                                window.Invalidate(full);
                                session.Flush();
                                timer.After(timerStatus, 150000);
                                }
                            }
                        timer.Cancel();
                        timer.Close();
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

int main()
    {
    return RunViewer();
    }
