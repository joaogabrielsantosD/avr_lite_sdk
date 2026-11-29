#include "hal/xmem/hal_xmem.h"

#ifdef HAS_EXTERNAL_MEMORY

#  if HAL_XMEM_AUTO_INIT
/*
 * .init3: after zeroing r1/SREG/SP (.init2) and BEFORE copying .data and
 * zeroing .bss (.init4). This allows .data/.bss to reside in external RAM. 
 * 'naked' = no prologue/epilogue; execution flow falls through to the next init section.
 */
void hal_xmem_early_init(void) __attribute__((naked, used, section(".init3")));
void hal_xmem_early_init(void)
{
  hal_xmem_init();
}

#    if HAL_XMEM_HEAP_EXTERNAL
/*
 * .init5: AFTER .init4. __malloc_heap_start/end are initialized
 * variables (in .data); if they were written to in .init3, .init4 would
 * overwrite them with their default values.
 */
void hal_xmem_heap_early_init(void) __attribute__((naked, used, section(".init5")));
void hal_xmem_heap_early_init(void)
{
  hal_xmem_heap_init();
}
#    endif
#  endif

/* Test performed in two passes (standard and inverted pattern), with each address assigned a
* different value: detects shorted or open address/data lines. */
uint16_t hal_xmem_test(uint16_t first, uint16_t last)
{
  for (uint8_t pass = 0; pass < 2; pass++)
  {
    uint8_t inv = pass ? 0xFFu : 0x00u;
    uint16_t a = first;
    do
    {
      HAL_XMEM_AT(uint8_t, a) = (uint8_t) ((a ^ (a >> 8)) ^ inv);
    } while (a++ != last);

    a = first;
    do
    {
      if (HAL_XMEM_AT(uint8_t, a) != (uint8_t) ((a ^ (a >> 8)) ^ inv))
      {
        return a;
      }
    } while (a++ != last);
  }
  return 0;
}

#endif /* HAS_EXTERNAL_MEMORY */