/* SPDX-License-Identifier: GPL-3.0-or-later */

/*
 * Standalone Movie Toolbox time bases.
 *
 * Independent time bases only: no master clocks, dependent time bases,
 * callbacks, movie ownership or start/stop constraints yet.
 * Like the existing Movie Toolbox, this implementation is non-reentrant.
 */

#if !defined(__LP64__) || defined(QT_TIMEBASE_NATIVE)

#include <stdint.h>
#include <stdlib.h>
#include <limits.h>
#include "qt_time_math.h"
#include "qt_timebase_apple_math.h"

#ifdef QT_TIMEBASE_NATIVE
typedef int32_t TimeValue;
typedef int32_t TimeScale;
typedef int32_t Fixed;
typedef void *TimeBase;
typedef struct {
    struct { uint32_t lo; int32_t hi; } value;
    TimeScale scale;
    TimeBase base;
} TimeRecord;

extern long double qt_timebase_test_clock(void);
#else
#include <QuickTime/QuickTime.h>
#include <mach/mach_time.h>

_Static_assert(sizeof(TimeRecord)==16,"i386 TimeRecord ABI");
_Static_assert(__builtin_offsetof(TimeRecord,value.lo)==0,"wide lo");
_Static_assert(__builtin_offsetof(TimeRecord,value.hi)==4,"wide hi");
_Static_assert(__builtin_offsetof(TimeRecord,scale)==8,"scale");
_Static_assert(__builtin_offsetof(TimeRecord,base)==12,"base");
_Static_assert(sizeof(Fixed)==4,"Fixed ABI");
#endif

struct qt_timebase {
    struct qt_timebase *next;
    int64_t value;
    TimeScale scale;
    Fixed rate;
    long double offset;
    long double epoch;
};

static struct qt_timebase *timebases;
enum {
    QT_TB_NATURAL_SCALE = QT_APPLE_NATURAL_SCALE,
    QT_TB_INPUT_DEFAULT_SCALE = 600
};

static struct qt_timebase **tb_slot(TimeBase tb)
{
    struct qt_timebase **slot=&timebases;
    while (*slot && (TimeBase)*slot!=tb)
        slot=&(*slot)->next;
    return slot;
}

static struct qt_timebase *tb_lookup(TimeBase tb)
{
    if (!tb) return NULL;
    return *tb_slot(tb);
}

static int tb_clock(long double *now)
{
#ifdef QT_TIMEBASE_NATIVE
    *now=qt_timebase_test_clock();
    return 1;
#else
    mach_timebase_info_data_t info;
    if (mach_timebase_info(&info)!=0 || !info.denom)
        return 0;

    *now=(long double)mach_absolute_time()
        *(long double)info.numer
        /(long double)info.denom/1000000000.0L;
    return 1;
#endif
}

static int64_t tb_read_wide(const TimeRecord *r)
{
    return (int64_t)r->value.hi*4294967296LL
        +(uint32_t)r->value.lo;
}

static void tb_write_wide(TimeRecord *r,int64_t value)
{
    uint64_t bits=(uint64_t)value;
    r->value.lo=(uint32_t)bits;
    r->value.hi=(int32_t)(uint32_t)(bits>>32);
}

/* Legacy fallback only when the natural-scale conversion overflows.
 * This boundary policy is retained, not claimed to match Apple.
 */
static int64_t tb_rescale(int64_t v,TimeScale from,TimeScale to)
{
    int64_t q=v/from;
    int64_t r=v%from;
    int64_t part=r*(int64_t)to/from;

    if (q>INT64_MAX/to) return INT64_MAX;
    if (q<INT64_MIN/to) return INT64_MIN;

    q*=to;

    if (part>0 && q>INT64_MAX-part) return INT64_MAX;
    if (part<0 && q<INT64_MIN-part) return INT64_MIN;

    return q+part;
}

static long double tb_elapsed(struct qt_timebase *p,long double now)
{
    long double elapsed=now-p->epoch;
    if (elapsed<0) elapsed=0;

    return elapsed*((long double)p->rate/65536.0L);
}

static long double tb_offset(struct qt_timebase *p)
{
    long double now;
    if (!p->rate || !tb_clock(&now))
        return p->offset;

    return p->offset+tb_elapsed(p,now);
}

static int64_t tb_current(struct qt_timebase *p,TimeScale scale)
{
    long double offset=tb_offset(p);

    if (!p->rate && offset == 0) {
        int64_t microseconds, converted;
        if (qt_time_convert(p->value, p->scale, QT_TB_NATURAL_SCALE,
                            &microseconds) &&
            qt_time_convert(microseconds, QT_TB_NATURAL_SCALE, scale,
                            &converted))
            return converted;
    }

    /* Running or previously advanced clocks retain the prior path.
     * For stationary values outside the shared representable domain, keep
     * the existing saturation/truncation fallback, not an Apple model. */

    if (offset==0)
        return tb_rescale(p->value,p->scale,scale);

    long double ticks=
        ((long double)p->value/(long double)p->scale+offset)
        *(long double)scale;

    if (ticks>=9223372036854775808.0L) return INT64_MAX;
    if (ticks<=-9223372036854775808.0L) return INT64_MIN;

    return (int64_t)ticks;
}

TimeBase NewTimeBase(void)
{
    struct qt_timebase *p=calloc(1,sizeof(*p));
    if (!p) return NULL;

    p->scale=QT_TB_INPUT_DEFAULT_SCALE;
    p->next=timebases;
    timebases=p;

    return (TimeBase)p;
}


/* Movie-owned time bases are borrowed public handles.
 * Their lifetime is managed by MovieStorage, not by callers. */
struct qt_movie_owned_node {
    TimeBase base;
    struct qt_movie_owned_node *next;
};

static struct qt_movie_owned_node *qt_movie_owned;

void DisposeTimeBase(TimeBase tb)
{
    for (struct qt_movie_owned_node *n = qt_movie_owned; n; n = n->next)
        if (n->base == tb) return;

    if (!tb) return;

    struct qt_timebase **slot=tb_slot(tb);
    struct qt_timebase *p=*slot;

    if (!p) return;

    *slot=p->next;
    free(p);
}

__attribute__((visibility("hidden")))
TimeBase qt_movie_timebase_new(void)
{
    struct qt_movie_owned_node *node =
        calloc(1, sizeof(*node));

    if (!node)
        return NULL;

    node->base = NewTimeBase();

    if (!node->base) {
        free(node);
        return NULL;
    }

    node->next = qt_movie_owned;
    qt_movie_owned = node;

    return node->base;
}

__attribute__((visibility("hidden")))
void qt_movie_timebase_dispose(TimeBase base)
{
    struct qt_movie_owned_node **slot = &qt_movie_owned;

    while (*slot && (*slot)->base != base)
        slot = &(*slot)->next;

    if (!*slot)
        return;

    struct qt_movie_owned_node *node = *slot;
    *slot = node->next;

    free(node);
    DisposeTimeBase(base);
}


Fixed GetTimeBaseRate(TimeBase tb)
{
    struct qt_timebase *p=tb_lookup(tb);
    return p ? p->rate : 0;
}

void SetTimeBaseRate(TimeBase tb,Fixed rate)
{
    struct qt_timebase *p=tb_lookup(tb);
    long double now;

    if (!p || p->rate==rate || !tb_clock(&now))
        return;

    if (p->rate)
        p->offset+=tb_elapsed(p,now);

    p->epoch=now;
    p->rate=rate;
}

void SetTimeBaseTime(TimeBase tb,const TimeRecord *tr)
{
    struct qt_timebase *p=tb_lookup(tb);
    long double now=0;

    if (!p || !tr || tr->scale<0)
        return;

    /* Cross-time-base conversion requires ConvertTime. */
    if (tr->base && tr->base!=tb)
        return;

    if (p->rate && !tb_clock(&now))
        return;

    p->value=tb_read_wide(tr);
    p->scale=tr->scale ? tr->scale : QT_TB_INPUT_DEFAULT_SCALE;
    p->offset=0;
    p->epoch=now;
}

TimeValue GetTimeBaseTime(TimeBase tb,TimeScale scale,TimeRecord *tr)
{
    struct qt_timebase *p=tb_lookup(tb);

    if (!p || scale<0)
        return 0;

    if (!scale)
        scale=QT_TB_NATURAL_SCALE;

    int64_t value=tb_current(p,scale);

    if (tr) {
        tb_write_wide(tr,value);
        tr->scale=scale;
        tr->base=tb;
    }

    return (TimeValue)qt_apple_timevalue_return(value);
}

#endif
