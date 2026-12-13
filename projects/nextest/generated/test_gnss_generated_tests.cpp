// NexTest v5.0 — Auto-generated
// Source: test_gnss.c
// Generated: 2026-09-23 21:57:50
// Functions: 14 total | Exact:14 Pattern:0 LLM:0 Failed:0
// Time: 0s | ~11min saved
// ============================================================
#include "test_gnss.c"


// ── printf                                   [ASIL=A cx=1 src=exact] [0.0s]
FUNCTION:printf


// ── test_platform_init                       [ASIL=unknown cx=1 src=exact] [0.0s]
static int test_platform_init(void) {
    int result = telplatform_init(NULL);
    ASSERT_EQ(result, TELPLATFORM_OK);
    return TEST_PASS;
}


// ── test_gnss_init                           [ASIL=unknown cx=1 src=exact] [0.0s]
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


// ── test_gnss_start_stop                     [ASIL=unknown cx=1 src=exact] [0.0s]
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


// ── test_gnss_set_update_rate                [ASIL=unknown cx=1 src=exact] [0.0s]
static int test_gnss_set_update_rate(void) {
    telplatform_result_t result = telplatform_gnss_set_update_rate(500);
    ASSERT_EQ(result, TELPLATFORM_OK);
    return TEST_PASS;
}


// ── test_gnss_get_position_no_fix            [ASIL=unknown cx=2 src=exact] [0.0s]
static int test_gnss_get_position_no_fix(void) {
    telplatform_location_t location;
    telplatform_result_t result = telplatform_gnss_get_position(&location);
    ASSERT_TRUE(result == TELPLATFORM_ERROR_NO_DATA || result == TELPLATFORM_OK);
    return TEST_PASS;
}


// ── test_gnss_get_time                       [ASIL=unknown cx=4 src=exact] [0.0s]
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


// ── test_gnss_get_utc_time                   [ASIL=unknown cx=1 src=exact] [0.0s]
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


// ── test_gnss_get_gps_time                   [ASIL=unknown cx=1 src=exact] [0.0s]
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


// ── test_gnss_get_leap_seconds               [ASIL=unknown cx=2 src=exact] [0.0s]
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


// ── test_gnss_time_conversion                [ASIL=unknown cx=1 src=exact] [0.0s]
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


// ── test_gnss_deinit                         [ASIL=unknown cx=1 src=exact] [0.0s]
static int test_gnss_deinit(void) {
    telplatform_result_t result = telplatform_gnss_deinit();
    ASSERT_EQ(result, TELPLATFORM_OK);
    return TEST_PASS;
}


// ── test_platform_deinit                     [ASIL=unknown cx=1 src=exact] [0.0s]
static int test_platform_deinit(void) {
    int result = telplatform_deinit();
    ASSERT_EQ(result, TELPLATFORM_OK);
    return TEST_PASS;
}

/*============================================================================
 * Main
 *============================================================================*/


// ── main                                     [ASIL=unknown cx=2 src=exact] [0.0s]
FUNCTION:main
