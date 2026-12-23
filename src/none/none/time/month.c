#include <stdint.h>

#include <dangling/time/cal.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>

#define LDG_TIME_MONTH_LEAP_STEP 4
#define LDG_TIME_MONTH_CENTURY_STEP 100
#define LDG_TIME_MONTH_ERA_YEARS 400
#define LDG_TIME_MONTH_FEBRUARY 2
#define LDG_TIME_MONTH_SHORT_DAYS 30
#define LDG_TIME_MONTH_LONG_DAYS 31
#define LDG_TIME_MONTH_FEBRUARY_DAYS 28
#define LDG_TIME_MONTH_FEBRUARY_LEAP_DAYS 29
#define LDG_TIME_MONTH_LONG_MASK 0x15AAU
#define LDG_TIME_MONTH_STEP 1

uint8_t ldg_time_leap_year_is(uint32_t year)
{
    if ((year % LDG_TIME_MONTH_LEAP_STEP) != 0) { return LDG_TRUTH_FALSE; }

    if ((year % LDG_TIME_MONTH_CENTURY_STEP) != 0) { return LDG_TRUTH_TRUE; }

    if ((year % LDG_TIME_MONTH_ERA_YEARS) != 0) { return LDG_TRUTH_FALSE; }

    return LDG_TRUTH_TRUE;
}

uint32_t ldg_time_month_day_cunt_get(uint32_t year, uint8_t month, uint8_t *out)
{
    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    if (LDG_UNLIKELY(month < LDG_TIME_MONTH_JANUARY || month > LDG_TIME_MONTH_DECEMBER)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (month == LDG_TIME_MONTH_FEBRUARY)
    {
        *out = (ldg_time_leap_year_is(year) == LDG_TRUTH_TRUE) ? LDG_TIME_MONTH_FEBRUARY_LEAP_DAYS : LDG_TIME_MONTH_FEBRUARY_DAYS;

        return LDG_ERR_AOK;
    }

    if ((LDG_TIME_MONTH_LONG_MASK >> month) & LDG_TIME_MONTH_STEP) { *out = LDG_TIME_MONTH_LONG_DAYS; }
    else { *out = LDG_TIME_MONTH_SHORT_DAYS; }

    return LDG_ERR_AOK;
}
