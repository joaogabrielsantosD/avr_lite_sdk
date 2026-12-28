#include <avr/io.h>
#include <stdlib.h>
#include <util/delay.h>

#include "hal/hal_common.h"

#ifndef F_CPU
#  define F_CPU 16000000UL
#endif

#define BIT(b)          (1U << (b))
#define SERIAL_BAUDRATE 9600UL

#define LED_BIT PB5 /* pino 13 */


static void configure_uart0(void)
{
  uint16_t baud_ubrr = (uint16_t) (((F_CPU + (4UL * SERIAL_BAUDRATE)) / (8UL * SERIAL_BAUDRATE)) - 1U);

  UCSR0A |= BIT(U2X0);
  UBRR0H = (uint8_t) (baud_ubrr >> 8);
  UBRR0L = (uint8_t) baud_ubrr;

  /* No parity, 1 stop bit, 8 data bits */
  UCSR0C = BIT(UCSZ01) | BIT(UCSZ00);

  /* Enables TX and RX (enable RXCIE0 only when creating ISR(USART_RX_vect)) */
  UCSR0B = BIT(RXEN0) | BIT(TXEN0);
}

static void usart0_transmit(uint8_t data)
{
  while (!(UCSR0A & BIT(UDRE0)))
  {
    ;
  }
  UDR0 = data;
}

static void usart0_print(const char *str)
{
  if (!str)
  {
    return;
  }

  while (*str)
  {
    usart0_transmit((uint8_t) *str++);
  }

  while (!(UCSR0A & BIT(UDRE0)))
  {
    ;
  }
}

static void usart0_print_num(uint32_t num)
{
  char buf[11]; /* Maximum uint32_t (4294967295) = 10 digits + '\0' */
  utoa((unsigned int) num, buf, 10);
  usart0_print(buf);
}

#define serial_print(str) usart0_print((str))

#define serial_println(str) \
  do                        \
  {                         \
    usart0_print((str));    \
    usart0_print("\r\n");   \
  } while (0)

#define serial_print_num(num) usart0_print_num((num))

#define TEST_CHECK(cond)                              \
  do                                                  \
  {                                                   \
    serial_print(__func__);                           \
    serial_print(":");                                \
    serial_print_num(__LINE__);                       \
    serial_println((cond) ? "\tPASSED" : "\tFAILED"); \
  } while (0)

static void print_counter(uint8_t value)
{
  serial_print("Counter: ");
  if (value >= 10)
  {
    usart0_transmit('0' + value / 10);
  }
  usart0_transmit('0' + value % 10);
  serial_print("\r\n");
}

int main(void)
{
  MCUSR &= ~BIT(WDRF); /* clear watchdog reset flag after a WDT reset */
  hal_wdt_disable();

  sei();
  configure_uart0();
  serial_println("\r\nWDT lib test");

  uint8_t counter = 0;

  for (;;)
  {
    hal_wdt_enable(WDT_TIMEOUT_1S);

    for (counter = 0; counter < 25; counter++)
    {
      delay(500);  // 500ms delay
      print_counter(counter);
      hal_wdt_feed();
    }

    hal_wdt_disable();

    serial_println("\r\nprogram will be reset!");
    delay(5);
    system_reset();
  }
}