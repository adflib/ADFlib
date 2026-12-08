#include <check.h>
#include <stdint.h>
#include <stdlib.h>

//#include "adflib.h"
#include "adf_util.h"

struct Case {
    struct DateTime dt;
    int32_t day, min, ticks;
};

static const struct Case cases[] = {
    /* epoch and time of day */
    { {  78,  1,  1,  0,  0,  0 },     0,    0,    0 },
    { {  78,  1,  1,  0,  0,  1 },     0,    0,   50 },
    { {  78,  1,  1,  0,  1,  0 },     0,    1,    0 },
    { {  78,  1,  1,  1,  0,  0 },     0,   60,    0 },
    { {  78,  1,  1, 23, 59, 59 },     0, 1439, 2950 },
    /* day, month and year boundaries */
    { {  78,  1,  2,  0,  0,  0 },     1,    0,    0 },
    { {  78,  2,  1,  0,  0,  0 },    31,    0,    0 },
    { {  78,  3,  1,  0,  0,  0 },    59,    0,    0 },
    { {  78, 12, 31,  0,  0,  0 },   364,    0,    0 },
    { {  79,  1,  1,  0,  0,  0 },   365,    0,    0 },
    /* first leap year after the epoch */
    { {  80,  2, 28,  0,  0,  0 },   788,    0,    0 },
    { {  80,  2, 29,  0,  0,  0 },   789,    0,    0 },
    { {  80,  3,  1,  0,  0,  0 },   790,    0,    0 },
    { {  80,  3, 31,  0,  0,  0 },   820,    0,    0 },
    { {  80,  4,  1,  0,  0,  0 },   821,    0,    0 },
    { {  81,  1,  1,  0,  0,  0 },  1096,    0,    0 },
    /* 2000 is leap (divisible by 400) */
    { { 100,  1,  1,  0,  0,  0 },  8035,    0,    0 },
    { { 100,  2, 29,  0,  0,  0 },  8094,    0,    0 },
    { { 100,  3,  1,  0,  0,  0 },  8095,    0,    0 },
    { { 100,  4,  1,  0,  0,  0 },  8126,    0,    0 },
    { { 101,  1,  1,  0,  0,  0 },  8401,    0,    0 },
    /* a recent date */
    { { 126, 12,  7, 18, 11,  0 }, 17872, 1091,    0 },
    /* 2100 is NOT leap */
    { { 200,  3,  1,  0,  0,  0 }, 44619,    0,    0 },
};

START_TEST( test_known_dates )
{
    const struct Case * const c = &cases[ _i ];
    int32_t day = -1, min = -1, ticks = -1;

    ck_assert_int_eq( adfTime2AmigaTime( c->dt, &day, &min, &ticks ), ADF_RC_OK );

    ck_assert_msg( day == c->day && min == c->min && ticks == c->ticks,
                   "%04d-%02d-%02d %02d:%02d:%02d: got %d/%d/%d, expected %d/%d/%d",
                   c->dt.year + 1900, c->dt.mon, c->dt.day,
                   c->dt.hour, c->dt.min, c->dt.sec,
                   (int) day, (int) min, (int) ticks,
                   (int) c->day, (int) c->min, (int) c->ticks );
}
END_TEST

/* Walk every date 1978..2400 with an independent day counter. */
START_TEST( test_every_day )
{
    int32_t expected = 0;

    for ( int y = 1978; y <= 2400; y++ ) {
        const int leap = ( y % 4 == 0 && y % 100 != 0 ) || y % 400 == 0;
        const int len[ 12 ] = { 31, leap ? 29 : 28, 31, 30, 31, 30,
                                31, 31, 30, 31, 30, 31 };
        for ( int m = 1; m <= 12; m++ ) {
            for ( int d = 1; d <= len[ m - 1 ]; d++, expected++ ) {
                struct DateTime dt = { y - 1900, m, d, 12, 0, 0 };
                int32_t day, min, ticks;

                adfTime2AmigaTime( dt, &day, &min, &ticks );

                ck_assert_msg( day == expected,
                               "first wrong date %04d-%02d-%02d: got %d, expected %d",
                               y, m, d, (int) day, (int) expected );
            }
        }
    }
}
END_TEST

/* Every second of a day must map to in-range, reversible values. */
START_TEST( test_every_second )
{
    for ( int s = 0; s < 86400; s++ ) {
        struct DateTime dt = { 90, 6, 15, s / 3600, s / 60 % 60, s % 60 };
        int32_t day, min, ticks;

        adfTime2AmigaTime( dt, &day, &min, &ticks );

        ck_assert_int_eq( min, s / 60 );
        ck_assert_int_eq( ticks, s % 60 * 50 );
    }
}
END_TEST

static const struct DateTime invalid[] = {
    {   77, 12, 31, 23, 59, 59 },   /* just before the epoch */
    {    0,  1,  1,  0,  0,  0 },
    { 8100,  1,  1,  0,  0,  0 },   /* year 10000 */
    {  100,  0,  1,  0,  0,  0 },   {  100, 13,  1,  0,  0,  0 },
    {  100,  1,  0,  0,  0,  0 },   {  100,  1, 32,  0,  0,  0 },
    {  100,  4, 31,  0,  0,  0 },
    {  126,  2, 29,  0,  0,  0 },   {  200,  2, 29,  0,  0,  0 },
    {  100,  1,  1, -1,  0,  0 },   {  100,  1,  1, 24,  0,  0 },
    {  100,  1,  1,  0, -1,  0 },   {  100,  1,  1,  0, 60,  0 },
    {  100,  1,  1,  0,  0, -1 },   {  100,  1,  1,  0,  0, 60 },
};

START_TEST( test_invalid_input )
{
    int32_t day = -1, min = -1, ticks = -1;

    ck_assert_int_eq( adfTime2AmigaTime( invalid[ _i ], &day, &min, &ticks ), ADF_RC_ERROR );
    ck_assert_int_eq( day, 0 );
    ck_assert_int_eq( min, 0 );
    ck_assert_int_eq( ticks, 0 );
}
END_TEST

int main( void )
{
    Suite * const suite = suite_create( "adfTime2AmigaTime" );
    TCase * const tc = tcase_create( "conversion" );

    tcase_add_loop_test( tc, test_known_dates, 0,
                         (int) ( sizeof cases / sizeof cases[ 0 ] ) );
    tcase_add_test( tc, test_every_day );
    tcase_add_test( tc, test_every_second );
    tcase_add_loop_test( tc, test_invalid_input, 0,
                         (int) ( sizeof invalid / sizeof invalid[ 0 ] ) );
    suite_add_tcase( suite, tc );

    SRunner * const runner = srunner_create( suite );
    srunner_run_all( runner, CK_NORMAL );
    const int failed = srunner_ntests_failed( runner );
    srunner_free( runner );

    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
