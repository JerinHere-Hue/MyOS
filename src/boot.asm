[org 0x7c00]
[bits 16]
KERNEL_LOCATION equ 0x1000

jmp short start     ; skip over the data byte below, never execute it

; boot disk
BOOT_DISK: db 0

start:
mov [BOOT_DISK], dl

; zero out the segment registers
xor ax, ax
mov es, ax
mov ds, ax
; set up stack
mov bp, 0x8000
mov sp, bp

; reset the disk system first — some BIOS/emulator drives report
; "not ready" errors on the very first int 0x13 call without this
mov ah, 0x00
mov dl, [BOOT_DISK]
int 0x13

; check whether this device supports LBA extended reads (ah=0x41).
; real/virtual hard disks usually say yes; floppies usually say no.
mov ah, 0x0E
mov al, '1'
int 0x10

mov ah, 0x41
mov bx, 0x55AA
mov dl, [BOOT_DISK]
int 0x13
jc use_chs          ; carry set = extensions genuinely not supported, fall back to CHS

; --- LBA path (hard disk) ---
mov ah, 0x0E
mov al, '2'
int 0x10

mov ah, 0x42
mov dl, [BOOT_DISK]
mov si, DAP
int 0x13
jc disk_error
jmp disk_ok

; --- CHS path (floppy) ---
use_chs:
mov ah, 0x0E
mov al, '3'
int 0x10

mov bx, KERNEL_LOCATION
mov ah, 0x02        ; CHS read function
mov al, 20          ; number of sectors to read
mov ch, 0x00        ; cylinder 0
mov dh, 0x00        ; head 0
mov cl, 0x02        ; starting sector 2 (CHS counts sectors from 1; boot sector is 1)
mov dl, [BOOT_DISK]
int 0x13
jc disk_error
jmp disk_ok

disk_error:
    mov bl, ah          ; save the BIOS error code before it gets clobbered
    mov ah, 0x0E
    mov al, 'E'
    int 0x10

    mov al, bl
    shr al, 4
    call print_hex_nibble

    mov al, bl
    and al, 0x0F
    call print_hex_nibble

    jmp $

print_hex_nibble:
    cmp al, 10
    jl .digit
    add al, 'A' - 10
    jmp .print
.digit:
    add al, '0'
.print:
    mov ah, 0x0E
    int 0x10
    ret

disk_ok:
    mov ah, 0x0E
    mov al, 'K'
    int 0x10

; clear the screen
mov ah, 0x0
mov al, 0x3
int 0x10

; setting up the code and data segments for protected mode
CODE_SEG equ GDT_Code - GDT_Start
DATA_SEG equ GDT_Data - GDT_Start

; switch to protected mode
cli
lgdt [GDT_Descriptor]
mov eax, cr0
or eax, 1
mov cr0, eax
jmp CODE_SEG:ProtectedMode

; Disk Address Packet for the LBA read above
DAP:
    db 0x10             ; size of this packet (16 bytes)
    db 0                ; unused, must be 0
    dw 20               ; number of sectors to read
    dw KERNEL_LOCATION  ; offset to load to
    dw 0                ; segment to load to (0, since KERNEL_LOCATION is a flat offset)
    dq 1                ; starting LBA sector (1 = right after the boot sector, which is sector 0)

; set up the GDT
GDT_Start:

GDT_Null:
    dq 0

GDT_Code:
    dw 0xFFFF
    dw 0x0000
    db 0x00
    db 10011010b
    db 11001111b
    db 0x00

GDT_Data:
    dw 0xFFFF
    dw 0x0000
    db 0x00
    db 10010010b
    db 11001111b
    db 0x00

GDT_End:

GDT_Descriptor:
    dw GDT_End - GDT_Start - 1
    dd GDT_Start

; protected mode entry point
[bits 32]

ProtectedMode:

    ; Load data segment selectors
    mov ax, DATA_SEG
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ebp, 0x9000
    mov esp, ebp

    ; call main
    jmp KERNEL_LOCATION

times 510 - ($ - $$) db 0
dw 0xaa55
