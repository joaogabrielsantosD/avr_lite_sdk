#include "hal/chip.h"
#include "hal/eeprom/eeprom.h"

#ifdef HAS_EEPROM

#include <avr/interrupt.h>

#ifdef HAL_EEPROM_USE_CALLBACK
volatile eeprom_callback hal_eeprom_cb = NULL;

ISR(EE_READY_vect)
{
    EECR &= ~(1 << EERIE);

    eeprom_callback cb = hal_eeprom_cb;
    if (cb)
        cb();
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
#endif /* HAL_EEPROM_USE_CALLBACK */

#endif /* HAS_EEPROM */