#ifndef HAL_MATH_H
#define HAL_MATH_H

#include <stdlib.h>

#define PI         3.1415926535897932384626433832795
#define HALF_PI    1.5707963267948966192313216916398
#define TWO_PI     6.283185307179586476925286766559
#define DEG_TO_RAD 0.017453292519943295769236907684886
#define RAD_TO_DEG 57.295779513082320876798154814105
#define EULER      2.718281828459045235360287471352

// undefine stdlib's abs if encountered
#ifdef abs
#  undef abs
#endif

#define min(a, b)                 ((a) < (b) ? (a) : (b))
#define max(a, b)                 ((a) > (b) ? (a) : (b))
#define abs(x)                    ((x) > 0 ? (x) : -(x))
#define constrain(amt, low, high) ((amt) < (low) ? (low) : ((amt) > (high) ? (high) : (amt)))
#define round(x)                  ((x) >= 0 ? (long) ((x) + 0.5) : (long) ((x) - 0.5))
#define radians(deg)              ((deg) * DEG_TO_RAD)
#define degrees(rad)              ((rad) * RAD_TO_DEG)
#define sq(x)                     ((x) * (x))

static inline void random_seed(unsigned long seed)
{
  if (seed != 0)
  {
    srandom(seed);
  }
}

// returns 0 .. b-1
static inline long random_below(long b)
{
  if (b <= 0)
  {
    return 0;
  }
  return random() % b;
}

// returns inferior .. superior-1 (span must fit in a long)
static inline long random_range(long inferior, long superior)
{
  if (inferior >= superior)
  {
    return inferior;
  }
  return inferior + random_below(superior - inferior);
}

static inline long map_range(long x, long in_min, long in_max, long out_min, long out_max)
{
  //   if (in_min == in_max)
  //   {
  //     return out_min;
  //   }
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

#endif /* HAL_MATH_H */