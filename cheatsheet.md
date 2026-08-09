# Bare Metal x86 Bootloader Cheat Sheet

Personal reference — BIOS interrupts, GDT bytes, magic addresses. Keep this open every time you touch boot code.

---

## Magic Addresses

| Address | What lives here |
|---|---|
| `0x7C00` | Where BIOS loads your boot sector and jumps to. `org 0x7C00` always. |
| `0x1000` | Common spot to load your kernel to (your `KERNEL_LOCATION`) — arbitrary but must match between bootloader's `int 0x13` load address and linker's `-Ttext`. |
| `0xB8000` | VGA text-mode video memory, starts here. Writing bytes here = writing to the screen, no BIOS needed. |
| `0x0000:0x0000` | Start of the Interrupt Vector Table (256 entries, 4 bytes each — segment:offset pairs BIOS fills in at boot). |

### VGA text mode memory layout (0xB8000+)
Each on-screen character = **2 bytes**:
```
[byte 0: ASCII character] [byte 1: attribute/color byte]
```
Attribute byte format: `background(4 bits) | foreground(4 bits)`. If you only write the character byte, color is whatever was already there — write both for predictable color.

---

## Boot Signature

```nasm
times 510 - ($ - $$) db 0   ; pad to 510 bytes
dw 0xAA55                   ; boot signature — MUST be last 2 bytes of sector
```
- Total sector = 512 bytes exactly.
- `$` = current address, `$$` = start of this section. `$ - $$` = bytes written so far.
- `dw 0xAA55` writes bytes `55 AA` in memory (little-endian) — BIOS checks for exactly this at the end of a sector to decide "bootable."

---

## `mov` Direction (never forget this)
```
mov destination, source
```
Destination (left) gets overwritten. Source (right) is read, never changed.

---

## GDT (Global Descriptor Table)

### Structure
```nasm
GDT_Start:

GDT_Null:
    dq 0                 ; mandatory null descriptor, always all zeros, 8 bytes

GDT_Code:
    dw 0xFFFF            ; limit (bits 0-15)
    dw 0x0000            ; base (bits 0-15)
    db 0x00              ; base (bits 16-23)
    db 10011010b         ; access byte — CODE
    db 11001111b         ; flags (4 bits) + limit (bits 16-19)
    db 0x00              ; base (bits 24-31)

GDT_Data:
    dw 0xFFFF
    dw 0x0000
    db 0x00
    db 10010010b         ; access byte — DATA (only diff from code: executable bit)
    db 11001111b
    db 0x00

GDT_End:

GDT_Descriptor:
    dw GDT_End - GDT_Start - 1   ; size of GDT minus 1
    dd GDT_Start                 ; address of GDT

CODE_SEG equ GDT_Code - GDT_Start
DATA_SEG equ GDT_Data - GDT_Start
```

### The two magic access bytes (memorize these two, nothing else)
```
Code segment: 10011010b
Data segment: 10010010b
```
Only bit 3 (executable) differs. Breakdown:
```
bit 7: Present         = 1
bits 6-5: Privilege     = 00  (ring 0)
bit 4: Descriptor type  = 1   (code/data, not system)
bit 3: Executable       = 1 for code, 0 for data   <- only difference
bit 2: Direction/Conform= 0
bit 1: Read/Write       = 1   (readable code / writable data)
bit 0: Accessed         = 0   (CPU sets this itself)
```

### The flags nibble (both code and data use the same one)
```
11001111b  ->  flags = 1100, limit high nibble = 1111
Flags:
  Granularity = 1   (limit scaled by 4KB -> covers full 4GB)
  Size        = 1   (32-bit segment)
  (other 2 bits = 0 for basic flat setup)
```

### Switching to protected mode — the exact sequence
```nasm
cli                     ; disable interrupts before switching
lgdt [GDT_Descriptor]   ; load the GDT
mov eax, cr0
or eax, 1               ; set Protection Enable bit (bit 0 of CR0)
mov cr0, eax
jmp CODE_SEG:ProtectedMode   ; mandatory far jump, flushes pipeline

[bits 32]
ProtectedMode:
    mov ax, DATA_SEG
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ebp, 0x9000     ; new 32-bit stack
    mov esp, ebp
    jmp KERNEL_LOCATION ; hand off to loaded kernel
```

---

## BIOS Interrupts — the ones you'll actually use

**Pattern: `mov ah, [function code]` -> `int [interrupt number]` -> BIOS does the thing**

### `int 0x10` — Video
| AH | Function |
|---|---|
| `0x00` | Set video mode (AL = mode, e.g. `0x03` = clear/reset text mode) |
| `0x02` | Set cursor position (DH=row, DL=col) |
| `0x0E` | Teletype output — print char in AL, advance cursor |

### `int 0x16` — Keyboard
| AH | Function |
|---|---|
| `0x00` | Wait for keypress (blocking) — returns AL=ASCII char, AH=scancode |
| `0x01` | Check if key available (non-blocking) |

### `int 0x13` — Disk
| AH | Function |
|---|---|
| `0x00` | Reset disk system |
| `0x02` | Read sectors (CHS-based) — the classic method |
| `0x41` | Check for LBA extensions support |
| `0x42` | Extended read sectors (LBA-based) |

**`int 0x13`, `ah=0x02` full register setup:**
```nasm
mov ah, 0x02        ; function: read sectors
mov al, [count]     ; number of sectors to read
mov ch, 0x00        ; cylinder number
mov dh, 0x00        ; head number
mov cl, 0x02        ; starting sector (1 = boot sector itself, so start at 2)
mov dl, [BOOT_DISK] ; drive number (BIOS gives you this in dl at boot — save it early!)
mov bx, DEST_ADDR   ; where in memory to load the data
int 0x13
```

### `int 0x15` — System
| AH | Function |
|---|---|
| `0xE820` | Query memory map — needed once you build a real kernel and need to know usable RAM |

---

## je vs jz
Same underlying instruction, two names. `je` reads naturally after `cmp`, `jz` reads naturally after arithmetic/logic ops that set the zero flag directly (like `or al,al`). Both check ZF=1.

---

## The "read a string from memory" loop pattern (manual version)
```nasm
mov bx, someString

loopTop:
    mov al, [bx]      ; get byte at address in bx
    cmp al, 0         ; check for null terminator
    je done
    mov ah, 0x0E
    int 0x10          ; print it
    inc bx            ; move to next byte
    jmp loopTop
done:
```
`lodsb` does the same thing automatically using `si` instead of `bx` (read + auto-increment in one instruction), but only works with `si` specifically.

---

## Toolchain quick reference (your Makefile)
```
nasm -f bin file.asm -o file.bin     ; raw flat binary, no headers (bootloader)
nasm -f elf file.asm -o file.o       ; ELF object file (for linking with C/C++)
i386-elf-gcc -ffreestanding -m32 -c file.cpp -o file.o   ; freestanding = no OS/libc assumed
i386-elf-ld -Ttext 0x1000 a.o b.o --oformat binary -o out.bin  ; link + strip ELF back to raw binary
cat boot.bin kernel.bin padding.bin > OS.bin   ; concatenate final disk image
qemu-system-i386 -drive format=raw,file=OS.bin,if=floppy   ; run it
```
