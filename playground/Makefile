
CC := x86_64-elf-gcc

CFLAGS := -O2 \
	-ffreestanding \
	-fno-pie \
	-fno-stack-protector \
	-fno-asynchronous-unwind-tables \
	-fno-unwind-tables \
	-mcmodel=large \
	-mno-red-zone \
	-mno-sse2 \
	-Wall -Wextra

LDFLAGS := -nostdlib -static -no-pie \
	-Wl,-T,linker.ld \
	-Wl,--build-id=none

BUILD_DIR := build
ADAM_ELF := $(BUILD_DIR)/adam.elf

# Recursively find all source files
ADAM_C_SOURCES := $(shell find adam -type f -name '*.c')
ADAM_ASM_SOURCES := $(shell find adam -type f -name '*.s')

# Include directories
ADAM_INCLUDE_DIRS := $(shell find adam -type d)

INCLUDES := $(addprefix -I,$(ADAM_INCLUDE_DIRS))

.PHONY: all clean apps

all: $(ADAM_ELF) apps

$(ADAM_ELF): $(ADAM_C_SOURCES) $(ADAM_ASM_SOURCES) linker.ld
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) $(LDFLAGS) -o $@ $(ADAM_C_SOURCES) $(ADAM_ASM_SOURCES)

BIN_DIR := bin
APP_COMMON_SOURCES := $(wildcard $(BIN_DIR)/lib/*.c)
APP_COMMON_ASM := $(wildcard $(BIN_DIR)/lib/*.s)
APP_BUILD_DIR := $(BUILD_DIR)/bin
APP_SOURCES := $(wildcard $(BIN_DIR)/*.c)
APP_TARGETS := $(patsubst $(BIN_DIR)/%.c,$(APP_BUILD_DIR)/%.elf,$(APP_SOURCES))
APP_LINKER := app_linker.ld
APP_LDFLAGS := -nostdlib -static -no-pie \
	-Wl,-T,$(APP_LINKER) \
	-Wl,--build-id=none

# Assign each app a distinct 64 GiB link window, in sorted source order.
app-index = $(if $(filter $(1),$(firstword $(2))),0,$(if $(word 1,$(2)),$(shell expr 1 + $(call app-index,$(1),$(wordlist 2,$(words $(2)),$(2)))),0))
APP_INDEX = $(call app-index,$(BIN_DIR)/$*.c,$(APP_SOURCES))
APP_BASE = $(shell printf '0x%x' $$((618475290624 + $(APP_INDEX) * 68719476736)))

apps: $(APP_TARGETS)

$(APP_BUILD_DIR)/%.elf: $(BIN_DIR)/%.c $(APP_LINKER) $(APP_COMMON_SOURCES) $(APP_COMMON_ASM)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -I$(BIN_DIR) -I$(BIN_DIR)/lib $(APP_LDFLAGS) \
		-Wl,--defsym=APP_BASE=$(APP_BASE) -o $@ $< $(APP_COMMON_SOURCES) $(APP_COMMON_ASM)

clean:
	rm -rf $(BUILD_DIR) adam.elf
