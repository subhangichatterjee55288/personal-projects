/**
 * @file test_sms.c
 * @brief Unit tests for SMS functionality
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

static int test_sms_init(void) {
    int result = telplatform_sms_init();
    ASSERT_EQ(result, TELPLATFORM_OK);
    return TEST_PASS;
}

static int test_sms_send_text(void) {
    uint32_t message_id;
    int result = telplatform_sms_send_text("+15551234567", "Test message", &message_id);
    ASSERT_EQ(result, TELPLATFORM_OK);
    ASSERT_TRUE(message_id > 0);
    return TEST_PASS;
}

static int test_sms_storage_info(void) {
    telplatform_sms_storage_t storage;
    int result = telplatform_sms_get_storage_info(&storage);
    ASSERT_EQ(result, TELPLATFORM_OK);
    ASSERT_TRUE(storage.total_slots > 0);
    return TEST_PASS;
}

static int test_sms_smsc(void) {
    int result = telplatform_sms_set_smsc("+15559876543");
    ASSERT_EQ(result, TELPLATFORM_OK);
    
    char smsc[32];
    result = telplatform_sms_get_smsc(smsc, sizeof(smsc));
    ASSERT_EQ(result, TELPLATFORM_OK);
    ASSERT_TRUE(strcmp(smsc, "+15559876543") == 0);
    
    return TEST_PASS;
}

static int test_sms_delete_all(void) {
    int result = telplatform_sms_delete_all(TELPLATFORM_SMS_STATUS_READ);
    ASSERT_EQ(result, TELPLATFORM_OK);
    return TEST_PASS;
}

static int test_sms_deinit(void) {
    int result = telplatform_sms_deinit();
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
    
    printf("=== SMS Unit Tests ===\n\n");
    
    TEST(test_platform_init);
    TEST(test_sms_init);
    TEST(test_sms_send_text);
    TEST(test_sms_storage_info);
    TEST(test_sms_smsc);
    TEST(test_sms_delete_all);
    TEST(test_sms_deinit);
    TEST(test_platform_deinit);
    
    printf("\n=== Results: %d/%d passed ===\n", pass_count, test_count);
    
    return (pass_count == test_count) ? 0 : 1;
}
