#ifndef HAL_XMEM_H
#define HAL_XMEM_H

#include "hal/chip.h"
#include "hal_xmem_config.h"
#include <stdint.h>

#ifdef HAS_EXTERNAL_MEMORY

#  include <avr/io.h>

#  define HAL_XMEM_AVAILABLE 1

/* XMM2:0 only allows 0–6 high-order bits, or none at all: 8 (A7:0 only) or 10–16 lines.. */
#  if !((HAL_XMEM_ADDR_LINES == 8) || ((HAL_XMEM_ADDR_LINES >= 10) && (HAL_XMEM_ADDR_LINES <= 16)))
#    error "HAL_XMEM_ADDR_LINES must be 8 or 10..16 (XMM2:0 does not support 9)"
#  endif

#  if (HAL_XMEM_WAIT_LOW < 0) || (HAL_XMEM_WAIT_LOW > 3) || (HAL_XMEM_WAIT_HIGH < 0) || (HAL_XMEM_WAIT_HIGH > 3)
#    error "Wait-states must be between 0 and 3"
#  endif

#  if HAL_XMEM_SPLIT_ADDR != 0
#    if (HAL_XMEM_SPLIT_ADDR % 0x2000 != 0) || (HAL_XMEM_SPLIT_ADDR < 0x4000) || (HAL_XMEM_SPLIT_ADDR > 0xE000)
#      error "HAL_XMEM_SPLIT_ADDR must be 0 or 0x4000,0x6000,...,0xE000"
#    endif
#  endif

#  if HAL_XMEM_HEAP_EXTERNAL && !HAL_XMEM_AUTO_INIT
/* Allowed, but the user must call hal_xmem_init() before the first malloc. */
#  endif

#  if HAL_XMEM_SPLIT_ADDR == 0
#    define HAL_XMEM_SRL_VAL 0u
#  else
#    define HAL_XMEM_SRL_VAL ((HAL_XMEM_SPLIT_ADDR / 0x2000u) - 1u) /* SRL2:0 */
#  endif

#  if HAL_XMEM_ADDR_LINES == 8
#    define HAL_XMEM_XMM_VAL 7u /* without A15:8 */
#  else
#    define HAL_XMEM_XMM_VAL (16u - HAL_XMEM_ADDR_LINES) /* XMM2:0 */
#  endif

#  define HAL_XMEM_SIZE ((uint32_t) HAL_XMEM_TOP - HAL_XMEM_BASE + 1U)

/* XMCRA: SRE(7) | SRL2:0(6:4) | SRW11:10(3:2) | SRW01:00(1:0) */
#  define HAL_XMEM_XMCRA_ON ((uint8_t) ((1u << 7) | (HAL_XMEM_SRL_VAL << 4) | ((HAL_XMEM_WAIT_HIGH) << 2) | (HAL_XMEM_WAIT_LOW)))
/* XMCRB: XMBK(7) | XMM2:0(2:0) */
#  define HAL_XMEM_XMCRB_VAL ((uint8_t) (((HAL_XMEM_BUS_KEEPER) << 7) | HAL_XMEM_XMM_VAL))

/* Configure and enable. X CRB first, SER last. */
static inline void hal_xmem_init(void)
{
  XMCRB = HAL_XMEM_XMCRB_VAL;
  XMCRA = HAL_XMEM_XMCRA_ON;
}

/* Turns the interface on/off while maintaining the configuration (enables A, C, and G0–G2). */
static inline void hal_xmem_enable(void)
{
  XMCRA |= (uint8_t) (1u << 7);
}

static inline void hal_xmem_disable(void)
{
  XMCRA &= (uint8_t) ~(1u << 7);
}

/* Typed access to a fixed address in external RAM. */
#  ifndef HAL_XMEM_AT
#    define HAL_XMEM_AT(type, addr) (*(volatile type *) (uintptr_t) (addr))
#  endif

/* Heap in external RAM (use if HAL_XMEM_AUTO_INIT = 0). */
#  if HAL_XMEM_HEAP_EXTERNAL
#    include <stdlib.h>
static inline void hal_xmem_heap_init(void)
{
  __malloc_heap_start = (char *) HAL_XMEM_BASE;
  __malloc_heap_end = (char *) HAL_XMEM_TOP;
}
#  else
#    define hal_xmem_heap_init() ((void) 0)
#  endif

/* RAM test (hal_xmem.c). Returns 0 if OK, or the address of the first failure. 
* Included in the binary only if called (use -ffunction-sections -Wl,--gc-sections). */
uint16_t hal_xmem_test(uint16_t first, uint16_t last);

#else

#  define HAL_XMEM_AVAILABLE   0
#  define hal_xmem_init()      ((void) 0)
#  define hal_xmem_enable()    ((void) 0)
#  define hal_xmem_disable()   ((void) 0)
#  define hal_xmem_heap_init() ((void) 0)

#endif /* HAS_EXTERNAL_MEMORY */

#endif /* HAL_XMEM_H */