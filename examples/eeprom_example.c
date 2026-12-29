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


typedef struct
{
  uint16_t value;
  uint32_t timestamp;
} data_t;

#define STRUCT_SIZE sizeof(data_t)
#define WRITE_ADDR  0x00
#define UPDATE_ADDR 0x0A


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
  ultoa(num, buf, 10);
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

static void test_eeprom_read(data_t *d, uint16_t addr)
{
  hal_eeprom_read(d, STRUCT_SIZE, addr);
}

static void test_eeprom_write(data_t *d)
{
  uint16_t addr = WRITE_ADDR;
  hal_eeprom_write(d, STRUCT_SIZE, addr);

  data_t p;
  test_eeprom_read(&p, addr);

  TEST_CHECK(memcmp(&p, d, STRUCT_SIZE) == 0);
}

static void test_eeprom_update(data_t *d)
{
  uint16_t addr = UPDATE_ADDR;
  hal_eeprom_update(d, STRUCT_SIZE, addr);

  data_t p;
  test_eeprom_read(&p, addr);

  TEST_CHECK(memcmp(&p, d, STRUCT_SIZE) == 0);
}

int main(void)
{
  sei();
  configure_uart0();

  serial_println("\r\nEEPROM usage test using the SDK");

  serial_print("EEPROM memory size: ");
  serial_print_num(hal_eeprom_size());
  serial_print("\n");

#ifdef HAL_EEPROM_USE_CALLBACK
  serial_println("Callback config");
  hal_eeprom_attach_callback(call);
#endif

  data_t t = {.value = 1600, .timestamp = 123456789};

  test_eeprom_write(&t);
  test_eeprom_update(&t);

#ifdef HAL_EEPROM_USE_CALLBACK
  serial_println("Callback detach");
  hal_eeprom_detach_callback();
#endif

  serial_print("\r\n");

  data_t read_value;
  hal_eeprom_read(&read_value, STRUCT_SIZE, WRITE_ADDR);

  serial_print("value:\t");
  serial_print_num(read_value.value);
  serial_print("\r\n");
  serial_print("timestamp:\t");
  serial_print_num(read_value.timestamp);

  while (1)
  {
    break;
  }

  return 0;
}