// NexTest v5.0 — Auto-generated
// Source: test_sms.c
// Generated: 2026-09-23 22:09:45
// Functions: 10 total | Exact:10 Pattern:0 LLM:0 Failed:0
// Time: 0s | ~8min saved
// ============================================================
#include "test_sms.c"


// ── printf                                   [ASIL=A cx=1 src=exact] [0.0s]
FUNCTION:printf


// ── test_platform_init                       [ASIL=unknown cx=1 src=exact] [0.0s]
static int test_platform_init(void) {
    int result = telplatform_init(NULL);
    ASSERT_EQ(result, TELPLATFORM_OK);
    return TEST_PASS;
}


// ── test_sms_init                            [ASIL=unknown cx=1 src=exact] [0.0s]
static int test_sms_init(void) {
    int result = telplatform_sms_init();
    ASSERT_EQ(result, TELPLATFORM_OK);
    return TEST_PASS;
}


// ── test_sms_send_text                       [ASIL=B cx=1 src=exact] [0.0s]
static int test_sms_send_text(void) {
    uint32_t message_id;
    int result = telplatform_sms_send_text("+15551234567", "Test message", &message_id);
    ASSERT_EQ(result, TELPLATFORM_OK);
    ASSERT_TRUE(message_id > 0);
    return TEST_PASS;
}


// ── test_sms_storage_info                    [ASIL=unknown cx=1 src=exact] [0.0s]
static int test_sms_storage_info(void) {
    telplatform_sms_storage_t storage;
    int result = telplatform_sms_get_storage_info(&storage);
    ASSERT_EQ(result, TELPLATFORM_OK);
    ASSERT_TRUE(storage.total_slots > 0);
    return TEST_PASS;
}


// ── test_sms_smsc                            [ASIL=unknown cx=1 src=exact] [0.0s]
static int test_sms_smsc(void) {
    int result = telplatform_sms_set_smsc("+15559876543");
    ASSERT_EQ(result, TELPLATFORM_OK);
    
    char smsc[32];
    result = telplatform_sms_get_smsc(smsc, sizeof(smsc));
    ASSERT_EQ(result, TELPLATFORM_OK);
    ASSERT_TRUE(strcmp(smsc, "+15559876543") == 0);
    
    return TEST_PASS;
}


// ── test_sms_delete_all                      [ASIL=unknown cx=1 src=exact] [0.0s]
static int test_sms_delete_all(void) {
    int result = telplatform_sms_delete_all(TELPLATFORM_SMS_STATUS_READ);
    ASSERT_EQ(result, TELPLATFORM_OK);
    return TEST_PASS;
}


// ── test_sms_deinit                          [ASIL=unknown cx=1 src=exact] [0.0s]
static int test_sms_deinit(void) {
    int result = telplatform_sms_deinit();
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
