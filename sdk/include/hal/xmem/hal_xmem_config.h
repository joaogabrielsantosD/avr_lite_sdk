#ifndef HAL_XMEM_CONFIG_H
#define HAL_XMEM_CONFIG_H

#include "hal/chip.h"

#ifdef HAS_EXTERNAL_MEMORY

#  include <avr/io.h>

/* 1 = The library configures XMEM automatically in .init3 (before .data/.bss and main). 
* Necessary if .data/.bss/heap are located in external RAM.. */
#  ifndef CONFIG_HAL_XMEM_AUTO_INIT
#    define CONFIG_HAL_XMEM_AUTO_INIT 0
#  endif

/* 1 = malloc() begins using external RAM (HAL_XMEM_BASE..HAL_XMEM_TOP). */
#  ifndef CONFIG_HAL_XMEM_HEAP_EXTERNAL
#    define CONFIG_HAL_XMEM_HEAP_EXTERNAL 0
#  endif

/* Total number of address lines used (A0..A(n-1)). Range: 8..16. 
* 16 = 64 KB (A15:8 used), 15 = 32 KB, 13 = 8 KB...
* Unused high-order address pins revert to standard I/O (PC7, PC6...). */
#  ifndef CONFIG_HAL_XMEM_ADDR_LINES
#    define CONFIG_HAL_XMEM_ADDR_LINES 16
#  endif

/* Address where the upper sector begins. 0 = no sector division. 
* Valid values: 0x4000, 0x6000, 0x8000, 0xA000, 0xC000, 0xE000. */
#  ifndef CONFIG_HAL_XMEM_SPLIT_ADDR
#    define CONFIG_HAL_XMEM_SPLIT_ADDR 0
#  endif

/* Wait-states (0–3) for the lower and upper sectors. 
* 0 = none | 1 = +1 cycle to the strobe | 2 = +2 cycles | 
* 3 = +2 cycles to the strobe and +1 cycle before new data appears on the bus. 
* When split mode is not used, only HAL_XMEM_WAIT_HIGH applies. */
#  ifndef CONFIG_HAL_XMEM_WAIT_LOW
#    define CONFIG_HAL_XMEM_WAIT_LOW 0
#  endif
#  ifndef CONFIG_HAL_XMEM_WAIT_HIGH
#    define CONFIG_HAL_XMEM_WAIT_HIGH 0
#  endif

/* 1 = bus-keeper on lines AD7:0 (prevents a floating bus). */
#  ifndef CONFIG_HAL_XMEM_BUS_KEEPER
#    define CONFIG_HAL_XMEM_BUS_KEEPER 0
#  endif

/* Address range used by the heap/test. */
#  ifndef CONFIG_HAL_XMEM_BASE
#    define CONFIG_HAL_XMEM_BASE (RAMEND + 1U) /* first byte after the internal SRAM */
#  endif
#  ifndef CONFIG_HAL_XMEM_TOP
#    define CONFIG_HAL_XMEM_TOP XRAMEND
#  endif

#endif /* HAS_EXTERNAL_MEMORY */

#endif /* HAL_XMEM_CONFIG_H */