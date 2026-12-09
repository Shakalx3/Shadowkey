#include "window_server.h"
#include <EGL/egl.h>

// Import-only test: the real Symbian OpenGL ES 1.1 library is libgles_cm.dll.
// Keep eglGetDisplay's ordinal relocation, but never execute the call.
static volatile int gStep174NeverCallEgl = 0;

int main() {
  if (gStep174NeverCallEgl) {
    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    (void)display;
  }
  return GuiWindowServerMain();
}
