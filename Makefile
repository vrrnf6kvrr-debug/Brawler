.SUFFIXES:
TARGET := brawler
BUILD := build
SOURCES := .
INCLUDES :=
include $(DEVKITARM)/gba_rules
ARCH := -mthumb -mthumb-interwork -mcpu=arm7tdmi
CFLAGS := -O2 -Wall $(ARCH)
CXXFLAGS := $(CFLAGS)
ASFLAGS := $(ARCH)
LDFLAGS := $(ARCH)
LIBS := -lgba
LIBDIRS := $(LIBGBA)
ifneq ($(BUILD),$(notdir $(CURDIR)))
export OUTPUT := $(CURDIR)/$(TARGET)
export VPATH := $(CURDIR)/.
export DEPSDIR := $(CURDIR)/$(BUILD)
CFILES := $(notdir $(wildcard *.c))
CPPFILES :=
SFILES :=
export LD := $(CC)
export OFILES := $(CFILES:.c=.o)
export INCLUDE := -I$(CURDIR)/$(BUILD) \
-I$(LIBGBA)/include
export LIBPATHS := -L$(LIBGBA)/lib
.PHONY: all clean
all: $(BUILD)
$(BUILD):
	@mkdir -p $(BUILD)
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile
clean:
	rm -rf $(BUILD) $(TARGET).elf $(TARGET).gba
else
$(OUTPUT).gba: $(OUTPUT).elf
$(OUTPUT).elf: $(OFILES)
-include $(DEPSDIR)/*.d
endif
