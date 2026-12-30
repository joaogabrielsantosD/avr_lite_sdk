#ifndef HAL_GPIO_PINS_H
#define HAL_GPIO_PINS_H

#include "hal_gpio.h"
#include <avr/io.h>

#ifdef PA0
#  define GPIO_PA0 GPIO(A, 0)
#endif

#ifdef PA1
#  define GPIO_PA1 GPIO(A, 1)
#endif

#ifdef PA2
#  define GPIO_PA2 GPIO(A, 2)
#endif

#ifdef PA3
#  define GPIO_PA3 GPIO(A, 3)
#endif

#ifdef PA4
#  define GPIO_PA4 GPIO(A, 4)
#endif

#ifdef PA5
#  define GPIO_PA5 GPIO(A, 5)
#endif

#ifdef PA6
#  define GPIO_PA6 GPIO(A, 6)
#endif

#ifdef PA7
#  define GPIO_PA7 GPIO(A, 7)
#endif

#ifdef PB0
#  define GPIO_PB0 GPIO(B, 0)
#endif

#ifdef PB1
#  define GPIO_PB1 GPIO(B, 1)
#endif

#ifdef PB2
#  define GPIO_PB2 GPIO(B, 2)
#endif

#ifdef PB3
#  define GPIO_PB3 GPIO(B, 3)
#endif

#ifdef PB4
#  define GPIO_PB4 GPIO(B, 4)
#endif

#ifdef PB5
#  define GPIO_PB5 GPIO(B, 5)
#endif

#ifdef PB6
#  define GPIO_PB6 GPIO(B, 6)
#endif

#ifdef PB7
#  define GPIO_PB7 GPIO(B, 7)
#endif

#ifdef PC0
#  define GPIO_PC0 GPIO(C, 0)
#endif

#ifdef PC1
#  define GPIO_PC1 GPIO(C, 1)
#endif

#ifdef PC2
#  define GPIO_PC2 GPIO(C, 2)
#endif

#ifdef PC3
#  define GPIO_PC3 GPIO(C, 3)
#endif

#ifdef PC4
#  define GPIO_PC4 GPIO(C, 4)
#endif

#ifdef PC5
#  define GPIO_PC5 GPIO(C, 5)
#endif

#ifdef PC6
#  define GPIO_PC6 GPIO(C, 6)
#endif

#ifdef PC7
#  define GPIO_PC7 GPIO(C, 7)
#endif

#ifdef PD0
#  define GPIO_PD0 GPIO(D, 0)
#endif

#ifdef PD1
#  define GPIO_PD1 GPIO(D, 1)
#endif

#ifdef PD2
#  define GPIO_PD2 GPIO(D, 2)
#endif

#ifdef PD3
#  define GPIO_PD3 GPIO(D, 3)
#endif

#ifdef PD4
#  define GPIO_PD4 GPIO(D, 4)
#endif

#ifdef PD5
#  define GPIO_PD5 GPIO(D, 5)
#endif

#ifdef PD6
#  define GPIO_PD6 GPIO(D, 6)
#endif

#ifdef PD7
#  define GPIO_PD7 GPIO(D, 7)
#endif

#ifdef PE0
#  define GPIO_PE0 GPIO(E, 0)
#endif

#ifdef PE1
#  define GPIO_PE1 GPIO(E, 1)
#endif

#ifdef PE2
#  define GPIO_PE2 GPIO(E, 2)
#endif

#ifdef PE3
#  define GPIO_PE3 GPIO(E, 3)
#endif

#ifdef PE4
#  define GPIO_PE4 GPIO(E, 4)
#endif

#ifdef PE5
#  define GPIO_PE5 GPIO(E, 5)
#endif

#ifdef PE6
#  define GPIO_PE6 GPIO(E, 6)
#endif

#ifdef PE7
#  define GPIO_PE7 GPIO(E, 7)
#endif

#ifdef PF0
#  define GPIO_PF0 GPIO(F, 0)
#endif

#ifdef PF1
#  define GPIO_PF1 GPIO(F, 1)
#endif

#ifdef PF2
#  define GPIO_PF2 GPIO(F, 2)
#endif

#ifdef PF3
#  define GPIO_PF3 GPIO(F, 3)
#endif

#ifdef PF4
#  define GPIO_PF4 GPIO(F, 4)
#endif

#ifdef PF5
#  define GPIO_PF5 GPIO(F, 5)
#endif

#ifdef PF6
#  define GPIO_PF6 GPIO(F, 6)
#endif

#ifdef PF7
#  define GPIO_PF7 GPIO(F, 7)
#endif

#ifdef PG0
#  define GPIO_PG0 GPIO(G, 0)
#endif

#ifdef PG1
#  define GPIO_PG1 GPIO(G, 1)
#endif

#ifdef PG2
#  define GPIO_PG2 GPIO(G, 2)
#endif

#ifdef PG3
#  define GPIO_PG3 GPIO(G, 3)
#endif

#ifdef PG4
#  define GPIO_PG4 GPIO(G, 4)
#endif

#ifdef PG5
#  define GPIO_PG5 GPIO(G, 5)
#endif

#ifdef PG6
#  define GPIO_PG6 GPIO(G, 6)
#endif

#ifdef PG7
#  define GPIO_PG7 GPIO(G, 7)
#endif

#ifdef PH0
#  define GPIO_PH0 GPIO(H, 0)
#endif

#ifdef PH1
#  define GPIO_PH1 GPIO(H, 1)
#endif

#ifdef PH2
#  define GPIO_PH2 GPIO(H, 2)
#endif

#ifdef PH3
#  define GPIO_PH3 GPIO(H, 3)
#endif

#ifdef PH4
#  define GPIO_PH4 GPIO(H, 4)
#endif

#ifdef PH5
#  define GPIO_PH5 GPIO(H, 5)
#endif

#ifdef PH6
#  define GPIO_PH6 GPIO(H, 6)
#endif

#ifdef PH7
#  define GPIO_PH7 GPIO(H, 7)
#endif

#ifdef PI0
#  define GPIO_PI0 GPIO(I, 0)
#endif

#ifdef PI1
#  define GPIO_PI1 GPIO(I, 1)
#endif

#ifdef PI2
#  define GPIO_PI2 GPIO(I, 2)
#endif

#ifdef PI3
#  define GPIO_PI3 GPIO(I, 3)
#endif

#ifdef PI4
#  define GPIO_PI4 GPIO(I, 4)
#endif

#ifdef PI5
#  define GPIO_PI5 GPIO(I, 5)
#endif

#ifdef PI6
#  define GPIO_PI6 GPIO(I, 6)
#endif

#ifdef PI7
#  define GPIO_PI7 GPIO(I, 7)
#endif

#ifdef PJ0
#  define GPIO_PJ0 GPIO(J, 0)
#endif

#ifdef PJ1
#  define GPIO_PJ1 GPIO(J, 1)
#endif

#ifdef PJ2
#  define GPIO_PJ2 GPIO(J, 2)
#endif

#ifdef PJ3
#  define GPIO_PJ3 GPIO(J, 3)
#endif

#ifdef PJ4
#  define GPIO_PJ4 GPIO(J, 4)
#endif

#ifdef PJ5
#  define GPIO_PJ5 GPIO(J, 5)
#endif

#ifdef PJ6
#  define GPIO_PJ6 GPIO(J, 6)
#endif

#ifdef PJ7
#  define GPIO_PJ7 GPIO(J, 7)
#endif

#ifdef PK0
#  define GPIO_PK0 GPIO(K, 0)
#endif

#ifdef PK1
#  define GPIO_PK1 GPIO(K, 1)
#endif

#ifdef PK2
#  define GPIO_PK2 GPIO(K, 2)
#endif

#ifdef PK3
#  define GPIO_PK3 GPIO(K, 3)
#endif

#ifdef PK4
#  define GPIO_PK4 GPIO(K, 4)
#endif

#ifdef PK5
#  define GPIO_PK5 GPIO(K, 5)
#endif

#ifdef PK6
#  define GPIO_PK6 GPIO(K, 6)
#endif

#ifdef PK7
#  define GPIO_PK7 GPIO(K, 7)
#endif

#ifdef PL0
#  define GPIO_PL0 GPIO(L, 0)
#endif

#ifdef PL1
#  define GPIO_PL1 GPIO(L, 1)
#endif

#ifdef PL2
#  define GPIO_PL2 GPIO(L, 2)
#endif

#ifdef PL3
#  define GPIO_PL3 GPIO(L, 3)
#endif

#ifdef PL4
#  define GPIO_PL4 GPIO(L, 4)
#endif

#ifdef PL5
#  define GPIO_PL5 GPIO(L, 5)
#endif

#ifdef PL6
#  define GPIO_PL6 GPIO(L, 6)
#endif

#ifdef PL7
#  define GPIO_PL7 GPIO(L, 7)
#endif

#endif /* HAL_GPIO_PINS_H */