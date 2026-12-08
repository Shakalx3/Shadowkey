#include <e32base.h>
#include <gdi.h>
#include <fbs.h>
#include <w32std.h>
#include "level_data.h"

static TBool IsWalkable(TReal aX, TReal aY)
    {
    TInt x = (TInt)aX;
    TInt y = (TInt)aY;
    if (x < 0 || y < 0 || x >= KLevelWidth || y >= KLevelHeight)
        return EFalse;
    return KLevelWalkable[y * KLevelWidth + x] != 0;
    }

static TUint16 Shade565(TUint16 aPixel, TInt aNumerator, TInt aDenominator)
    {
    // All current shade factors are 2/4, 3/4 or 4/4. Avoid integer
    // division in the inner pixel loop on the ARMv5 soft-float target.
    TInt r = ((aPixel >> 11) & 31);
    TInt g = ((aPixel >> 5) & 63);
    TInt b = (aPixel & 31);
    if (aNumerator == 2) { r >>= 1; g >>= 1; b >>= 1; }
    else if (aNumerator == 3)
        {
        r = (r * 3) >> 2; g = (g * 3) >> 2; b = (b * 3) >> 2;
        }
    return (TUint16)((r << 11) | (g << 5) | b);
    }

static void RenderLevel(CFbsBitmap& aBitmap, TReal aPosX, TReal aPosY,
                        TReal aDirX, TReal aDirY)
    {
    TSize size = aBitmap.SizeInPixels();
    TInt width = size.iWidth;
    TInt height = size.iHeight;
    if (width <= 0 || height <= 0) return;
    TInt stride = CFbsBitmap::ScanLineLength(width, EColor64K) / 2;
    aBitmap.LockHeap(ETrue);
    TUint16* pixels = reinterpret_cast<TUint16*>(aBitmap.DataAddress());
    if (!pixels) { aBitmap.UnlockHeap(ETrue); return; }
    TInt horizon = height / 2;
    // Keep a dark neutral background above/below the horizon until the
    // original ceiling/floor material assignments are decoded.
    for (TInt y = 0; y < height; ++y)
        {
        TUint16 color = (y < horizon) ? (TUint16)0x18C3 : (TUint16)0x2945;
        TUint16* row = pixels + y * stride;
        for (TInt x = 0; x < width; ++x) row[x] = color;
        }
    const TReal planeScale = 0.6370702608;
    TReal planeX = -aDirY * planeScale;
    TReal planeY = aDirX * planeScale;
    // Perspective-correct floor/ceiling casting. The Crypt3 atlas crop is
    // still provisional, but using it here removes the flat purple planes
    // and gives the room continuous stone-like surfaces while material IDs
    // and UVs are being reconstructed from ZCP.
    TReal ray0X = aDirX - planeX, ray0Y = aDirY - planeY;
    TReal ray1X = aDirX + planeX, ray1Y = aDirY + planeY;
    // Half-resolution plane casting: one texture sample fills a 2x2 block.
    // The original N95 CPU has no hardware floating-point unit; per-pixel
    // floating-point floor/UV work at full screen resolution was too costly.
    for (TInt y = 0; y < height; y += 2)
        {
        TInt rowOffset = y - horizon;
        if (rowOffset == 0) continue;
        TInt absRow = (rowOffset < 0 ? -rowOffset : rowOffset);
        TReal rowDistance = (0.5 * height) / absRow;
        TReal stepX = rowDistance * (ray1X - ray0X) * 2.0 / width;
        TReal stepY = rowDistance * (ray1Y - ray0Y) * 2.0 / width;
        TReal floorX = aPosX + rowDistance * ray0X;
        TReal floorY = aPosY + rowDistance * ray0Y;
        TInt shadeNum = (rowOffset < 0 ? 2 : 3);
        TUint16* row0 = pixels + y * stride;
        TUint16* row1 = (y + 1 < height) ? row0 + stride : row0;
        for (TInt x = 0; x < width; x += 2)
            {
            TInt cellX = (TInt)floorX;
            TInt cellY = (TInt)floorY;
            TInt texX = ((TInt)(KWallTextureWidth * (floorX - cellX))) & (KWallTextureWidth - 1);
            TInt texY = ((TInt)(KWallTextureHeight * (floorY - cellY))) & (KWallTextureHeight - 1);
            TUint16 color = Shade565(KWallTexture[texY * KWallTextureWidth + texX], shadeNum, 4);
            row0[x] = color;
            if (x + 1 < width) row0[x + 1] = color;
            row1[x] = color;
            if (x + 1 < width) row1[x + 1] = color;
            floorX += stepX;
            floorY += stepY;
            }
        }
    // Cast one wall ray per two screen columns and duplicate its column.
    for (TInt x = 0; x < width; x += 2)
        {
        TReal cameraX = 2.0 * x / width - 1.0;
        TReal rayDirX = aDirX + planeX * cameraX;
        TReal rayDirY = aDirY + planeY * cameraX;
        TInt mapX = (TInt)aPosX, mapY = (TInt)aPosY;
        TReal deltaDistX = (rayDirX == 0.0 ? 1.0e20 : (rayDirX < 0 ? -1.0 / rayDirX : 1.0 / rayDirX));
        TReal deltaDistY = (rayDirY == 0.0 ? 1.0e20 : (rayDirY < 0 ? -1.0 / rayDirY : 1.0 / rayDirY));
        TInt stepX = (rayDirX < 0.0 ? -1 : 1), stepY = (rayDirY < 0.0 ? -1 : 1);
        TReal sideDistX = (rayDirX < 0.0 ? (aPosX - mapX) : (mapX + 1.0 - aPosX)) * deltaDistX;
        TReal sideDistY = (rayDirY < 0.0 ? (aPosY - mapY) : (mapY + 1.0 - aPosY)) * deltaDistY;
        TInt side = 0;
        TBool hit = EFalse;
        for (TInt step = 0; step < 128; ++step)
            {
            if (sideDistX < sideDistY) { sideDistX += deltaDistX; mapX += stepX; side = 0; }
            else { sideDistY += deltaDistY; mapY += stepY; side = 1; }
            if (mapX < 0 || mapY < 0 || mapX >= KLevelWidth || mapY >= KLevelHeight) { hit = ETrue; break; }
            if (!KLevelWalkable[mapY * KLevelWidth + mapX]) { hit = ETrue; break; }
            }
        if (!hit) continue;
        TReal perpWallDist = (side == 0) ?
            (mapX - aPosX + (1 - stepX) * 0.5) / rayDirX :
            (mapY - aPosY + (1 - stepY) * 0.5) / rayDirY;
        if (perpWallDist < 0.05) perpWallDist = 0.05;
        TReal wallX = (side == 0 ? aPosY + perpWallDist * rayDirY : aPosX + perpWallDist * rayDirX);
        TInt texX = ((TInt)(wallX * KWallTextureWidth)) & (KWallTextureWidth - 1);
        if ((side == 0 && rayDirX > 0.0) || (side == 1 && rayDirY < 0.0)) texX = KWallTextureWidth - texX - 1;
        TInt lineHeight = (TInt)(height * 2.4 / perpWallDist);
        if (lineHeight < 1) lineHeight = 1;
        TInt drawStart = Max(0, horizon - lineHeight / 2);
        TInt drawEnd = Min(height - 1, horizon + lineHeight / 2);
        TInt shadeNum = (side == 1 ? 3 : 4);
        for (TInt y = drawStart; y <= drawEnd; ++y)
            {
            TInt texY = ((y - (horizon - lineHeight / 2)) * KWallTextureHeight) / lineHeight;
            texY = Max(0, Min(KWallTextureHeight - 1, texY));
            TUint16 color = Shade565(KWallTexture[texY * KWallTextureWidth + texX], shadeNum, 4);
            pixels[y * stride + x] = color;
            if (x + 1 < width) pixels[y * stride + x + 1] = color;
            }
        }
    aBitmap.UnlockHeap(ETrue);
    }

static void DrawCurrentFrame(RWindow& aWindow, CWindowGc& aGc, const TRect& aRect, CFbsBitmap& aBitmap)
    {
    aWindow.BeginRedraw(aRect);
    aGc.Activate(aWindow);
    aGc.BitBlt(TPoint(0, 0), &aBitmap);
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
                    window.SetExtent(TPoint(0, 0), size);
                    window.SetBackgroundColor(TRgb(5, 9, 17));
                    window.SetVisible(ETrue);
                    window.Activate();
                    TReal posX = 112.5, posY = 69.5, dirX = -1.0, dirY = 0.0;
                    const TReal turnSin = 0.0599640065, turnCos = 0.9982005399;
                    const TReal moveStep = 0.18;
                    TBool keyLeft = EFalse, keyRight = EFalse, keyForward = EFalse, keyBackward = EFalse;
                    // Some S60 key paths omit EEventKeyUp. Expire a held key if
                    // its repeat stream also stops, preventing runaway movement.
                    const TInt keyTimeoutTicks = 3; // 3 x 33.3 ms ~= 100 ms
                    TInt leftAge = keyTimeoutTicks, rightAge = keyTimeoutTicks;
                    TInt forwardAge = keyTimeoutTicks, backwardAge = keyTimeoutTicks;
                    TBool running = ETrue;
                    const TRect full(0, 0, size.iWidth, size.iHeight);
                    CFbsBitmap frame;
                    error = frame.Create(size, EColor64K);
                    if (error == KErrNone)
                        {
                        RenderLevel(frame, posX, posY, dirX, dirY);
                        window.Invalidate(full);
                        session.Flush();
                        RTimer timer;
                        error = timer.CreateLocal();
                        if (error == KErrNone)
                            {
                            TRequestStatus eventStatus, redrawStatus, timerStatus;
                            session.EventReady(&eventStatus);
                            session.RedrawReady(&redrawStatus);
                            timer.After(timerStatus, 33333);
                            while (running)
                                {
                                User::WaitForAnyRequest();
                                if (redrawStatus != KRequestPending)
                                    {
                                    TWsRedrawEvent redrawEvent;
                                    session.GetRedraw(redrawEvent);
                                    DrawCurrentFrame(window, gc, redrawEvent.Rect(), frame);
                                    session.Flush();
                                    session.RedrawReady(&redrawStatus);
                                    }
                                if (eventStatus != KRequestPending)
                                    {
                                    TWsEvent event;
                                    session.GetEvent(event);
                                    TInt eventType = event.Type();
                                    if (eventType == EEventKeyDown || eventType == EEventKeyUp || eventType == EEventKey)
                                        {
                                        TInt key = event.Key()->iCode;
                                        TBool pressed = (eventType != EEventKeyUp);
                                        if (key == EKeyEscape || key == EKeyBackspace) { if (pressed) running = EFalse; }
                                        else if (key == EKeyLeftArrow) { keyLeft = pressed; leftAge = 0; }
                                        else if (key == EKeyRightArrow) { keyRight = pressed; rightAge = 0; }
                                        else if (key == EKeyUpArrow) { keyForward = pressed; forwardAge = 0; }
                                        else if (key == EKeyDownArrow) { keyBackward = pressed; backwardAge = 0; }
                                        }
                                    session.EventReady(&eventStatus);
                                    }
                                if (timerStatus != KRequestPending)
                                    {
                                    // Ages are measured in frame ticks; key events/repeats refresh them.
                                    if (keyLeft) { leftAge += 1; if (leftAge > keyTimeoutTicks) keyLeft = EFalse; }
                                    if (keyRight) { rightAge += 1; if (rightAge > keyTimeoutTicks) keyRight = EFalse; }
                                    if (keyForward) { forwardAge += 1; if (forwardAge > keyTimeoutTicks) keyForward = EFalse; }
                                    if (keyBackward) { backwardAge += 1; if (backwardAge > keyTimeoutTicks) keyBackward = EFalse; }
                                    if (keyLeft || keyRight)
                                        {
                                        TReal s = keyLeft ? turnSin : -turnSin;
                                        TReal nx = dirX * turnCos + dirY * s;
                                        TReal ny = -dirX * s + dirY * turnCos;
                                        dirX = nx; dirY = ny;
                                        }
                                    TReal forward = (keyForward ? moveStep : 0.0) - (keyBackward ? moveStep : 0.0);
                                    if (forward != 0.0)
                                        {
                                        TReal nextX = posX + dirX * forward, nextY = posY + dirY * forward;
                                        if (IsWalkable(nextX, posY)) posX = nextX;
                                        if (IsWalkable(posX, nextY)) posY = nextY;
                                        }
                                    RenderLevel(frame, posX, posY, dirX, dirY);
                                    window.Invalidate(full);
                                    session.Flush();
                                    timer.After(timerStatus, 33333);
                                    }
                                }
                            timer.Cancel();
                            timer.Close();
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

int main() { return RunViewer(); }
