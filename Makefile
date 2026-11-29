# AVR Lite SDK - Project Makefile
#
# This file contains only what varies from one project to another.
# The build rules are located in tools/base.mk.
#
# Usage: ./setup.sh (select the board and generate board.mk)
#       make | make flash | make size | make info | make clean

# Firmware name (generates build/<PROJECT>.elf / .hex)
PROJECT := main

# Flags to enable features in the HAL
EXTRA_DEFINES := \
	# -DHAL_EEPROM_USE_CALLBACK ### EEPROM callback when write operation is done

# Optional extra flags
EXTRA_CFLAGS := -Wno-strict-prototypes

include sdk/mk/base.mk
