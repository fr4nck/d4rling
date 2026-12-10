/* SPDX-License-Identifier: GPL-3.0-or-later */
#if !defined(QT_TIMEBASE_NATIVE) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE 1
#endif

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef QT_TIMEBASE_NATIVE
static long double fake_clock=100.0L;

long double qt_timebase_test_clock(void)
{
    return fake_clock;
}

#include "../../src/frameworks/QuickTime/src/qt_timebase.c"
#else
#include <QuickTime/QuickTime.h>
#include <unistd.h>
#endif

static unsigned checks,failures;

#define CHECK(x) do { \
    ++checks; \
    if (!(x)) { \
        ++failures; \
        fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); \
    } \
} while (0)

static TimeRecord record(int64_t v,TimeScale scale,TimeBase tb)
{
    uint64_t bits=(uint64_t)v;
    TimeRecord r;
    r.value.lo=(uint32_t)bits;
    r.value.hi=(int32_t)(uint32_t)(bits>>32);
    r.scale=scale;
    r.base=tb;
    return r;
}

static int64_t tb_test_wide_value(const TimeRecord *r)
{
    return (int64_t)r->value.hi*4294967296LL
        +(uint32_t)r->value.lo;
}

static int64_t read_value(TimeBase tb,TimeScale scale)
{
    TimeRecord r=record(0,1,NULL);
    GetTimeBaseTime(tb,scale,&r);
    return tb_test_wide_value(&r);
}


#ifdef QT_TIMEBASE_NATIVE
/* Mathematical consistency check of the partial model, not an Apple oracle.
 * __int128 is a native-test-only alternative to the implementation's limbs. */
static int64_t tb_test_model_scale(int64_t v, int32_t from, int32_t to)
{
    __int128 product = (__int128)v * to;
    __int128 converted = product / from;
    if (to > from && product % from)
        ++converted;
    if (v < 0 && converted == 0)
        converted = -1;
    return (int64_t)converted;
}

/* Preserve the pre-existing requested-scale elapsed-time precision.
 * These four cases compare with the prior clock path, not an Apple oracle. */
static void check_elapsed_precision(void)
{
    long double saved_clock=fake_clock;
    for (int direction=-1; direction<=1; direction+=2) {
        for (int paused=0; paused<=1; ++paused) {
            fake_clock=0;
            TimeBase tb=NewTimeBase();
            CHECK(tb!=NULL);
            if (!tb) continue;
            TimeRecord r=record(0,600,NULL);
            SetTimeBaseTime(tb,&r);
            SetTimeBaseRate(tb,direction*65536);
            fake_clock=0.75L/1000000.0L;
            if (paused) SetTimeBaseRate(tb,0);
            CHECK(read_value(tb,2000000)==direction);
            DisposeTimeBase(tb);
        }
    }
    fake_clock=saved_clock;
}

/* Fixed black-box public-API observations: Mojave 10.14.6 (18G9323),
 * QT-APPLE-ORACLE-17 / TIMEBASE-EXPECTED.json, zero-based indices below.
 * Index 5068 intentionally keeps Apple's expectation. The archived candidate
 * differs by -1 there; do not turn this into an expected success or hide it.
 * These test-source changes have not been compiled or executed. */
static void check_saved_timebase_observations(TimeBase tb)
{
    static const struct {
        unsigned corpus_index;
        int64_t value;
        TimeScale from, to;
        int64_t apple;
    } cases[] = {
        {213, INT64_C(-1), 1000000, 0, INT64_C(-1)},
        {249, INT64_C(-1), 600, 0, INT64_C(-1665)},
        {250, INT64_C(-1), 600, 1, INT64_C(-1)},
        {258, INT64_C(-1), 7, 0, INT64_C(-142856)},
        {259, INT64_C(-1), 7, 1, INT64_C(-1)},
        {260, INT64_C(-1), 7, 1000, INT64_C(-142)},
        {265, INT64_C(-1), 7, 600, INT64_C(-85)},
        {330, INT64_C(0), 600, 0, INT64_C(0)},
        {750, INT64_C(29), 1, 0, INT64_C(29000000)},
        {4674, INT64_C(1), 7, 1, INT64_C(0)},
        {4542, INT64_C(4611686018427387904), 2147483647, 0, INT64_C(2147483649000000)},
        {5068, INT64_C(4611686018427387904), 2147483647, 1000001, INT64_C(2147485796483650)},
    };
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        TimeRecord r = record(cases[i].value, cases[i].from, NULL);
        SetTimeBaseTime(tb, &r);
        int64_t got = read_value(tb, cases[i].to);
        if (got != cases[i].apple)
            fprintf(stderr, "SAVED_APPLE index=%u actual=%lld expected=%lld\n",
                    cases[i].corpus_index, (long long)got, (long long)cases[i].apple);
        CHECK(got == cases[i].apple);
    }
}
#endif

static void advance(void)
{
#ifdef QT_TIMEBASE_NATIVE
    fake_clock+=0.25L;
#else
    CHECK(usleep(150000)==0);
#endif
}

int main(void)
{
    TimeBase a=NewTimeBase(),b=NewTimeBase();

    CHECK(a!=NULL);
    CHECK(b!=NULL);
    CHECK(a!=b);

    if (!a || !b) {
        if (a) DisposeTimeBase(a);
        if (b) DisposeTimeBase(b);
        return 1;
    }

    CHECK(GetTimeBaseRate(a)==0);
    CHECK(GetTimeBaseRate(b)==0);
    CHECK(GetTimeBaseTime(a,1000,NULL)==0);

    TimeRecord r=record(300,600,a);
    SetTimeBaseTime(a,&r);

    CHECK(read_value(a,1000)==500);
    CHECK(read_value(a,48000)==24000);
    CHECK(read_value(a,44100)==22050);
    CHECK(read_value(b,1000)==0);

    TimeRecord got=record(0,1,NULL);
    CHECK(GetTimeBaseTime(a,1000,&got)==500);
    CHECK(got.base==a);
    CHECK(got.scale==1000);
    CHECK(tb_test_wide_value(&got)==500);

    GetTimeBaseTime(a,0,&got);
    CHECK(got.scale>0);
    CHECK(got.base==a);

    r=record(-7,7,a);
    SetTimeBaseTime(a,&r);
    CHECK(read_value(a,600)==-600);

    r=record(INT64_C(4294967296),600,a);
    SetTimeBaseTime(a,&r);
    CHECK(read_value(a,600)==INT64_C(4294967296));

    r=record(INT64_MIN,1,a);
    SetTimeBaseTime(a,&r);
    CHECK(read_value(a,1)==INT64_MIN);
    CHECK(read_value(a,2)==INT64_MIN);

    r=record(INT64_MAX,1,a);
    SetTimeBaseTime(a,&r);
    CHECK(read_value(a,1)==INT64_MAX);
    CHECK(read_value(a,2)==INT64_MAX);

    r=record(1000,1000,a);
    SetTimeBaseTime(a,&r);

    /* A foreign coordinate system must not silently overwrite a. */
    TimeRecord foreign=record(123,1,b);
    SetTimeBaseTime(a,&foreign);
    CHECK(read_value(a,1000)==1000);

    SetTimeBaseRate(a,65536);
    CHECK(GetTimeBaseRate(a)==65536);
    advance();

    int64_t forward=read_value(a,1000);

#ifdef QT_TIMEBASE_NATIVE
    CHECK(forward==1250);
#else
    CHECK(forward>1000);
#endif

    SetTimeBaseRate(a,0);
    int64_t paused=read_value(a,1000);
    advance();
    CHECK(read_value(a,1000)==paused);

    SetTimeBaseRate(a,32768);
    advance();

#ifdef QT_TIMEBASE_NATIVE
    CHECK(read_value(a,1000)==paused+125);
#else
    CHECK(read_value(a,1000)>paused);
#endif

    SetTimeBaseRate(a,-65536);
    int64_t reverse_start=read_value(a,1000);
    advance();

#ifdef QT_TIMEBASE_NATIVE
    CHECK(read_value(a,1000)==reverse_start-250);
#else
    CHECK(read_value(a,1000)<reverse_start);
#endif

    SetTimeBaseRate(a,0);

    r=record(123456,48000,a);
    SetTimeBaseTime(a,&r);
    CHECK(read_value(a,48000)==123456);
    CHECK(GetTimeBaseRate(b)==0);
    CHECK(read_value(b,1000)==0);

#ifdef QT_TIMEBASE_NATIVE
    check_saved_timebase_observations(a);
    check_elapsed_precision();

    const int scales[]={1,7,600,1000,44100,48000};

    for (int i=0;i<6;i++) {
        for (int j=0;j<6;j++) {
            for (int v=-1000;v<=1000;v++) {
                r=record(v,scales[i],a);
                SetTimeBaseTime(a,&r);

                int64_t natural=tb_test_model_scale(v,scales[i],1000000);
                int64_t expected=tb_test_model_scale(natural,1000000,scales[j]);

                CHECK(read_value(a,scales[j])==expected);
            }
        }
    }

    for (int i=0;i<2048;i++) {
        TimeBase t=NewTimeBase();
        CHECK(t!=NULL);
        if (t) {
            CHECK(GetTimeBaseRate(t)==0);
            CHECK(read_value(t,600)==0);
            DisposeTimeBase(t);
        }
    }
#endif

    DisposeTimeBase(a);
    DisposeTimeBase(b);
    DisposeTimeBase(NULL);

    printf("QT_TIMEBASE checks=%u failures=%u\n",checks,failures);
    return failures ? 1 : 0;
}
