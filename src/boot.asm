; DottiOS boot loader. The BIOS loads the first 512 bytes; those load the rest.
; Layout on disk: sector 0 = stage 1, sectors 1-7 = stage 2, sector 8.. = kernel, SAVE_LBA.. = saved data
%define KSEG 0x1000            ; kernel goes to 0x10000
%ifndef KSECT
%define KSECT 600
%endif
bits 16
org 0x7c00
start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7c00
    sti
    cld
    mov [drive], dl
    mov si, dap
    mov ah, 0x42
    int 0x13
    jc fail
    jmp 0:stage2
fail:
    mov si, msg
.next:
    lodsb
    test al, al
    jz .hang
    mov ah, 0x0e
    mov bx, 7
    int 0x10
    jmp .next
.hang:
    hlt
    jmp .hang
msg:   db "DottiOS: could not read the disk. Attach the image as a hard disk.", 0
drive: db 0
align 4
dap:   db 16, 0
.n:    dw 7
.off:  dw 0x7e00
.seg:  dw 0
.lba:  dd 1, 0
times 510-($-$$) db 0
    dw 0xaa55

stage2:
    ; ---- load the kernel, 32 sectors at a time ----
    mov word [dap.off], 0
    mov word [dap.seg], KSEG
    mov dword [dap.lba], 8
    mov cx, KSECT
.load:
    mov ax, 32
    cmp cx, ax
    jae .go
    mov ax, cx
.go:
    mov [dap.n], ax
    push cx
    mov si, dap
    mov dl, [drive]
    mov ah, 0x42
    int 0x13
    pop cx
    jc fail
    mov ax, [dap.n]
    sub cx, ax
    movzx eax, ax
    add [dap.lba], eax
    shl ax, 5
    add [dap.seg], ax
    test cx, cx
    jnz .load

    ; ---- pick a 32-bit graphics mode: 1024x768, else 800x600, else 640x480 ----
    mov di, wanted
.size:
    mov ax, [di]
    test ax, ax
    jz .nomode
    mov [ww], ax
    mov ax, [di+2]
    mov [wh], ax
    add di, 4
    push di
    mov di, vbe
    mov dword [di], 'VBE2'
    mov ax, 0x4f00
    int 0x10
    cmp ax, 0x4f
    jne .nomode
    mov si, [vbe+14]
    mov ax, [vbe+16]
    mov fs, ax
.scan:
    mov cx, [fs:si]
    add si, 2
    cmp cx, 0xffff
    je .miss
    push si
    push cx
    mov di, mode
    mov ax, 0x4f01
    int 0x10
    pop cx
    pop si
    cmp ax, 0x4f
    jne .scan
    mov ax, [mode]
    and ax, 0x90
    cmp ax, 0x90
    jne .scan
    mov ax, [mode+18]
    cmp ax, [ww]
    jne .scan
    mov ax, [mode+20]
    cmp ax, [wh]
    jne .scan
    cmp byte [mode+25], 32
    jne .scan
    mov bx, cx
    or bx, 0x4000
    mov ax, 0x4f02
    int 0x10
    cmp ax, 0x4f
    jne .scan
    pop di
    jmp .a20
.miss:
    pop di
    jmp .size
.nomode:
    mov si, nomsg
    jmp fail.next
.a20:
    mov ax, 0x2401
    int 0x15
    in al, 0x92
    or al, 2
    and al, 0xfe
    out 0x92, al
    ; ---- hand over to 32-bit code ----
    mov ax, [mode+16]
    mov [info+4], ax
    mov ax, [mode+18]
    mov [info+8], ax
    mov ax, [mode+20]
    mov [info+12], ax
    mov eax, [mode+40]
    mov [info], eax
    cli
    lgdt [gdtr]
    mov eax, cr0
    or al, 1
    mov cr0, eax
    jmp 8:pm
bits 32
pm:
    mov ax, 16
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x9f000
    mov eax, cr0
    and eax, ~4                ; let the kernel use floating point and SSE
    or eax, 2
    mov cr0, eax
    mov eax, cr4
    or eax, 0x600
    mov cr4, eax
    fninit
    push dword info
    call 0x10000
    hlt
align 8
gdt:   dq 0, 0x00cf9a000000ffff, 0x00cf92000000ffff
gdtr:  dw 23
       dd gdt
info:  dd 0, 0, 0, 0           ; framebuffer, pitch, width, height
ww:    dw 0
wh:    dw 0
wanted: dw 1024,768, 800,600, 640,480, 0
nomsg: db "DottiOS: this machine has no 32-bit graphics mode.", 0
times 4096-($-$$) db 0
vbe  equ 0x9000
mode equ 0x9400
