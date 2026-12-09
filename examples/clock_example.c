#include <hal/chip.h>
#include <util/delay.h>

int main()
{
  DDRB |= (1 << 5);

  /* Set the calibration value  */
  //   OSCILLATOR_SET_CALIBRATION(0x00);

  /* Set the next value of the current prescaler value */
  CLOCK_SYSTEM_PRESCALER_SET_FACTOR(CLOCK_SYSTEM_PRESCALER_GET() + 1);

  while (1)
  {
    PORTB ^= (1 << 5);
    _delay_ms(1000);
  }

  return 0;
}