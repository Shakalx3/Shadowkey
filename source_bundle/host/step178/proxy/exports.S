.syntax unified
.arm
.section ER_RO,"ax",%progbits
.balign 4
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
.global eglChooseConfig
.type eglChooseConfig, %function
eglChooseConfig:
.word 1
.size eglChooseConfig, 4
