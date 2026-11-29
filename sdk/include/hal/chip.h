#ifndef HAL_CHIP_REGISTERS
#define HAL_CHIP_REGISTERS

#include <avr/io.h>

#ifdef EECR
#define HAS_EEPROM 1
#endif

#endif // HAL_CHIP_REGISTERS