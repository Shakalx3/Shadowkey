.syntax unified
.arm
.section ER_RO,"ax",%progbits
.balign 4
.global eglChooseConfig
.type eglChooseConfig, %function
eglChooseConfig:
.word 1
.size eglChooseConfig, 4
.global eglCreateContext
.type eglCreateContext, %function
eglCreateContext:
.word 3
.size eglCreateContext, 4
.global eglCreateWindowSurface
.type eglCreateWindowSurface, %function
eglCreateWindowSurface:
.word 6
.size eglCreateWindowSurface, 4
.global eglGetDisplay
.type eglGetDisplay, %function
eglGetDisplay:
.word 14
.size eglGetDisplay, 4
.global eglInitialize
.type eglInitialize, %function
eglInitialize:
.word 17
.size eglInitialize, 4
.global eglMakeCurrent
.type eglMakeCurrent, %function
eglMakeCurrent:
.word 18
.size eglMakeCurrent, 4
