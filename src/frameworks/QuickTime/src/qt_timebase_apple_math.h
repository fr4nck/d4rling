/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef QT_TIMEBASE_APPLE_MATH_H
#define QT_TIMEBASE_APPLE_MATH_H
#include <stdint.h>
#define QT_APPLE_NATURAL_SCALE INT32_C(1000000)

/* Only the TimeValue return convention remains here. Scale arithmetic is
 * shared in qt_time_math.h. Evidence: saved Mojave public-API observations. */
static inline int32_t qt_apple_timevalue_return(
    int64_t value
)
{
    /*
     * Preserve the signed low word when the high word
     * is zero or -1. Otherwise saturate.
     */

    if (value > INT64_C(4294967295))
        return INT32_MAX;

    if (value < -INT64_C(4294967296))
        return INT32_MIN;

    const uint32_t low = (uint32_t)(uint64_t)value;

    if (low <= (uint32_t)INT32_MAX)
        return (int32_t)low;

    return -INT32_C(1) -
        (int32_t)(UINT32_MAX - low);
}

#endif