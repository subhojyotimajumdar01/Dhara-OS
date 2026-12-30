bits 32
section .multiboot
align 4
dd 0x1BADB002
dd 0x00000007
dd -(0x1BADB002 + 0x00000007)
dd 0
dd 0
dd 0
dd 0
dd 0
dd 0
dd 1920
dd 1080
dd 32
section .text
global _start
extern kmain
_start:
  cli
  mov esp, stack_top
  push ebx
  call kmain
.hang:
  hlt
  jmp .hang
section .bss
align 16
resb 16384
stack_top:
