#ifndef HAL_EEPROM
#define HAL_EEPROM

#include <avr/io.h>
#include <stddef.h>
#include <stdint.h>

#ifndef EEMEM
/** \def EEMEM
    \ingroup avr_eeprom
    Attribute expression causing a variable to be allocated within the
    .eeprom section.	*/
#  define EEMEM __attribute__((section(".eeprom")))
#endif

#define EEPM_ERASE_WRITE (0)           // EEPROM programming mode: erase and write in a single operation.
#define EEPM_WRITE_ONLY  (1 << EEPM1)  // EEPROM programming mode: write only, without erasing.
#define EEPM_ERASE_ONLY  (1 << EEPM0)  // EEPROM programming mode: erase only.

#ifdef HAL_EEPROM_USE_CALLBACK
/**
 * @brief Callback type invoked by the EEPROM HAL (e.g., on operation completion).
 */
typedef void (*eeprom_callback)(void);

/**
 * @brief Registers a callback for EEPROM events.
 *
 * @param[in] cb  Callback function to attach.
 */
void hal_eeprom_attach_callback(eeprom_callback cb);

/**
 * @brief Removes the currently registered EEPROM callback.
 */
void hal_eeprom_detach_callback(void);
#endif

/**
 * @brief Programs a single EEPROM byte using the given mode.
 *
 * @param[in] value  Byte value to program.
 * @param[in] addr   EEPROM address.
 * @param[in] mode   Programming mode (@ref EEPM_ERASE_WRITE, @ref EEPM_WRITE_ONLY or @ref EEPM_ERASE_ONLY).
 * @return Status code (1 on success).
 */
uint8_t hal_eeprom_program_byte(uint8_t value, uint16_t addr, uint8_t mode);

/**
 * @brief Writes a byte to EEPROM only if it differs from the stored value.
 *
 * @param[in] value  Byte value to write.
 * @param[in] addr   EEPROM address.
 * @return Status code (1 on success).
 */
uint8_t hal_eeprom_update_byte(uint8_t value, uint16_t addr);

/**
 * @brief Reads a single byte from EEPROM.
 *
 * @param[out] value  Set to the byte read.
 * @param[in]  addr   EEPROM address.
 * @return Status code (1 on success).
 */
uint8_t hal_eeprom_read_byte(uint8_t *value, uint16_t addr);

/**
 * @brief Writes a block of data to EEPROM.
 *
 * @param[in] data  Source buffer.
 * @param[in] len   Number of bytes to write.
 * @param[in] addr  Starting EEPROM address.
 * @return Status code (1 on success).
 */
uint8_t hal_eeprom_write(const void *data, size_t len, uint16_t addr);

/**
 * @brief Reads a block of data from EEPROM.
 *
 * @param[out] dst   Destination buffer.
 * @param[in]  len   Number of bytes to read.
 * @param[in]  addr  Starting EEPROM address.
 * @return Status code (1 on success).
 */
uint8_t hal_eeprom_read(void *dst, size_t len, uint16_t addr);

/**
 * @brief Formats the EEPROM (erases its contents).
 */
void hal_eeprom_format(void);

/**
 * @def hal_eeprom_write_byte
 * @brief Erases and writes a byte (@ref EEPM_ERASE_WRITE mode).
 */
#define hal_eeprom_write_byte(value, addr) hal_eeprom_program_byte((value), (addr), EEPM_ERASE_WRITE)

/**
 * @def hal_eeprom_write_only_byte
 * @brief Writes a byte without erasing first (@ref EEPM_WRITE_ONLY mode).
 */
#define hal_eeprom_write_only_byte(value, addr) hal_eeprom_program_byte((value), (addr), EEPM_WRITE_ONLY)

/**
 * @def hal_eeprom_erase_byte
 * @brief Erases a byte by programming 0xFF (@ref EEPM_ERASE_ONLY mode).
 */
#define hal_eeprom_erase_byte(addr) hal_eeprom_program_byte(0xFF, (addr), EEPM_ERASE_ONLY)

/**
 * @brief Returns the total EEPROM size of the target device.
 *
 * @return EEPROM size in bytes.
 */
static inline uint16_t hal_eeprom_size(void)
{
  return (uint16_t) E2END + 1U;
}

#endif  // HAL_EEPROM