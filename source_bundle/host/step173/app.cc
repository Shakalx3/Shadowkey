#include "window_server.h"
#include <EGL/egl.h>

// This volatile gate keeps a genuine eglGetDisplay import relocation in the E32 image.
// It is initialized false and never changed, so the EGL function is never called.
static volatile int gStep173NeverCallEgl = 0;

int main() {
  if (gStep173NeverCallEgl) {
    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    (void)display;
  }
  return GuiWindowServerMain();
}
