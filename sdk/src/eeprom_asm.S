#include "hal/chip.h"

#ifdef HAS_EEPROM

#include <avr/io.h>

.section .text.eeprom_internal, "ax", @progbits

.L_wait_ready:
    sbic _SFR_IO_ADDR(EECR), EEPE
    rjmp .L_wait_ready
    ret

.L_check_addr:
    ldi r18, lo8(E2END)
    ldi r19, hi8(E2END)
    cp  r18, r30
    cpc r19, r31
    ret

.L_read_raw:
    rcall .L_wait_ready
#ifdef EEARH
    out _SFR_IO_ADDR(EEARH), r31
#endif
    out _SFR_IO_ADDR(EEARL), r30
    sbi _SFR_IO_ADDR(EECR), EERE
    in r18, _SFR_IO_ADDR(EEDR)
    ret

.L_program_raw:
    rcall .L_wait_ready
#ifdef EEARH
    out  _SFR_IO_ADDR(EEARH), r31
#endif
    out  _SFR_IO_ADDR(EEARL), r30
    out  _SFR_IO_ADDR(EEDR), r24

    in   r18, _SFR_IO_ADDR(SREG)
    cli

    in   r19, _SFR_IO_ADDR(EECR)
    andi r19, lo8(~((1 << EEPM1) | (1 << EEPM0)))
    andi r20, lo8((1 << EEPM1) | (1 << EEPM0))
    or   r19, r20
    out  _SFR_IO_ADDR(EECR), r19

    sbi  _SFR_IO_ADDR(EECR), EEMPE
    sbi  _SFR_IO_ADDR(EECR), EEPE

#ifdef HAL_EEPROM_USE_CALLBACK
    lds  r19, hal_eeprom_cb
    lds  r21, hal_eeprom_cb + 1
    or   r19, r21
    breq 1f
    sbi  _SFR_IO_ADDR(EECR), EERIE
1:
#endif

    out  _SFR_IO_ADDR(SREG), r18
    ret

.L_prep_block:
    movw r26, r24               /* X = ptr */
    movw r30, r20               /* Z = addr */
    sbiw r26, 0                 /* ptr == NULL? */
    breq .L_block_err
    rcall .L_check_addr         /* C = 1 if addr > E2END; r19:r18 = E2END */
    brcs 1f
    sub  r18, r30               /* r19:r18 = E2END - addr */
    sbc  r19, r31
    subi r18, lo8(-1)           /* r19:r18 = (E2END - addr) + 1 */
    sbci r19, hi8(-1)
    cp   r18, r22               /* C = 1 if capacity < len */
    cpc  r19, r23
1:
    ret
.L_block_err:
    sec
    ret

.section .text.hal_eeprom_program_byte, "ax", @progbits
.global hal_eeprom_program_byte
hal_eeprom_program_byte:
    movw r30, r22
    rcall .L_check_addr
    brcs 1f
    rcall .L_program_raw
    ldi  r24, 1
    ret
1:
    clr  r24
    ret

.section .text.hal_eeprom_read_byte, "ax", @progbits
.global hal_eeprom_read_byte
hal_eeprom_read_byte:
    movw r26, r24               /* X = value */
    sbiw r26, 0                 /* value == NULL? */
    breq 1f
    movw r30, r22               /* Z = addr */
    rcall .L_check_addr
    brcs 1f
    rcall .L_read_raw
    st   X, r18
    ldi  r24, 1
    ret
1:
    clr  r24
    ret

.section .text.hal_eeprom_update_byte, "ax", @progbits
.global hal_eeprom_update_byte
hal_eeprom_update_byte:
    movw r30, r22
    rcall .L_check_addr
    brcs 2f
    rcall .L_read_raw
    cp   r18, r24               /* already written with the same value? */
    breq 1f
    clr  r20                    /* EEPM_ERASE_WRITE (0) */
    rcall .L_program_raw
1:
    ldi  r24, 1
    ret
2:
    clr  r24
    ret

.section .text.hal_eeprom_read, "ax", @progbits
.global hal_eeprom_read
hal_eeprom_read:
    rcall .L_prep_block
    brcs 2f
    rjmp 1f
0:
    rcall .L_read_raw
    st   X+, r18
    adiw r30, 1
1:
    subi r22, 1
    sbci r23, 0
    brcc 0b
    ldi  r24, 1
    ret
2:
    clr  r24
    ret

.section .text.hal_eeprom_write, "ax", @progbits
.global hal_eeprom_write
hal_eeprom_write:
    rcall .L_prep_block
    brcs 3f
    clr  r20                    /* EEPM_ERASE_WRITE (0) */
    rjmp 2f
0:
    ld   r24, X+
    rcall .L_read_raw
    cp   r18, r24
    breq 1f
    rcall .L_program_raw
1:
    adiw r30, 1
2:
    subi r22, 1
    sbci r23, 0
    brcc 0b
    ldi  r24, 1
    ret
3:
    clr  r24
    ret

.section .text.hal_eeprom_format, "ax", @progbits
.global hal_eeprom_format
hal_eeprom_format:
    ldi  r30, lo8(E2END + 1)
    ldi  r31, hi8(E2END + 1)
    ldi  r24, 0xFF
    ldi  r20, (1 << EEPM0)      /* EEPM_ERASE_ONLY */
0:
    sbiw r30, 1
    rcall .L_read_raw
    cpi  r18, 0xFF
    breq 1f
    rcall .L_program_raw
1:
    sbiw r30, 0
    brne 0b
    rjmp .L_wait_ready          /* tail-call: waits for completion and returns */

#endif /* HAS_EEPROM */