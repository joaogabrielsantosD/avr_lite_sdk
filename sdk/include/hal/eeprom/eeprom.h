#ifndef HAL_EEPROM_H
#define HAL_EEPROM_H

#include <avr/io.h>
#include <stdint.h>

#ifdef CONFIG_HAL_EEPROM_USE_CALLBACK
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
 * @brief Writes a block of data to EEPROM.
 *
 * @param[in] data  Source buffer.
 * @param[in] len   Number of bytes to write.
 * @param[in] addr  Starting EEPROM address.
 * @return Status code (1 on success).
 */
uint8_t hal_eeprom_write(const void *data, uint16_t len, uint16_t addr);

/**
 * @brief Writes a byte to EEPROM only if it differs from the stored value.
 *
 * @param[in] data  Source buffer.
 * @param[in] len   Number of bytes to write
 * @param[in] addr  Starting EEPROM address.
 * @return Status code (1 on success).
 */
uint8_t hal_eeprom_update(const void *data, uint16_t len, uint16_t addr);

/**
 * @brief Reads a block of data from EEPROM.
 *
 * @param[out] dst   Destination buffer.
 * @param[in]  len   Number of bytes to read.
 * @param[in]  addr  Starting EEPROM address.
 * @return Status code (1 on success).
 */
uint8_t hal_eeprom_read(void *dst, uint16_t len, uint16_t addr);

/**
 * @brief Returns the total EEPROM size of the target device.
 *
 * @return EEPROM size in bytes.
 */
static inline uint16_t hal_eeprom_size(void)
{
  return (uint16_t) E2END + 1U;
}

#endif  // HAL_EEPROM_H