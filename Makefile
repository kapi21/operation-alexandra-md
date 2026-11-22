# Makefile for Operation Alexandra SMS Port
# Requires SDCC and DevKitSMS

# Project name
PROJECT = operation_alexandra

# Directories
SRC_DIR = src
BUILD_DIR = build
OUTPUT_DIR = bin

# DevKitSMS path (adjust if needed)
DEVKITSMS = lib/devkitsms

# Compiler and tools
CC = sdcc
AS = sdasz80
LD = sdcc
OBJCOPY = objcopy

# Compiler flags
CFLAGS = -mz80 --opt-code-speed --std-sdcc99 -I$(DEVKITSMS)
LDFLAGS = -mz80 --no-std-crt0 --data-loc 0xC000

# Source files
SOURCES = $(SRC_DIR)/main.c \
          $(SRC_DIR)/hero_sprite.c

# DevKitSMS library
DEVKITSMS_LIB = $(DEVKITSMS)/SMSlib.lib
DEVKITSMS_CRT0 = $(DEVKITSMS)/crt0_sms.rel

# Object files
OBJECTS = $(SOURCES:.c=.rel)

# Output files
OUTPUT_IHX = $(BUILD_DIR)/$(PROJECT).ihx
OUTPUT_SMS = $(OUTPUT_DIR)/$(PROJECT).sms

.PHONY: all clean run

all: $(OUTPUT_SMS)

# Create directories
$(BUILD_DIR):
	@if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"

$(OUTPUT_DIR):
	@if not exist "$(OUTPUT_DIR)" mkdir "$(OUTPUT_DIR)"

# Compile C files to .rel
%.rel: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Link to create .ihx
$(OUTPUT_IHX): $(OBJECTS) $(BUILD_DIR) $(OUTPUT_DIR)
	$(LD) $(LDFLAGS) $(DEVKITSMS_CRT0) $(OBJECTS) $(DEVKITSMS_LIB) -o $@

# Convert .ihx to .sms
$(OUTPUT_SMS): $(OUTPUT_IHX)
	@echo Converting to SMS format...
	@python tools/ihx2sms.py $(OUTPUT_IHX) $(OUTPUT_SMS)

clean:
	@if exist "$(SRC_DIR)\*.rel" del /Q "$(SRC_DIR)\*.rel"
	@if exist "$(SRC_DIR)\*.lst" del /Q "$(SRC_DIR)\*.lst"
	@if exist "$(SRC_DIR)\*.sym" del /Q "$(SRC_DIR)\*.sym"
	@if exist "$(SRC_DIR)\*.asm" del /Q "$(SRC_DIR)\*.asm"
	@if exist "$(BUILD_DIR)" rmdir /S /Q "$(BUILD_DIR)"
	@if exist "$(OUTPUT_DIR)" rmdir /S /Q "$(OUTPUT_DIR)"

run: $(OUTPUT_SMS)
	@echo Running in emulator...
	@start $(OUTPUT_SMS)
