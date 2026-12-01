bits 32
section .multiboot
    dd 0x1BADB002
    dd 0x00
    dd - (0x1BADB002 + 0x00)

section .text
global start
extern kmain

start:
    cli
    call kmain
    hlt
