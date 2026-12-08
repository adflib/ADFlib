#include <check.h>
#include <stdbool.h>
#include <stdlib.h>

/* Replace with your project's header. */
bool adfIsLeap( const int y );

struct Case { int year; bool leap; };

static const struct Case cases[] = {
    /* not divisible by 4 */
    { 1978, false }, { 1979, false }, { 1981, false }, { 2026, false },
    /* divisible by 4, not by 100 */
    { 1980, true  }, { 1996, true  }, { 2024, true  }, { 2096, true  },
    /* divisible by 100, not by 400 */
    { 1900, false }, { 2100, false }, { 2200, false }, { 2300, false },
    /* divisible by 400 */
    { 1600, true  }, { 2000, true  }, { 2400, true  },
};

START_TEST( test_known_years )
{
    const struct Case * const c = &cases[ _i ];

    ck_assert_msg( adfIsLeap( c->year ) == c->leap,
                   "year %d: expected %s", c->year, c->leap ? "leap" : "not leap" );
}
END_TEST

/* The Gregorian calendar repeats every 400 years, with 97 leap years. */
START_TEST( test_400_year_cycle )
{
    int count = 0;

    for ( int y = 1978; y < 2378; y++ ) {
        count += adfIsLeap( y );
        ck_assert_msg( adfIsLeap( y ) == adfIsLeap( y + 400 ),
                       "year %d differs from %d", y, y + 400 );
    }
    ck_assert_int_eq( count, 97 );
}
END_TEST

int main( void )
{
    Suite * const suite = suite_create( "adfIsLeap" );
    TCase * const tc = tcase_create( "leap years" );

    tcase_add_loop_test( tc, test_known_years, 0,
                         (int) ( sizeof cases / sizeof cases[ 0 ] ) );
    tcase_add_test( tc, test_400_year_cycle );
    suite_add_tcase( suite, tc );

    SRunner * const runner = srunner_create( suite );
    srunner_run_all( runner, CK_NORMAL );
    const int failed = srunner_ntests_failed( runner );
    srunner_free( runner );

    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
