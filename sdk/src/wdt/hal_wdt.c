#include "hal/wdt/hal_wdt.h"
#include "hal/chip.h"

#ifdef HAL_HAS_WDT

#  if defined(MCUSR)
#    define HAL_WDT_RESET_REG MCUSR
#  elif defined(MCUCSR)
#    define HAL_WDT_RESET_REG MCUCSR
#  else
#    error "hal_wdt: unsupported device"
#  endif

void hal_system_reset(void)
{
  cli();
  hal_wdt_enable(WDT_TIMEOUT_15MS);
  while (1);
}

#endif  // HAL_HAS_WDT