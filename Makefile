# AVR Lite SDK - Project Makefile
#
# This file contains only what varies from one project to another.
# The build rules are located in tools/base.mk.
#
# Usage: ./setup.sh (select the board and generate board.mk)
#       make | make flash | make size | make info | make clean

# Firmware name (generates build/<PROJECT>.elf / .hex)
PROJECT := examples/eeprom_example

# Extra preprocessor defines forced on top of sdkconfig (Kconfig).
# Prefer configuring HAL features via `make menuconfig` (reads Kconfig files).
EXTRA_DEFINES :=

# Optional extra flags
EXTRA_CFLAGS := -Wno-strict-prototypes

include sdk/mk/base.mk
