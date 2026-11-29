#ifndef BOARD_AVR_H
#define BOARD_AVR_H

#if defined(BOARD_UNO)
#  include "uno.h"
#elif defined(BOARD_NANO) || defined(BOARD_NANO_OLD) || defined(BOARD_PROMINI_5V) || defined(BOARD_PROMINI_3V3)
#  include "nano.h"
#elif defined(BOARD_CUSTOM)
/* chip mode: no board, no LED, no pin map */
#else
#  error "Board missing a file in sdk/boards/. See ./tools/configure.py list"
#endif

#endif  // BOARD_AVR_H