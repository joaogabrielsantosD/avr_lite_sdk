#ifndef HAL_MATH_H
#define HAL_MATH_H

#include <stdlib.h>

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