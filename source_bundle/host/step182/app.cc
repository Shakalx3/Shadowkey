#include <e32base.h>
#include <e32std.h>
#include <apparc.h>
#include <gdi.h>
#include <eikapp.h>
#include <eikdoc.h>
#include <eikappui.h>
#include <eikstart.h>
#include "window_server.h"

// Symbian EUSER owns allocations made by new(ELeave); provide the matching
// global deallocator for deleting destructors emitted by this old GCCE ABI.
void operator delete(void* aPtr) throw() { if (aPtr) User::Free(aPtr); }
void operator delete[](void* aPtr) throw() { if (aPtr) User::Free(aPtr); }

namespace {
const TUid KShadowkeyStep182Uid = {static_cast<TInt32>(0xE000BF01u)};

class CShadowkeyStep182AppUi : public CEikAppUi {
public:
    void ConstructL() {
        BaseConstructL();
        // EGL's Symbian implementation obtains its Window Server and screen
        // context from the active CONE/Eikon environment. Run the existing
        // diagnostic UI only after EikStart has created that environment.
        (void)GuiWindowServerMain();
        Exit();
    }
};

class CShadowkeyStep182Document : public CEikDocument {
public:
    explicit CShadowkeyStep182Document(CEikApplication& aApplication)
        : CEikDocument(aApplication) {}
private:
    CEikAppUi* CreateAppUiL() {
        return new (ELeave) CShadowkeyStep182AppUi;
    }
};

class CShadowkeyStep182Application : public CEikApplication {
private:
    CApaDocument* CreateDocumentL() {
        return new (ELeave) CShadowkeyStep182Document(*this);
    }
    TUid AppDllUid() const {
        return KShadowkeyStep182Uid;
    }
};

CApaApplication* NewShadowkeyStep182Application() {
    return new CShadowkeyStep182Application;
}
}

GLDEF_C TInt E32Main() {
    CTrapCleanup* cleanup = CTrapCleanup::New();
    if (!cleanup) return KErrNoMemory;
    TApaApplicationFactory factory(&NewShadowkeyStep182Application);
    const TInt result = EikStart::RunApplication(factory);
    delete cleanup;
    return result;
}
