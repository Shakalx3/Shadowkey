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
    TInt r = ((aPixel >> 11) & 31) * aNumerator / aDenominator;
    TInt g = ((aPixel >> 5) & 63) * aNumerator / aDenominator;
    TInt b = (aPixel & 31) * aNumerator / aDenominator;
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
    for (TInt y = 0; y < height; ++y)
        {
        TInt shade = (y < horizon) ? 9 + (horizon - y) * 7 / Max(1, horizon) :
                                     3 + (y - horizon) * 5 / Max(1, height - horizon);
        TUint16 color = (y < horizon) ?
            (TUint16)((shade << 11) | ((shade + 1) << 5) | (shade + 3)) :
            (TUint16)((shade << 11) | ((shade + 1) << 5) | (shade + 1));
        TUint16* row = pixels + y * stride;
        for (TInt x = 0; x < width; ++x) row[x] = color;
        }
    const TReal planeScale = 0.6370702608;
    TReal planeX = -aDirY * planeScale;
    TReal planeY = aDirX * planeScale;
    for (TInt x = 0; x < width; ++x)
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
            pixels[y * stride + x] = Shade565(KWallTexture[texY * KWallTextureWidth + texX], shadeNum, 4);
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
                    const TInt keyTimeoutUs = 700000;
                    TTimeIntervalMicroSeconds32 leftAge(keyTimeoutUs), rightAge(keyTimeoutUs),
                        forwardAge(keyTimeoutUs), backwardAge(keyTimeoutUs);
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
                                        TTime now;
                                        now.UniversalTime();
                                        if (key == EKeyEscape || key == EKeyBackspace) { if (pressed) running = EFalse; }
                                        else if (key == EKeyLeftArrow) { keyLeft = pressed; leftAge = TTimeIntervalMicroSeconds32(0); }
                                        else if (key == EKeyRightArrow) { keyRight = pressed; rightAge = TTimeIntervalMicroSeconds32(0); }
                                        else if (key == EKeyUpArrow) { keyForward = pressed; forwardAge = TTimeIntervalMicroSeconds32(0); }
                                        else if (key == EKeyDownArrow) { keyBackward = pressed; backwardAge = TTimeIntervalMicroSeconds32(0); }
                                        }
                                    session.EventReady(&eventStatus);
                                    }
                                if (timerStatus != KRequestPending)
                                    {
                                    // Ages are measured in frame ticks; key events/repeats refresh them.
                                    if (keyLeft) { leftAge = TTimeIntervalMicroSeconds32(leftAge.Int64() + 33333); if (leftAge.Int64() > keyTimeoutUs) keyLeft = EFalse; }
                                    if (keyRight) { rightAge = TTimeIntervalMicroSeconds32(rightAge.Int64() + 33333); if (rightAge.Int64() > keyTimeoutUs) keyRight = EFalse; }
                                    if (keyForward) { forwardAge = TTimeIntervalMicroSeconds32(forwardAge.Int64() + 33333); if (forwardAge.Int64() > keyTimeoutUs) keyForward = EFalse; }
                                    if (keyBackward) { backwardAge = TTimeIntervalMicroSeconds32(backwardAge.Int64() + 33333); if (backwardAge.Int64() > keyTimeoutUs) keyBackward = EFalse; }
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
