#ifndef HAL_WDT_H
#define HAL_WDT_H

#include <avr/interrupt.h>
#include <avr/io.h>
#include <avr/wdt.h>
#include <stdint.h>

typedef enum __attribute__((packed))
{
  WDT_TIMEOUT_15MS = WDTO_15MS,
  WDT_TIMEOUT_30MS = WDTO_30MS,
  WDT_TIMEOUT_60MS = WDTO_60MS,
  WDT_TIMEOUT_120MS = WDTO_120MS,
  WDT_TIMEOUT_250MS = WDTO_250MS,
  WDT_TIMEOUT_500MS = WDTO_500MS,
  WDT_TIMEOUT_1S = WDTO_1S,
  WDT_TIMEOUT_2S = WDTO_2S,

#if defined(WDP3) && defined(WDTO_4S)
  WDT_TIMEOUT_4S = WDTO_4S,
#endif

#if defined(WDP3) && defined(WDTO_8S)
  WDT_TIMEOUT_8S = WDTO_8S,
#endif
} wdt_timeout_t;

static inline __attribute__((always_inline)) void hal_wdt_enable(const wdt_timeout_t t)
{
  wdt_enable((uint8_t) t);
}

static inline __attribute__((always_inline)) void hal_wdt_disable(void)
{
  wdt_disable();
}

static inline __attribute__((always_inline)) void hal_wdt_feed(void)
{
  wdt_reset();
}

void hal_system_reset(void) __attribute__((noreturn));

#endif /* HAL_WDT_H */