#include <avr/io.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <avr/interrupt.h>

#include <hal/eeprom/eeprom.h>

#ifndef F_CPU
#  define F_CPU 16000000UL
#endif

#define BIT(b)          (1U << (b))
#define SERIAL_BAUDRATE 9600UL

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

#ifdef HAL_EEPROM_USE_CALLBACK
void call(void)
{
  serial_print("+");
}
#endif

static void test_eeprom_only_write_byte()
{
  uint16_t addr = 0x00;
  uint8_t read = 0;
  hal_eeprom_write_only_byte(0xAA, addr);
  hal_eeprom_read_byte(&read, addr);
  TEST_CHECK(read == 0xAA);
}

static void test_eeprom_write_byte()
{
  uint16_t addr = 0x01;
  uint8_t read;
  hal_eeprom_write_byte(0xBB, addr);
  hal_eeprom_read_byte(&read, addr);
  TEST_CHECK(read == 0xBB);
}

static void test_eeprom_erase_byte()
{
  uint16_t addr = 0x00;
  uint8_t read;
  hal_eeprom_erase_byte(addr);
  hal_eeprom_read_byte(&read, addr);
  TEST_CHECK(read == 0xFF);
}

static void test_eeprom_write()
{
  uint16_t addr = 0x02;
  const char msg[] = "Hello";
  char recv[sizeof(msg)];
  hal_eeprom_write(msg, sizeof(msg), addr);
  hal_eeprom_read(recv, sizeof(recv), addr);
  TEST_CHECK(memcmp(msg, recv, sizeof(msg)) == 0);
}

static void test_eeprom_format()
{
  uint16_t addr = 0x02;
  uint8_t read;
  hal_eeprom_format();
  hal_eeprom_read_byte(&read, addr);
  TEST_CHECK(read == 0xFF);
}

int main(void)
{
  sei();
  configure_uart0();

  serial_println("\r\nEEPROM usage test using the SDK for Arduino Uno/Nano");

  serial_print("EEPROM memory size: ");
  serial_print_num(hal_eeprom_size());
  serial_print("\n");

#ifdef HAL_EEPROM_USE_CALLBACK
  hal_eeprom_attach_callback(call);
#endif

  test_eeprom_only_write_byte();
  test_eeprom_write_byte();
  test_eeprom_erase_byte();
  test_eeprom_write();
  test_eeprom_format();

#ifdef HAL_EEPROM_USE_CALLBACK
  hal_eeprom_detach_callback();
#endif

  serial_print("\r\n");
  while (1)
  {
    break;
  }

  return 0;
}