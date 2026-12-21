# NullCore

A minimal x86 32-bit kernel built from scratch for educational purposes.

---

## Roadmap

### Bootstrapping
- [x] Kernel entry point
- [x] Stack initialization
- [x] Direct VGA text output
- [x] Basic printing utilities

### CPU Control
- [x] Global Descriptor Table (GDT)
- [x] Interrupt Descriptor Table (IDT)
- [x] ISR stubs (all 32 CPU exceptions)

### Interrupt System
- [x] PIC remapping
- [x] Hardware IRQ handling
- [x] Keyboard input

### Memory Management
- [x] Physical memory map (parse multiboot)
- [x] Physical frame allocator
- [x] Paging (virtual memory)
- [x] Kernel heap (kmalloc/kfree)

### Execution Model
- [x] Timer (PIT)
- [x] Task switching primitives
- [x] Basic scheduler
- [x] System call interface

### User Space
- [x] Address space control
- [x] TSS (ring 3 → ring 0 stack switch)
- [x] ELF loader
- [x] First user process

### Networking
- [x] PCI enumeration
- [x] NIC driver (RTL8139: TX, RX, interrupts)
- [x] Ethernet layer (frame dispatch by EtherType)
- [x] ARP (address resolution)
- [x] IPv4 (header parsing, routing decision)
- [x] ICMP (ping)
- [x] UDP
- [x] TCP

### Filesystem
- [x] ATA/IDE disk driver
- [x] Filesystem format (on-disk layout, superblock)
- [x] Directory structure / path resolution
- [x] File allocation & free space tracking
- [x] Kernel API: read, write, create, remove, list
 
### Kernel Shell
- [ ] Keyboard ring buffer
- [ ] Line editor (echo, backspace, enter)
- [ ] Command parser and dispatch table
- [ ] Filesystem builtins (ls, cat, mkdir, touch, rm, write, cd, pwd)
- [ ] Run a program from disk (load ELF, start in ring 3)
 
### Later
- [ ] fd table and file syscalls (open, read, write, close)
- [ ] Blocking I/O (wait queues, sleep/wake)
- [ ] Socket syscalls
- [ ] fork / exec
- [ ] Userspace shell
 
---

## Project Structure


```
boot/        # Boot and low-level entry (assembly)
kernel/      # Core kernel code (C + ASM)
user/        # User space programs
docs/        # Technical documentation (per subsystem)
linker.ld    # Memory layout definition
Makefile     # Build system
```

---

## Build

**Requirements:** `nasm`, `gcc` (32-bit), `ld`, `make`, `qemu-system-x86_64`

```
make      # build
make run  # run in QEMU
```

---

## Notes
* Targets x86 32-bit protected mode
* No external libraries
* Tested under QEMU
