#include <avr/io.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include <avr/interrupt.h>

#include <hal/eeprom/eeprom.h>

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#define BIT(b) (1U << (b))
#define SERIAL_BAUDRATE 9600UL

static void configure_uart0(void)
{
    uint16_t baud_ubrr = (uint16_t)(((F_CPU + (4UL * SERIAL_BAUDRATE)) / (8UL * SERIAL_BAUDRATE)) - 1U);

    UCSR0A |= BIT(U2X0);
    UBRR0H = (uint8_t)(baud_ubrr >> 8);
    UBRR0L = (uint8_t)baud_ubrr;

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
        usart0_transmit((uint8_t)*str++);
    }
}

static void usart0_print_num(uint32_t num)
{
    char buf[11]; /* Maximum uint32_t (4294967295) = 10 digits + '\0' */
    utoa((unsigned int)num, buf, 10);
    usart0_print(buf);
}

#define serial_print(str) usart0_print((str))

#define serial_println(str)   \
    do                        \
    {                         \
        usart0_print((str));  \
        usart0_print("\r\n"); \
    } while (0)

#define serial_print_num(num) usart0_print_num((num))

#ifdef HAL_EEPROM_USE_CALLBACK
void call(void)
{
    serial_print("+");
}
#endif

int main(void)
{
    sei();
    configure_uart0();

    serial_println("EEPROM usage test using the SDK for Arduino Uno/Nano");

    serial_print("EEPROM memory size: ");
    serial_print_num(hal_eeprom_size());
    serial_print("\n");

#ifdef HAL_EEPROM_USE_CALLBACK
    hal_eeprom_attach_callback(call);
#endif

    uint16_t addr = 0x00;
    uint8_t read = 0;
    hal_eeprom_write_only_byte(0xAA, addr);
    hal_eeprom_read_byte(&read, addr);
    serial_print("Byte read from EEPROM NOT erasing the memory: ");
    serial_print_num(read);
    serial_print("\n");

    addr = 0x01;
    hal_eeprom_write_byte(0xBB, addr);
    hal_eeprom_read_byte(&read, addr);
    serial_print("Byte read from EEPROM memory: ");
    serial_print_num(read);
    serial_print("\n");

    addr = 0x00;
    hal_eeprom_erase_byte(addr);
    hal_eeprom_read_byte(&read, addr);
    serial_print("Byte read from EEPROM memory after erasing: ");
    serial_print_num(read);
    serial_print("\n");

    addr = 0x02;
    const char msg[] = "Hello";
    char recv[sizeof(msg)];
    hal_eeprom_write(msg, sizeof(msg), addr);
    hal_eeprom_read(recv, sizeof(recv), addr);
    serial_print("Buffer read from EEPROM: ");
    serial_print(recv);
    serial_print("\n");

    addr = 0x02;
    hal_eeprom_format();
    hal_eeprom_read_byte(&read, addr);
    serial_print("Reading EEPROM after formatting: ");
    serial_print_num(read);
    serial_print("\n");

#ifdef HAL_EEPROM_USE_CALLBACK
    hal_eeprom_detach_callback();
#endif

    while (1)
    {
        break;
    }

    return 0;
}