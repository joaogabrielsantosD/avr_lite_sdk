# Guia da avr-libc: `<avr/io.h>`, Fusíveis, Lock Bits e Paridade

Guia da biblioteca original do AVR (**avr-libc**, usada com o **avr-gcc**), sem Arduino.
Os exemplos usam o **ATmega328P** a 16 MHz. Nomes de registradores, fusíveis e valores mudam de um chip para outro: confira sempre o datasheet.

## Sumário

1. [Instalação](#1-instalação)
2. [avr/io.h](#2-avrioh)
3. [Fusíveis](#3-fusíveis-avrfuseh)
4. [Lock bits](#4-lock-bits-avrlockh)
5. [Assinatura](#5-assinatura-avrsignatureh)
6. [Paridade](#6-paridade)
7. [Outras bibliotecas úteis](#7-outras-bibliotecas-úteis)
8. [Exemplo completo](#8-exemplo-completo)
9. [Compilar e gravar](#9-compilar-e-gravar)
10. [Cuidados](#10-cuidados)

---

## 1. Instalação

```bash
# Debian / Ubuntu
sudo apt install gcc-avr avr-libc binutils-avr avrdude

# Arch
sudo pacman -S avr-gcc avr-libc avr-binutils avrdude

# macOS (Homebrew)
brew tap osx-cross/avr
brew install avr-gcc avrdude
```

No Windows, use o toolchain AVR da Microchip (incluído no Microchip Studio) e o avrdude.

---

## 2. `avr/io.h`

```c
#include <avr/io.h>
```

É o cabeçalho principal. Conforme a opção `-mmcu=` do compilador, ele inclui as definições do chip escolhido: registradores, bits, vetores e tamanhos de memória. Ele também já inclui `<avr/fuse.h>` e `<avr/lock.h>`, portanto **não é preciso incluí-los manualmente**.

### Registradores de GPIO

| Registrador | Função |
|---|---|
| `DDRx` | Direção: `1` = saída, `0` = entrada |
| `PORTx` | Saída: nível alto/baixo. Entrada: `1` liga o pull-up |
| `PINx` | Leitura do pino. No ATmega328P, escrever `1` inverte a saída |

### Manipulação de bits

```c
DDRB  |=  _BV(DDB5);            // PB5 como saída
PORTB |=  _BV(PORTB5);          // nível alto
PORTB &= ~_BV(PORTB5);          // nível baixo
PORTB ^=  _BV(PORTB5);          // inverte

DDRD  &= ~_BV(DDD2);            // PD2 como entrada
PORTD |=  _BV(PORTD2);          // liga o pull-up

if (bit_is_clear(PIND, PIND2)) { /* botão pressionado (ligado ao GND) */ }
if (bit_is_set(PIND, PIND2))   { /* botão solto */ }

loop_until_bit_is_set(UCSR0A, UDRE0);   // espera o bit virar 1
```

`_BV(n)` equivale a `(1 << n)`.

---

## 3. Fusíveis (`avr/fuse.h`)

Fusíveis são bytes de configuração **fora do programa**: fonte de clock, brown-out, bootloader etc.

> **Lógica invertida:** bit `0` = **programado** (ativo); bit `1` = não programado.

Por isso as macros são combinadas com `&`, e não com `|`.

### Declaração no código

```c
#include <avr/io.h>

FUSES = {
    .low      = 0xFF,                          // cristal externo, partida lenta
    .high     = (FUSE_SPIEN & FUSE_BOOTRST),   // 0xDE
    .extended = (FUSE_BODLEVEL1)               // 0xFD: brown-out em 2,7 V
};
```

Esses são os valores usuais do Arduino Uno (com bootloader). **Sem bootloader**, use `.high = HFUSE_DEFAULT` (0xD9).

Os valores de fábrica são `LFUSE_DEFAULT`, `HFUSE_DEFAULT` e `EFUSE_DEFAULT`. A quantidade de campos depende do chip.

### Principais fusíveis do ATmega328P

| Byte | Macro | Efeito quando programado |
|---|---|---|
| low | `FUSE_CKDIV8` | Divide o clock por 8 (vem ativo de fábrica) |
| low | `FUSE_CKOUT` | Emite o clock no pino PB0 |
| low | `FUSE_SUT0`, `FUSE_SUT1` | Tempo de partida |
| low | `FUSE_CKSEL0` a `FUSE_CKSEL3` | Fonte de clock |
| high | `FUSE_RSTDISBL` | Transforma o RESET em I/O ⚠️ |
| high | `FUSE_DWEN` | Ativa o debugWIRE ⚠️ |
| high | `FUSE_SPIEN` | Permite gravação via ISP ⚠️ |
| high | `FUSE_WDTON` | Watchdog sempre ligado |
| high | `FUSE_EESAVE` | Preserva a EEPROM no chip erase |
| high | `FUSE_BOOTSZ0`, `FUSE_BOOTSZ1` | Tamanho da área de boot |
| high | `FUSE_BOOTRST` | Reset começa no bootloader |
| extended | `FUSE_BODLEVEL0` a `FUSE_BODLEVEL2` | Nível do brown-out |

### Importante

`FUSES` **não altera o chip quando o programa roda**. A macro só guarda os valores na seção `.fuse` do arquivo `.elf`. Quem grava os fusíveis é o programador (veja a [seção 9](#9-compilar-e-gravar)).

### Ler fusíveis em tempo de execução (`avr/boot.h`)

```c
#include <avr/boot.h>
#include <avr/interrupt.h>

uint8_t sreg = SREG;
cli();
uint8_t lfuse = boot_lock_fuse_bits_get(GET_LOW_FUSE_BITS);
uint8_t hfuse = boot_lock_fuse_bits_get(GET_HIGH_FUSE_BITS);
uint8_t efuse = boot_lock_fuse_bits_get(GET_EXTENDED_FUSE_BITS);
uint8_t lock  = boot_lock_fuse_bits_get(GET_LOCK_BITS);
SREG = sreg;
```

---

## 4. Lock bits (`avr/lock.h`)

Protegem a memória contra leitura e escrita. Também usam lógica invertida.

```c
#include <avr/io.h>

LOCKBITS = LOCKBITS_DEFAULT;   // 0xFF: sem proteção (seguro para testes)
```

Exemplo com proteção:

```c
LOCKBITS = (LB_MODE_3 & BLB0_MODE_1 & BLB1_MODE_1);
```

Use apenas **uma** declaração `LOCKBITS` no projeto.

### Proteção por programador externo

| Macro | Efeito |
|---|---|
| `LB_MODE_1` | Sem proteção |
| `LB_MODE_2` | Bloqueia nova gravação de Flash, EEPROM e fusíveis |
| `LB_MODE_3` | Como o modo 2, e também bloqueia a leitura/verificação |

### Proteção entre aplicação e bootloader

- `BLB0_MODE_1` a `BLB0_MODE_4`: restringem o acesso à **área de aplicação** (`SPM`/`LPM`).
- `BLB1_MODE_1` a `BLB1_MODE_4`: restringem o acesso à **área de boot**.
- O modo 1 não impõe restrição. Consulte no datasheet a tabela de cada modo.

> Para remover a proteção é preciso um **chip erase**, que apaga a Flash (e a EEPROM, se `EESAVE` não estiver programado).

---

## 5. Assinatura (`avr/signature.h`)

```c
#include <avr/io.h>
#include <avr/signature.h>
```

Grava no `.elf` (seção `.signature`) a identificação do chip para o qual o código foi compilado. No ATmega328P: `1E 95 0F`. Esse cabeçalho **não** é incluído por `avr/io.h`.

---

## 6. Paridade

Existem duas formas: por software e pelo hardware da USART.

### 6.1 Por software (`util/parity.h`)

Não é incluído por `avr/io.h`.

```c
#include <util/parity.h>

uint8_t p = parity_even_bit(dado);
```

Retorna `1` se `dado` tem uma quantidade **ímpar** de bits `1`, e `0` se tem quantidade par.

| `dado` | Bits em 1 | Bit para paridade par | Bit para paridade ímpar |
|---|---|---|---|
| `0x00` | 0 | 0 | 1 |
| `0x01` | 1 | 1 | 0 |
| `0x03` | 2 | 0 | 1 |
| `0x07` | 3 | 1 | 0 |

- Paridade par: `parity_even_bit(dado)`
- Paridade ímpar: `!parity_even_bit(dado)`

### 6.2 Por hardware (USART)

| `UPM01` | `UPM00` | Modo |
|---|---|---|
| 0 | 0 | Sem paridade |
| 1 | 0 | Par |
| 1 | 1 | Ímpar |

```c
// 8 bits de dados, paridade par, 1 stop bit (8E1)
UCSR0C = _BV(UPM01) | _BV(UCSZ01) | _BV(UCSZ00);
```

O erro de paridade aparece no bit `UPE0` de `UCSR0A`. **Leia o status antes de ler `UDR0`.**

A paridade detecta um número ímpar de bits trocados, mas não detecta dois bits trocados nem corrige erros. Para mais segurança, use CRC (`util/crc16.h`).

---

## 7. Outras bibliotecas úteis

| Cabeçalho | Uso | Exemplos |
|---|---|---|
| `<util/delay.h>` | Atrasos (defina `F_CPU` antes) | `_delay_ms()`, `_delay_us()` |
| `<avr/interrupt.h>` | Interrupções | `ISR()`, `sei()`, `cli()` |
| `<util/atomic.h>` | Blocos atômicos | `ATOMIC_BLOCK(ATOMIC_RESTORESTATE)` |
| `<avr/pgmspace.h>` | Dados na Flash | `PROGMEM`, `PSTR()`, `pgm_read_byte()` |
| `<avr/eeprom.h>` | EEPROM | `eeprom_read_byte()`, `eeprom_update_byte()` |
| `<avr/sleep.h>` | Modos de baixo consumo | `set_sleep_mode()`, `sleep_mode()` |
| `<avr/power.h>` | Energia e clock | `power_adc_disable()`, `clock_prescale_set()` |
| `<avr/wdt.h>` | Watchdog | `wdt_enable()`, `wdt_reset()`, `wdt_disable()` |
| `<util/setbaud.h>` | Cálculo do baud rate | `UBRRH_VALUE`, `UBRRL_VALUE`, `USE_2X` |
| `<util/crc16.h>` | CRC | `_crc16_update()`, `_crc8_ccitt_update()` |

---

## 8. Exemplo completo

Salve como `main.c`. O programa recebe um byte pela serial (9600 baud, 8E1):

- se houver erro de paridade ou de quadro, acende o LED em PB5;
- caso contrário, apaga o LED e devolve o byte, seguido de `0` ou `1` (o bit de paridade par calculado por software).

```c
#ifndef F_CPU
#define F_CPU 16000000UL
#endif
#define BAUD 9600

#include <avr/io.h>
#include <avr/signature.h>
#include <util/parity.h>
#include <util/setbaud.h>

FUSES = {
    .low      = 0xFF,
    .high     = (FUSE_SPIEN & FUSE_BOOTRST),
    .extended = (FUSE_BODLEVEL1)
};

LOCKBITS = LOCKBITS_DEFAULT;

static void uart_init(void)
{
    UBRR0H = UBRRH_VALUE;
    UBRR0L = UBRRL_VALUE;
#if USE_2X
    UCSR0A |= _BV(U2X0);
#else
    UCSR0A &= ~_BV(U2X0);
#endif
    UCSR0B = _BV(RXEN0) | _BV(TXEN0);
    UCSR0C = _BV(UPM01) | _BV(UCSZ01) | _BV(UCSZ00);   // 8E1
}

static void uart_putc(uint8_t c)
{
    loop_until_bit_is_set(UCSR0A, UDRE0);
    UDR0 = c;
}

int main(void)
{
    DDRB |= _BV(DDB5);
    uart_init();

    for (;;) {
        loop_until_bit_is_set(UCSR0A, RXC0);

        uint8_t status = UCSR0A;          // ler antes de UDR0
        uint8_t dado   = UDR0;

        if (status & (_BV(UPE0) | _BV(FE0))) {
            PORTB |= _BV(PORTB5);         // erro
            continue;
        }

        PORTB &= ~_BV(PORTB5);
        uart_putc(dado);
        uart_putc(parity_even_bit(dado) ? '1' : '0');
    }
}
```

No terminal serial do computador, configure **9600, 8 bits, paridade par (even), 1 stop bit**.

---

## 9. Compilar e gravar

```bash
# Compilar
avr-gcc -mmcu=atmega328p -DF_CPU=16000000UL -Os -Wall -o main.elf main.c

# Gerar o HEX só com o programa (sem fusíveis e lock bits)
avr-objcopy -O ihex -j .text -j .data main.elf main.hex

# Ver o tamanho
avr-size main.elf

# Ver o conteúdo das seções de configuração
avr-objdump -s -j .fuse -j .lock -j .signature main.elf
```

### Gravar com um programador ISP (USBasp)

```bash
# Programa
avrdude -c usbasp -p m328p -U flash:w:main.hex:i

# Fusíveis (confira antes!)
avrdude -c usbasp -p m328p \
  -U lfuse:w:0xFF:m -U hfuse:w:0xDE:m -U efuse:w:0xFD:m

# Ler os fusíveis atuais
avrdude -c usbasp -p m328p \
  -U lfuse:r:-:h -U hfuse:r:-:h -U efuse:r:-:h

# Lock bits (somente por último)
avrdude -c usbasp -p m328p -U lock:w:0xFF:m
```

Observações:

- A gravação por ISP apaga o chip e, com isso, um bootloader existente.
- `hfuse = 0xDE` faz o reset saltar para o bootloader. Se você não for gravar um, use `0xD9`.
- Alguns programas mostram o `efuse` 0xFD como `0x05`, pois só os 3 bits baixos são usados.

### Gravar um Arduino Uno pelo bootloader

```bash
avrdude -c arduino -p m328p -P /dev/ttyACM0 -b 115200 -U flash:w:main.hex:i
```

O bootloader serial não grava os fusíveis; para isso use ISP.

---

## 10. Cuidados

- ⚠️ `RSTDISBL` programado ou `SPIEN` desprogramado impedem a gravação ISP comum.
- ⚠️ `DWEN` programado desativa o ISP enquanto o debugWIRE estiver ativo.
- ⚠️ `CKSEL` errado (ex.: cristal externo sem cristal na placa) faz o chip parecer morto. Fornecer um clock externo em XTAL1 costuma recuperar o acesso.
- Recuperar um chip sem ISP pode exigir programação paralela de alta tensão.
- Use uma [calculadora de fusíveis](https://www.engbedded.com/fusecalc/) e compare com o datasheet.
- Teste tudo antes de aplicar lock bits.

## Referências

- [Documentação da avr-libc](https://avrdudes.github.io/avr-libc/avr-libc-user-manual/)
- [Documentação do avrdude](https://avrdudes.github.io/avrdude/)
- Datasheet do ATmega328P (Microchip)