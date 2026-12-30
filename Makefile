.PHONY: clean fclean all run 

# Compiler / Assembler / Linker
CC      := gcc
ASM     := nasm
LD      := ld
DEBUG   ?= 0 

# Flags
CFLAGS 	:= -m32 -ffreestanding -fno-stack-protector -nostdlib -nostdinc -c
ASFLAGS := -f elf32
LDFLAGS := -m elf_i386 -T linker.ld

ifeq ($(DEBUG),1)
	CFLAGS += -DDEBUG
endif

ifeq ($(NEW),1)
	CFLAGS += -DNEW
endif

# Files
ASM_SRC := $(shell find . -name "*.asm" ! -name "user_program_asm.asm")
ASM_OBJ := $(ASM_SRC:.asm=.o)

C_SRC   := $(shell find . -name "*.c" ! -name "user_program.c")
C_OBJ   := $(C_SRC:.c=.o)



# Header 
INCL   	:= 	-I./kernel/interrupts/ \
						-I./kernel/services/ \
						-I./kernel/drivers/ \
						-I./kernel/include/ \
						-I./kernel/process/ \
						-I./kernel/memory/ \
						-I./kernel/klibc/ \
						-I./kernel/shell/ \
						-I./kernel/boot/ \
						-I./kernel/core/ \
						-I./kernel/cpu/ \
						-I./kernel/elf/ \
						-I./kernel/net/ \
						-I./kernel/fs/ \

TARGET  := kernel.bin


TAP_IF := nulltap0
NET_ID := nullcore-net
NET_CAPTURE_FILE := null-core-capture.pcap 
DISK_IMAGE_FILE := null-core-disk.img


# kernel/elf/initrd.o: kernel/elf/initrd.asm user_program
# 	$(ASM) $(ASFLAGS) $< -o $@

user/user_program_asm.o: user/user_program_asm.asm 
	$(ASM) $(ASFLAGS) $< -o $@


user_program: user/user_program_asm.o user/user_program.c
	$(CC) -m32 -nostdlib -nostartfiles -static -no-pie -fno-pic -fno-plt \
	      -T user/user.ld -o $@ $^



# Default target
all: $(DISK_IMAGE_FILE) user_program $(TARGET)

# Link everything
$(TARGET): $(ASM_OBJ) $(C_OBJ)
	@$(LD) $(LDFLAGS)  -o $@ $^
	@rm -f $(ASM_OBJ) $(C_OBJ)

# Compile C sources
kernel/%.o: kernel/%.c
	@$(CC) $(CFLAGS) $(INCL) $< -o $@

kernel/%.o: kernel/%.asm 
	@$(ASM) $(ASFLAGS) $< -o $@


$(DISK_IMAGE_FILE):
	qemu-img create -f raw $(DISK_IMAGE_FILE) 32M

# Clean
clean:
	rm -f $(ASM_OBJ) $(C_OBJ) user_program user/user_program_asm.o 
fclean: clean
	rm -f $(TARGET) user_program disk.img 

net:
	sudo ip tuntap add dev $(TAP_IF) mode tap
	sudo ip link set $(TAP_IF) up
	sudo ip addr add 192.168.100.1/24 dev $(TAP_IF)


run-net: all
	qemu-system-i386 -kernel $(TARGET) \
		-drive file=$(DISK_IMAGE_FILE),format=raw,index=0,media=disk \
		-netdev tap,id=$(NET_ID),ifname=$(TAP_IF),script=no,downscript=no \
		-device rtl8139,netdev=$(NET_ID),mac=AA:12:34:56:78:FF \
		-object filter-dump,id=f1,netdev=$(NET_ID),file=$(NET_CAPTURE_FILE)

# Running
run: all
	qemu-system-i386 -kernel $(TARGET) \
		-drive file=$(DISK_IMAGE_FILE),format=raw,index=0,media=disk \
		-netdev user,id=$(NET_ID) \
		-device rtl8139,netdev=$(NET_ID),mac=AA:12:34:56:78:FF \
		-object filter-dump,id=f1,netdev=$(NET_ID),file=$(NET_CAPTURE_FILE)
