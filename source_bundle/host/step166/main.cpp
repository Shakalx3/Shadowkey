#include <e32base.h>
#include <fbs.h>
#include <w32std.h>

static TInt RunWindowTest()
    {
    RWsSession session;
    TInt error = session.Connect();
    if (error != KErrNone) return error;

    error = RFbsSession::Connect();
    if (error != KErrNone)
        {
        session.Close();
        return error;
        }

    CWsScreenDevice screen(session);
    error = screen.Construct();
    if (error != KErrNone)
        {
        RFbsSession::Disconnect();
        session.Close();
        return error;
        }

    const TSize size = screen.SizeInPixels();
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
            window.SetBackgroundColor(TRgb(0, 180, 40));
            window.SetVisible(ETrue);
            window.Activate();
            session.Flush();
            // Keep the plain Window Server test visible for 30 seconds.
            User::After(30000000);
            window.Close();
            }
        group.Close();
        }

    RFbsSession::Disconnect();
    session.Close();
    return error;
    }

int main()
    {
    return RunWindowTest();
    }
