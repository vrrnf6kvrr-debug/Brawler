.SUFFIXES:

ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM")
endif

include $(DEVKITARM)/gba_rules

TARGET		:= brawler
BUILD		:= build
SOURCES		:= source
INCLUDES	:= include
GRAPHICS	:= graphics

ARCH		:= -mthumb -mthumb-interwork
CFLAGS		:= -g -Wall -O2 -mcpu=arm7tdmi -mtune=arm7tdmi $(ARCH)
CFLAGS		+= $(INCLUDE)
CXXFLAGS	:= $(CFLAGS) -fno-rtti -fno-exceptions
ASFLAGS		:= -g $(ARCH)
LDFLAGS		= -g $(ARCH) -Wl,-Map,$(notdir $*.map)

LIBS		:= -lgba
LIBDIRS		:= $(LIBGBA)

ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT	:= $(CURDIR)/$(TARGET)
export TOPDIR	:= $(CURDIR)
export VPATH	:= $(foreach dir,$(SOURCES) $(GRAPHICS),$(CURDIR)/$(dir))
export DEPSDIR	:= $(CURDIR)/$(BUILD)

export GFXFILES	:= $(foreach dir,$(GRAPHICS),$(notdir $(wildcard $(dir)/*.png $(dir)/*.PNG)))
export OFILES	:= $(addsuffix .o,$(basename $(GFXFILES))) $(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)

CFILES		:= $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES	:= $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES		:= $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))

export LD	:= $(CC)
export OFILES	:= $(GFXFILES:.png=.o) $(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)
export INCLUDE	:= $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
		   $(foreach dir,$(LIBDIRS),-I$(dir)/include) \
		   -I$(CURDIR)/$(BUILD)
export LIBPATHS	:= $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

.PHONY: all clean

all: $(BUILD)

$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@echo clean ...
	@rm -fr $(BUILD) $(TARGET).elf $(TARGET).gba

else

DEPENDS	:= $(OFILES:.o=.d)

$(OFILES)		:	$(GFXFILES:.png=.h)
$(OUTPUT).gba	:	$(OUTPUT).elf
$(OUTPUT).elf	:	$(OFILES)

-include $(DEPENDS)
$(OFILES)		:	$(addsuffix .h,$(basename $(GFXFILES)))
endif
