/**
 * @file test_modem.c
 * @brief Unit tests for Modem functionality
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
    return TEST_PASS;
}

static int test_modem_init(void) {
    int result = telplatform_modem_init();
    ASSERT_EQ(result, TELPLATFORM_OK);
    return TEST_PASS;
}

static int test_modem_get_info(void) {
    telplatform_modem_info_t info;
    int result = telplatform_modem_get_info(&info);
    ASSERT_EQ(result, TELPLATFORM_OK);
    ASSERT_TRUE(strlen(info.imei) > 0);
    return TEST_PASS;
}

static int test_modem_get_sim_info(void) {
    telplatform_sim_info_t info;
    int result = telplatform_modem_get_sim_info(&info);
    ASSERT_EQ(result, TELPLATFORM_OK);
    return TEST_PASS;
}

static int test_modem_get_signal(void) {
    telplatform_signal_info_t signal;
    int result = telplatform_modem_get_signal(&signal);
    ASSERT_EQ(result, TELPLATFORM_OK);
    ASSERT_TRUE(signal.valid);
    return TEST_PASS;
}

static int test_modem_get_network_info(void) {
    telplatform_network_info_t info;
    int result = telplatform_modem_get_network_info(&info);
    ASSERT_EQ(result, TELPLATFORM_OK);
    return TEST_PASS;
}

static int test_modem_data_session(void) {
    telplatform_apn_config_t apn = {
        .apn = "internet",
        .username = "",
        .password = ""
    };
    
    int result = telplatform_modem_start_data(&apn);
    ASSERT_EQ(result, TELPLATFORM_OK);
    
    telplatform_data_session_t session;
    result = telplatform_modem_get_data_session(&session);
    ASSERT_EQ(result, TELPLATFORM_OK);
    ASSERT_EQ(session.state, TELPLATFORM_DATA_CONNECTED);
    
    result = telplatform_modem_stop_data();
    ASSERT_EQ(result, TELPLATFORM_OK);
    
    return TEST_PASS;
}

static int test_modem_send_at(void) {
    char response[256];
    int result = telplatform_modem_send_at("AT", response, sizeof(response), 1000);
    ASSERT_EQ(result, TELPLATFORM_OK);
    return TEST_PASS;
}

static int test_modem_deinit(void) {
    int result = telplatform_modem_deinit();
    ASSERT_EQ(result, TELPLATFORM_OK);
    return TEST_PASS;
}

static int test_platform_deinit(void) {
    int result = telplatform_deinit();
    ASSERT_EQ(result, TELPLATFORM_OK);
    return TEST_PASS;
}

/*============================================================================
 * Main
 *============================================================================*/

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    
    printf("=== Modem Unit Tests ===\n\n");
    
    TEST(test_platform_init);
    TEST(test_modem_init);
    TEST(test_modem_get_info);
    TEST(test_modem_get_sim_info);
    TEST(test_modem_get_signal);
    TEST(test_modem_get_network_info);
    TEST(test_modem_data_session);
    TEST(test_modem_send_at);
    TEST(test_modem_deinit);
    TEST(test_platform_deinit);
    
    printf("\n=== Results: %d/%d passed ===\n", pass_count, test_count);
    
    return (pass_count == test_count) ? 0 : 1;
}
