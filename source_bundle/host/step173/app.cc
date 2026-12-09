#include "window_server.h"
#include <EGL/egl.h>

// Keep a real relocation against eglGetDisplay in the executable, but never call it.
// Reading the volatile pointer ensures the linker cannot discard the import.
EGLDisplay (* volatile gStep173EglGetDisplayImport)(EGLNativeDisplayType) = &eglGetDisplay;

int main() {
  if (gStep173EglGetDisplayImport == nullptr) return KErrNotFound;
  return GuiWindowServerMain();
}
