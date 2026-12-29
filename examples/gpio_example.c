#include <avr/interrupt.h>
#include <stdint.h>
#include <stdlib.h>

#include <hal/hal_sdk.h>
#include <hal/interrupts/hal_interrupts.h>

/*
 * Arduino Uno R3 (ATmega328P) pin mapping:
 *   - Onboard LED : D13 (PB5)
 *   - Button INT0 : D2  (PD2 / EXT_INT0)  -> button to GND (active LOW)
 *   - Button INT1 : D3  (PD3 / EXT_INT1)  -> button to GND (active LOW)
 *   - Button PCINT: D8  (PB0 / HAL_PCINT0, Group 0) -> button to GND (active LOW)
 *
 * Set USE_EXTERNAL_PULLUPS to 1 if all buttons have external pull-up resistors
 * and you want to disable the MCU internal pull-ups globally via DISABLE_ALL_PULL_UPs.
 */
#define USE_EXTERNAL_PULLUPS 0
#define SERIAL_BAUDRATE      9600UL

#define LED_DDR  DDRB
#define LED_PORT PORTB
#define LED_BIT  PB5

#define INT0_DDR  DDRD
#define INT0_PORT PORTD
#define INT0_BIT  PD2

#define INT1_DDR  DDRD
#define INT1_PORT PORTD
#define INT1_BIT  PD3

#ifdef HAL_HAS_PIN_CHANGE_INTERRUPT
#  define PCINT_BTN_DDR  DDRB
#  define PCINT_BTN_PORT PORTB
#  define PCINT_BTN_PIN  PINB
#  define PCINT_BTN_BIT  PB0
#  define PCINT_BTN_SRC  HAL_PCINT0
#  define PCINT_BTN_GRP  INTERRUPT_GROUP_0
#endif

static volatile uint8_t int0_event = 0;
static volatile uint8_t int1_event = 0;
static uint8_t int0_enabled = 1;
static uint32_t int0_count = 0;

#ifdef HAL_HAS_PIN_CHANGE_INTERRUPT
static volatile uint8_t pcint0_event = 0;
static uint32_t pcint0_count = 0;
#endif

/* ---------- Minimal UART0 logging (9600 8N1) ---------- */
static void configure_uart0(void)
{
  uint16_t baud_ubrr = (uint16_t) (((F_CPU + (4UL * SERIAL_BAUDRATE)) / (8UL * SERIAL_BAUDRATE)) - 1U);

  UCSR0A |= _BV(U2X0);
  UBRR0H = (uint8_t) (baud_ubrr >> 8);
  UBRR0L = (uint8_t) baud_ubrr;

  UCSR0C = _BV(UCSZ01) | _BV(UCSZ00);
  UCSR0B = _BV(RXEN0) | _BV(TXEN0);
}

static void serial_write_byte(uint8_t data)
{
  while (!(UCSR0A & _BV(UDRE0)))
  {
    ;
  }
  UDR0 = data;
}

static void serial_print(const char *str)
{
  if (!str)
  {
    return;
  }

  while (*str)
  {
    serial_write_byte((uint8_t) *str++);
  }
}

static void serial_println(const char *str)
{
  serial_print(str);
  serial_print("\r\n");
}

static void serial_print_num(uint32_t num)
{
  char buf[11];
  ultoa(num, buf, 10);
  serial_print(buf);
}

/* ---------- Interrupt callbacks ---------- */
static void on_int0_button(void)
{
  int0_event = 1;
}

static void on_int1_button(void)
{
  int1_event = 1;
}

#ifdef HAL_HAS_PIN_CHANGE_INTERRUPT
static void on_pcint0_button(void)
{
  pcint0_event = 1;
}
#endif

static void gpio_setup(void)
{
  /* Onboard LED (D13 / PB5) as output, initially OFF */
  LED_DDR |= _BV(LED_BIT);
  LED_PORT &= ~_BV(LED_BIT);

  /* INT0 (D2 / PD2) and INT1 (D3 / PD3) as inputs */
  INT0_DDR &= ~_BV(INT0_BIT);
  INT1_DDR &= ~_BV(INT1_BIT);

#if !USE_EXTERNAL_PULLUPS
  INT0_PORT |= _BV(INT0_BIT);
  INT1_PORT |= _BV(INT1_BIT);
#endif

#ifdef HAL_HAS_PIN_CHANGE_INTERRUPT
  /* PCINT0 (D8 / PB0) as input */
  PCINT_BTN_DDR &= ~_BV(PCINT_BTN_BIT);
#  if !USE_EXTERNAL_PULLUPS
  PCINT_BTN_PORT |= _BV(PCINT_BTN_BIT);
#  endif
#endif
}

static void interrupts_setup(void)
{
  /* Clear pending flags before attaching external interrupts */
  hal_clear_external_interrupt_flag(EXT_INT0);
  hal_clear_external_interrupt_flag(EXT_INT1);

  /*
   * Attach external interrupts:
   *   - EXT_INT0 (D2): falling edge (button press)
   *   - EXT_INT1 (D3): any logical change (press or release)
   * Other available modes: EXT_INT_LOW_LEVEL, EXT_INT_RISING.
   */
  hal_attach_interrupt(EXT_INT0, EXT_INT_FALLING, on_int0_button);
  hal_attach_interrupt(EXT_INT1, EXT_INT_CHANGE, on_int1_button);

#ifdef HAL_HAS_PIN_CHANGE_INTERRUPT
  /* Clear group flag and attach pin change interrupt on D8 (PB0 / HAL_PCINT0) */
  hal_clear_pin_change_interrupt_flag(PCINT_BTN_GRP);
  hal_attach_pin_change_interrupt(PCINT_BTN_SRC, on_pcint0_button);
#endif
}

static void handle_int0_event(void)
{
  int0_count++;
  LED_PORT ^= _BV(LED_BIT);

  serial_print("[INT0/D2] LED toggled | count=");
  serial_print_num(int0_count);
  serial_print("\r\n");
}

static void handle_int1_event(void)
{
  /* Toggle INT0 attachment to demonstrate hal_detach_interrupt / hal_attach_interrupt */
  if (int0_enabled)
  {
    hal_detach_interrupt(EXT_INT0);
    int0_enabled = 0;
    serial_println("[INT1/D3] EXT_INT0 detached (polling EIFR flag while disabled)");
  }

  else
  {
    hal_clear_external_interrupt_flag(EXT_INT0);
    cli();
    int0_event = 0;
    sei();
    hal_attach_interrupt(EXT_INT0, EXT_INT_FALLING, on_int0_button);
    int0_enabled = 1;
    serial_println("[INT1/D3] EXT_INT0 re-attached (EXT_INT_FALLING)");
  }
}

#ifdef HAL_HAS_PIN_CHANGE_INTERRUPT
static void handle_pcint0_event(void)
{
  uint8_t state = (PCINT_BTN_PIN & _BV(PCINT_BTN_BIT)) ? 1U : 0U;
  pcint0_count++;

  serial_print("[PCINT0/D8] pin=");
  serial_print(state ? "HIGH" : "LOW");
  serial_print(" | count=");
  serial_print_num(pcint0_count);
  serial_print("\r\n");

  /*
   * After every 5 events, detach PCINT0 for 2 s and demonstrate the PCIFR flag macros.
   * Note: hal_detach_pin_change_interrupt() clears the pin bit in PCMSK0, so PCIF0 is
   * only set if it was already pending or if another PCMSK0 pin is still enabled.
   */
  if ((pcint0_count % 5U) == 0U)
  {
    hal_detach_pin_change_interrupt(PCINT_BTN_SRC);
    serial_println("[PCINT0/D8] Detached for 2 s");

    if (hal_get_pin_change_interrupt_flag(PCINT_BTN_GRP))
    {
      hal_clear_pin_change_interrupt_flag(PCINT_BTN_GRP);
      serial_println("[PCINT0/D8] Pending PCIF0 flag cleared");
    }

    delay(2000);

    cli();
    pcint0_event = 0;
    sei();
    hal_clear_pin_change_interrupt_flag(PCINT_BTN_GRP);
    hal_attach_pin_change_interrupt(PCINT_BTN_SRC, on_pcint0_button);
    serial_println("[PCINT0/D8] Re-attached");
  }
}
#endif

int main(void)
{
  configure_uart0();
  gpio_setup();
  interrupts_setup();

  sei();

  serial_println("\r\nAVR Lite SDK - HAL Interrupts Example (Arduino Uno R3)");
  serial_println("D2 (INT0)  : toggle LED on D13 (falling edge)");
  serial_println("D3 (INT1)  : detach/re-attach INT0 (any change)");
#ifdef HAL_HAS_PIN_CHANGE_INTERRUPT
  serial_println("D8 (PCINT0): pin change interrupt enabled (group 0)");
#else
  serial_println("PCINT disabled (enable HAL_EXT_INT_USE_PCMSK_ISR in menuconfig)");
#endif

  while (1)
  {
    if (int0_event)
    {
      cli();
      int0_event = 0;
      sei();
      handle_int0_event();
      delay(50); /* simple software debounce */
    }

    if (int1_event)
    {
      cli();
      int1_event = 0;
      sei();
      handle_int1_event();
      delay(50); /* simple software debounce */
    }

    /* While INT0 is detached (EIMSK cleared), EICRA is active so EIFR still latches INTF0 */
    if (!int0_enabled && hal_get_external_interrupt_flag(EXT_INT0))
    {
      hal_clear_external_interrupt_flag(EXT_INT0);
      serial_println("[INT0/D2] Pending INTF0 flag detected and cleared while detached");
    }

#ifdef HAL_HAS_PIN_CHANGE_INTERRUPT
    if (pcint0_event)
    {
      cli();
      pcint0_event = 0;
      sei();
      handle_pcint0_event();
      delay(50); /* simple software debounce */
    }
#endif
  }

  return 0;
}