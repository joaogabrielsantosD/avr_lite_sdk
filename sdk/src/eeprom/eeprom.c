#include "hal/eeprom/eeprom.h"
#include "hal/chip.h"

#ifdef HAS_EEPROM

#  include <avr/eeprom.h>
#  include <avr/interrupt.h>

#  ifdef CONFIG_HAL_EEPROM_USE_CALLBACK
volatile eeprom_callback hal_eeprom_cb = NULL;

ISR(EE_READY_vect)
{
  EECR &= ~(1 << EERIE);

  eeprom_callback cb = hal_eeprom_cb;
  if (cb)
  {
    cb();
  }
}

void hal_eeprom_attach_callback(eeprom_callback cb)
{
  uint8_t sreg = SREG;
  cli();
  hal_eeprom_cb = cb;
  SREG = sreg;
}

void hal_eeprom_detach_callback(void)
{
  uint8_t sreg = SREG;
  cli();
  EECR &= ~(1 << EERIE);
  hal_eeprom_cb = NULL;
  SREG = sreg;
}
#  endif /* CONFIG_HAL_EEPROM_USE_CALLBACK */

uint8_t hal_eeprom_write(const void *data, uint16_t len, uint16_t addr)
{
  uint16_t size = hal_eeprom_size();

  if (data == NULL || len > size || addr > size - len)
  {
    return 0;
  }

  eeprom_write_block(data, (void *) addr, len);
  return 1;
}

uint8_t hal_eeprom_update(const void *data, uint16_t len, uint16_t addr)
{
  uint16_t size = hal_eeprom_size();

  if (data == NULL || len > size || addr > size - len)
  {
    return 0;
  }

  eeprom_update_block(data, (void *) addr, len);
  return 1;
}

uint8_t hal_eeprom_read(void *dst, uint16_t len, uint16_t addr)
{
  uint16_t size = hal_eeprom_size();

  if (dst == NULL || len > size || addr > size - len)
  {
    return 0;
  }

  eeprom_read_block(dst, (const void *) addr, len);
  return 1;
}

#endif /* HAS_EEPROM */