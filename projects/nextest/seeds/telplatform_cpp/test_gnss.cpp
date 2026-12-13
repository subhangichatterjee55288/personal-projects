/**
 * @file test_gnss.c
 * @brief Unit tests for GNSS functionality
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "telplatform.h"

#define TEST_PASS   0
#define TEST_FAIL   1

static int test_count = 0;
static int pass_count = 0;

#define TEST(name) \
    do { \
        printf("Running test: %s... ", #name); \
        test_count++; \
        if (name() == TEST_PASS) { \
            printf("PASS\n"); \
            pass_count++; \
        } else { \
            printf("FAIL\n"); \
        } \
    } while(0)

#define ASSERT_TRUE(cond) \
    do { if (!(cond)) return TEST_FAIL; } while(0)

#define ASSERT_EQ(a, b) \
    do { if ((a) != (b)) return TEST_FAIL; } while(0)

/*============================================================================
 * Test Cases
 *============================================================================*/

static int test_platform_init(void) {
    int result = telplatform_init(NULL);
    ASSERT_EQ(result, TELPLATFORM_OK);
    ASSERT_TRUE(telplatform_is_initialized());
    return TEST_PASS;
}

static int test_gnss_init(void) {
    telplatform_gnss_config_t config = {
        .update_rate_ms = 1000,
        .min_accuracy_m = 10.0f,
        .enable_gps = true,
        .enable_glonass = true,
        .enable_galileo = true,
        .enable_beidou = true
    };
    
    telplatform_result_t result = telplatform_gnss_init(&config);
    ASSERT_EQ(result, TELPLATFORM_OK);
    return TEST_PASS;
}

static int test_gnss_start_stop(void) {
    telplatform_result_t result;
    
    result = telplatform_gnss_start();
    ASSERT_EQ(result, TELPLATFORM_OK);
    ASSERT_TRUE(telplatform_gnss_is_running());
    
    result = telplatform_gnss_stop();
    ASSERT_EQ(result, TELPLATFORM_OK);
    ASSERT_TRUE(!telplatform_gnss_is_running());
    
    return TEST_PASS;
}

static int test_gnss_set_update_rate(void) {
    telplatform_result_t result = telplatform_gnss_set_update_rate(500);
    ASSERT_EQ(result, TELPLATFORM_OK);
    return TEST_PASS;
}

static int test_gnss_get_position_no_fix(void) {
    telplatform_location_t location;
    telplatform_result_t result = telplatform_gnss_get_position(&location);
    ASSERT_TRUE(result == TELPLATFORM_ERROR_NO_DATA || result == TELPLATFORM_OK);
    return TEST_PASS;
}

static int test_gnss_get_time(void) {
    /* Start GNSS first */
    telplatform_gnss_start();
    
    telplatform_gnss_time_t time;
    telplatform_result_t result = telplatform_gnss_get_time(&time);
    ASSERT_EQ(result, TELPLATFORM_OK);
    
    /* Verify time fields are populated */
    ASSERT_TRUE(time.utc_valid);
    ASSERT_TRUE(time.year >= 2020 && time.year <= 2100);
    ASSERT_TRUE(time.month >= 1 && time.month <= 12);
    ASSERT_TRUE(time.day >= 1 && time.day <= 31);
    ASSERT_TRUE(time.hour <= 23);
    ASSERT_TRUE(time.minute <= 59);
    ASSERT_TRUE(time.second <= 60);  /* Allow for leap second */
    
    printf("\n    UTC: %04d-%02d-%02d %02d:%02d:%02d.%03d\n",
           time.year, time.month, time.day,
           time.hour, time.minute, time.second, time.millisecond);
    printf("    GPS Week: %d, TOW: %d ms\n", time.gps_week, time.gps_tow_ms);
    printf("    Uncertainty: %ld ns\n", (long)time.uncertainty_ns);
    printf("    ");
    
    telplatform_gnss_stop();
    return TEST_PASS;
}

static int test_gnss_get_utc_time(void) {
    telplatform_gnss_start();
    
    telplatform_utc_time_t utc;
    telplatform_result_t result = telplatform_gnss_get_utc_time(&utc);
    ASSERT_EQ(result, TELPLATFORM_OK);
    
    ASSERT_TRUE(utc.valid);
    ASSERT_TRUE(utc.unix_time_s > 1577836800);  /* After 2020-01-01 */
    
    printf("\n    Unix Time: %ld.%09d\n", (long)utc.unix_time_s, utc.unix_time_ns);
    printf("    ");
    
    telplatform_gnss_stop();
    return TEST_PASS;
}

static int test_gnss_get_gps_time(void) {
    telplatform_gnss_start();
    
    uint16_t week;
    uint32_t tow_ms;
    telplatform_result_t result = telplatform_gnss_get_gps_time(&week, &tow_ms);
    ASSERT_EQ(result, TELPLATFORM_OK);
    
    /* GPS week should be reasonable (after Jan 2020 = ~2086) */
    ASSERT_TRUE(week > 2000);
    /* TOW should be within a week (0 to 604800000 ms) */
    ASSERT_TRUE(tow_ms < 604800000);
    
    printf("\n    GPS Week: %d, TOW: %d ms\n", week, tow_ms);
    printf("    ");
    
    telplatform_gnss_stop();
    return TEST_PASS;
}

static int test_gnss_get_leap_seconds(void) {
    int8_t leap_seconds;
    telplatform_result_t result = telplatform_gnss_get_leap_seconds(&leap_seconds);
    ASSERT_EQ(result, TELPLATFORM_OK);
    
    /* Current leap seconds should be 18 (as of 2024) */
    ASSERT_TRUE(leap_seconds >= 18 && leap_seconds <= 25);
    
    printf("\n    Leap seconds: %d\n", leap_seconds);
    printf("    ");
    
    return TEST_PASS;
}

static int test_gnss_time_conversion(void) {
    /* Test GPS to Unix conversion */
    uint16_t week = 2347;  /* Example GPS week */
    uint32_t tow_ms = 259200000;  /* Wednesday 00:00:00 */
    int64_t unix_time;
    
    telplatform_result_t result = telplatform_gnss_gps_to_unix(week, tow_ms, &unix_time);
    ASSERT_EQ(result, TELPLATFORM_OK);
    
    /* Convert back */
    uint16_t week_back;
    uint32_t tow_back;
    result = telplatform_gnss_unix_to_gps(unix_time, &week_back, &tow_back);
    ASSERT_EQ(result, TELPLATFORM_OK);
    
    ASSERT_EQ(week, week_back);
    /* TOW might differ slightly due to ms precision */
    ASSERT_TRUE((tow_ms / 1000) == (tow_back / 1000));
    
    printf("\n    GPS->Unix->GPS: Week %d -> %ld -> Week %d\n",
           week, (long)unix_time, week_back);
    printf("    ");
    
    return TEST_PASS;
}

static int test_gnss_deinit(void) {
    telplatform_result_t result = telplatform_gnss_deinit();
    ASSERT_EQ(result, TELPLATFORM_OK);
    return TEST_PASS;
}

static int test_platform_deinit(void) {
    int result = telplatform_deinit();
    ASSERT_EQ(result, TELPLATFORM_OK);
    ASSERT_TRUE(!telplatform_is_initialized());
    return TEST_PASS;
}

/*============================================================================
 * Main
 *============================================================================*/

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    
    printf("=== GNSS Unit Tests ===\n\n");
    
    TEST(test_platform_init);
    TEST(test_gnss_init);
    TEST(test_gnss_start_stop);
    TEST(test_gnss_set_update_rate);
    TEST(test_gnss_get_position_no_fix);
    
    /* GNSS Time Tests */
    TEST(test_gnss_get_time);
    TEST(test_gnss_get_utc_time);
    TEST(test_gnss_get_gps_time);
    TEST(test_gnss_get_leap_seconds);
    TEST(test_gnss_time_conversion);
    
    TEST(test_gnss_deinit);
    TEST(test_platform_deinit);
    
    printf("\n=== Results: %d/%d passed ===\n", pass_count, test_count);
    
    return (pass_count == test_count) ? 0 : 1;
}
