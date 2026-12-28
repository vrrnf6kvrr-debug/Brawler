TARGET := brawler
BUILD := build
SOURCES := source
INCLUDES :=

CFLAGS := -mthumb -mthumb-interwork -O2 -Wall
LDFLAGS := -mthumb -mthumb-interwork

include $(DEVKITARM)/gba_rules
