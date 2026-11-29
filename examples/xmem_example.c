/**
 * @file    hal_xmem_example.c
 * @brief   XMEM usage example: Arduino Mega 2560 + 74HC573 latch + 62256 SRAM (32 KB).
 *
 * Configuration
 * -------------
 * The library ships with a configuration header, hal_xmem_config.h, which
 * holds the default value of every option listed below. Each option is
 * guarded by #ifndef, so the definitions in this file (placed before the
 * include of hal_xmem.h) take precedence and the header does not need to
 * be edited.
 *
 * Options available in hal_xmem_config.h:
 *   HAL_XMEM_AUTO_INIT      0/1    Enable XMEM automatically in .init3.
 *   HAL_XMEM_HEAP_EXTERNAL  0/1    Place the malloc() heap in external RAM.
 *   HAL_XMEM_ADDR_LINES     8,10..16  Address lines used (16 = 64 KB, 15 = 32 KB, ...).
 *                                  Unused PC7..PC2 pins are released as GPIO.
 *   HAL_XMEM_SPLIT_ADDR     0 or 0x4000..0xE000 (step 0x2000)
 *                                  Start of the upper sector; 0 = no split.
 *   HAL_XMEM_WAIT_LOW       0..3   Wait-states, lower sector.
 *   HAL_XMEM_WAIT_HIGH      0..3   Wait-states, upper sector (or whole space
 *                                  when no split is used).
 *   HAL_XMEM_BUS_KEEPER     0/1    Bus keeper on AD7:0.
 *   HAL_XMEM_BASE/TOP       Address range for the heap and hal_xmem_test().
 *
 * Scope
 * -----
 * Definitions made in this file affect this translation unit only. The
 * inline hal_xmem_init() is compiled here and therefore honors them. The
 * automatic init in section .init3 (HAL_XMEM_AUTO_INIT) lives in hal_xmem.c,
 * which does not see these definitions: to use it, or HAL_XMEM_HEAP_EXTERNAL,
 * set the option in hal_xmem_config.h or pass it with -D on the command line.
 */

/* ---------- XMEM configuration for this example ---------- */
#define HAL_XMEM_AUTO_INIT     0  /* manual init from main()            */
#define HAL_XMEM_HEAP_EXTERNAL 0  /* malloc() stays in internal SRAM    */
#define HAL_XMEM_ADDR_LINES    15 /* 32 KB (A14:8 used, PC7 freed)      */
#define HAL_XMEM_SPLIT_ADDR    0  /* single sector                      */
#define HAL_XMEM_WAIT_LOW      0
#define HAL_XMEM_WAIT_HIGH     0       /* no wait-states                     */
#define HAL_XMEM_BUS_KEEPER    1       /* avoid floating AD7:0               */
#define HAL_XMEM_BASE          0x2200u /* first byte after internal SRAM     */
#define HAL_XMEM_TOP           0x7FFFu /* 32 KB => 0x2200..0x7FFF            */

#include "hal/xmem/hal_xmem.h"
#include <avr/io.h>

#define LED_PB7 (1u << PB7) /* on-board LED (pin 13) */

int main(void)
{
  DDRB |= LED_PB7;

  hal_xmem_init();

  /* LED on = external RAM passed the test */
  if (hal_xmem_test(HAL_XMEM_BASE, HAL_XMEM_TOP) == 0)
  {
    PORTB |= LED_PB7;
  }

  /* Direct typed access to an external address */
  HAL_XMEM_AT(uint16_t, 0x3000) = 0xBEEF;

  for (;;)
  {
  }
}