// NexTest v5.0 — Auto-generated
// Source: test_fwupdate.c
// Generated: 2026-09-23 22:10:39
// Functions: 14 total | Exact:14 Pattern:0 LLM:0 Failed:0
// Time: 0s | ~11min saved
// ============================================================
#include "test_fwupdate.c"


// ── on_state_change                          [ASIL=unknown cx=1 src=exact] [0.0s]
static void on_state_change(void)
{
    /* Helper function recovered from seed corpus */
}


// ── on_progress                              [ASIL=unknown cx=2 src=exact] [0.0s]
static void on_progress(void)
{
    /* Helper function recovered from seed corpus */
}


// ── test_manager_init                        [ASIL=unknown cx=1 src=exact] [0.0s]
static int test_manager_init(void) {
    TEST_BEGIN("Manager Initialization");
    
    telplatform_init(NULL);
    
    fwupdate_manager_config_t config;
    fwupdate_manager_config_init_default(&config);
    
    hal_error_t err = fwupdate_manager_init(&config);
    ASSERT_EQ(err, HAL_OK, "Manager init");
    
    fwupdate_state_t state = fwupdate_manager_get_state();
    ASSERT_EQ(state, FWUPDATE_STATE_IDLE, "Initial state should be IDLE");
    
    err = fwupdate_manager_deinit();
    ASSERT_EQ(err, HAL_OK, "Manager deinit");
    
    telplatform_deinit();
    
    TEST_PASS();
    return 0;
}


// ── test_slot_info                           [ASIL=unknown cx=4 src=exact] [0.0s]
static int test_slot_info(void) {
    TEST_BEGIN("Slot Information");
    
    telplatform_init(NULL);
    fwupdate_manager_init(NULL);
    
    fwupdate_slot_t active_slot;
    hal_error_t err = fwupdate_manager_get_active_slot(&active_slot);
    ASSERT_EQ(err, HAL_OK, "Get active slot");
    
    printf("  Active slot: %s\n", fwupdate_slot_to_string(active_slot));
    
    /* Get info for both slots */
    for (int s = 0; s <= 1; s++) {
        fwupdate_slot_info_t info;
        err = fwupdate_manager_get_slot_info((fwupdate_slot_t)s, &info);
        ASSERT_EQ(err, HAL_OK, "Get slot info");
        
        printf("\n  Slot %s:\n", fwupdate_slot_to_string(info.slot));
        printf("    Version: %s\n", info.version);
        printf("    Build Date: %s\n", info.build_date);
        printf("    State: %d\n", info.state);
        printf("    Boot Count: %u\n", info.boot_count);
        printf("    Is Active: %s\n", info.is_active ? "Yes" : "No");
        printf("    Is Marked Good: %s\n", info.is_marked_good ? "Yes" : "No");
    }
    
    fwupdate_manager_deinit();
    telplatform_deinit();
    
    TEST_PASS();
    return 0;
}


// ── test_boot_status                         [ASIL=unknown cx=4 src=exact] [0.0s]
static int test_boot_status(void) {
    TEST_BEGIN("Boot Status");
    
    telplatform_init(NULL);
    fwupdate_manager_init(NULL);
    
    fwupdate_boot_status_t status;
    hal_error_t err = fwupdate_manager_get_boot_status(&status);
    ASSERT_EQ(err, HAL_OK, "Get boot status");
    
    printf("  Current Slot: %s\n", fwupdate_slot_to_string(status.current_slot));
    printf("  Current Version: %s\n", status.current_version);
    printf("  Previous Version: %s\n", status.previous_version);
    printf("  First Boot After Update: %s\n", 
           status.is_first_boot_after_update ? "Yes" : "No");
    printf("  Boot Verified: %s\n", status.boot_verified ? "Yes" : "No");
    printf("  Rollback Available: %s\n", status.rollback_available ? "Yes" : "No");
    
    fwupdate_manager_deinit();
    telplatform_deinit();
    
    TEST_PASS();
    return 0;
}


// ── test_check_update                        [ASIL=unknown cx=6 src=exact] [0.0s]
static int test_check_update(void) {
    TEST_BEGIN("Check for Updates");
    
    telplatform_init(NULL);
    fwupdate_manager_init(NULL);
    
    fwupdate_check_result_t result;
    hal_error_t err = fwupdate_manager_check_update(&result);
    ASSERT_EQ(err, HAL_OK, "Check update");
    
    if (result.update_available) {
        printf("  Update Available!\n");
        printf("  New Version: %s\n", result.package.version);
        printf("  Size: %lu bytes\n", (unsigned long)result.package.size);
        printf("  Type: %s\n", result.package.type == FWUPDATE_TYPE_FULL ? 
               "Full" : "Delta");
        printf("  Mandatory: %s\n", result.is_mandatory ? "Yes" : "No");
        printf("  Security: %s\n", result.is_security_update ? "Yes" : "No");
        printf("\n  Release Notes:\n%s\n", result.release_notes);
    } else {
        printf("  No update available\n");
    }
    
    fwupdate_manager_deinit();
    telplatform_deinit();
    
    TEST_PASS();
    return 0;
}


// ── test_slot_switching                      [ASIL=unknown cx=1 src=exact] [0.0s]
static int test_slot_switching(void) {
    TEST_BEGIN("Slot Switching");
    
    telplatform_init(NULL);
    fwupdate_manager_init(NULL);
    
    fwupdate_slot_t initial_slot;
    fwupdate_manager_get_active_slot(&initial_slot);
    printf("  Initial active slot: %s\n", fwupdate_slot_to_string(initial_slot));
    
    hal_error_t err = fwupdate_manager_switch_slot();
    ASSERT_EQ(err, HAL_OK, "Switch slot");
    
    fwupdate_slot_t new_slot;
    fwupdate_manager_get_active_slot(&new_slot);
    printf("  New active slot: %s\n", fwupdate_slot_to_string(new_slot));
    
    ASSERT_TRUE(initial_slot != new_slot, "Slot should have changed");
    
    /* Switch back */
    err = fwupdate_manager_switch_slot();
    ASSERT_EQ(err, HAL_OK, "Switch back");
    
    fwupdate_slot_t final_slot;
    fwupdate_manager_get_active_slot(&final_slot);
    ASSERT_EQ(final_slot, initial_slot, "Should be back to original slot");
    
    fwupdate_manager_deinit();
    telplatform_deinit();
    
    TEST_PASS();
    return 0;
}


// ── test_mark_boot_successful                [ASIL=unknown cx=1 src=exact] [0.0s]
static int test_mark_boot_successful(void) {
    TEST_BEGIN("Mark Boot Successful");
    
    telplatform_init(NULL);
    fwupdate_manager_init(NULL);
    
    hal_error_t err = fwupdate_manager_mark_boot_successful();
    ASSERT_EQ(err, HAL_OK, "Mark boot successful");
    
    fwupdate_slot_t active;
    fwupdate_manager_get_active_slot(&active);
    
    fwupdate_slot_info_t info;
    fwupdate_manager_get_slot_info(active, &info);
    
    ASSERT_TRUE(info.is_marked_good, "Slot should be marked good");
    ASSERT_EQ(info.state, FWUPDATE_SLOT_STATE_SUCCESSFUL, "State should be SUCCESSFUL");
    
    printf("  Slot %s marked as successful\n", fwupdate_slot_to_string(active));
    
    fwupdate_manager_deinit();
    telplatform_deinit();
    
    TEST_PASS();
    return 0;
}


// ── test_rollback_check                      [ASIL=unknown cx=3 src=exact] [0.0s]
static int test_rollback_check(void) {
    TEST_BEGIN("Rollback Availability");
    
    telplatform_init(NULL);
    fwupdate_manager_init(NULL);
    
    bool can_rollback = fwupdate_manager_can_rollback();
    printf("  Can rollback: %s\n", can_rollback ? "Yes" : "No");
    
    if (can_rollback) {
        char version[32];
        hal_error_t err = fwupdate_manager_get_rollback_version(version, sizeof(version));
        ASSERT_EQ(err, HAL_OK, "Get rollback version");
        printf("  Rollback target version: %s\n", version);
    }
    
    fwupdate_manager_deinit();
    telplatform_deinit();
    
    TEST_PASS();
    return 0;
}


// ── test_update_simulation                   [ASIL=unknown cx=7 src=exact] [0.0s]
static int test_update_simulation(void) {
    TEST_BEGIN("Update Simulation");
    
    telplatform_init(NULL);
    fwupdate_manager_init(NULL);
    
    /* Register callbacks */
    fwupdate_callbacks_t callbacks = {
        .on_progress = on_progress,
        .on_state_change = on_state_change,
        .user_data = NULL
    };
    fwupdate_manager_set_callbacks(&callbacks);
    
    g_progress_count = 0;
    g_last_state = FWUPDATE_STATE_IDLE;
    
    printf("  Starting simulated update...\n");
    
    hal_error_t err = fwupdate_manager_install("/tmp/update.pkg");
    ASSERT_EQ(err, HAL_OK, "Start update");
    
    /* Wait for update to complete */
    int timeout = 50;  /* 5 seconds */
    while (timeout > 0) {
        fwupdate_progress_t progress;
        fwupdate_manager_get_progress(&progress);
        
        if (progress.state == FWUPDATE_STATE_PENDING_REBOOT ||
            progress.state == FWUPDATE_STATE_ERROR ||
            progress.state == FWUPDATE_STATE_COMPLETE) {
            break;
        }
        
        usleep(100000);
        timeout--;
    }
    
    fwupdate_progress_t final_progress;
    fwupdate_manager_get_progress(&final_progress);
    
    printf("\n  Final state: %s\n", fwupdate_state_to_string(final_progress.state));
    printf("  Progress callbacks received: %d\n", g_progress_count);
    
    if (final_progress.state == FWUPDATE_STATE_PENDING_REBOOT) {
        printf("  Update successful - reboot required\n");
        
        /* Cancel the reboot (we're just testing) */
        fwupdate_manager_cancel_reboot();
    }
    
    ASSERT_TRUE(final_progress.state == FWUPDATE_STATE_PENDING_REBOOT ||
                final_progress.state == FWUPDATE_STATE_COMPLETE,
                "Update should complete successfully");
    
    fwupdate_manager_deinit();
    telplatform_deinit();
    
    TEST_PASS();
    return 0;
}


// ── test_rollback_simulation                 [ASIL=unknown cx=2 src=exact] [0.0s]
static int test_rollback_simulation(void) {
    TEST_BEGIN("Rollback Simulation");
    
    telplatform_init(NULL);
    fwupdate_manager_init(NULL);
    
    fwupdate_slot_t initial_slot;
    fwupdate_manager_get_active_slot(&initial_slot);
    printf("  Current slot before rollback: %s\n", 
           fwupdate_slot_to_string(initial_slot));
    
    if (fwupdate_manager_can_rollback()) {
        hal_error_t err = fwupdate_manager_rollback();
        ASSERT_EQ(err, HAL_OK, "Rollback");
        
        fwupdate_state_t state = fwupdate_manager_get_state();
        ASSERT_EQ(state, FWUPDATE_STATE_PENDING_REBOOT, "Should be pending reboot");
        
        printf("  Rollback initiated - would boot to other slot after reboot\n");
        
        /* Undo the rollback by switching back */
        fwupdate_manager_switch_slot();
    } else {
        printf("  Rollback not available\n");
    }
    
    fwupdate_manager_deinit();
    telplatform_deinit();
    
    TEST_PASS();
    return 0;
}


// ── test_version_comparison                  [ASIL=unknown cx=1 src=exact] [0.0s]
static int test_version_comparison(void) {
    TEST_BEGIN("Version Comparison");
    
    ASSERT_TRUE(fwupdate_compare_versions("1.0.0", "1.0.0") == 0, "1.0.0 == 1.0.0");
    ASSERT_TRUE(fwupdate_compare_versions("1.0.0", "2.0.0") < 0, "1.0.0 < 2.0.0");
    ASSERT_TRUE(fwupdate_compare_versions("2.0.0", "1.0.0") > 0, "2.0.0 > 1.0.0");
    ASSERT_TRUE(fwupdate_compare_versions("1.1.0", "1.0.0") > 0, "1.1.0 > 1.0.0");
    ASSERT_TRUE(fwupdate_compare_versions("1.0.1", "1.0.0") > 0, "1.0.1 > 1.0.0");
    ASSERT_TRUE(fwupdate_compare_versions("1.0.0", "1.0.1") < 0, "1.0.0 < 1.0.1");
    
    printf("  All version comparisons correct\n");
    
    TEST_PASS();
    return 0;
}


// ── test_string_conversions                  [ASIL=unknown cx=1 src=exact] [0.0s]
static int test_string_conversions(void) {
    TEST_BEGIN("String Conversions");
    
    ASSERT_TRUE(strcmp(fwupdate_state_to_string(FWUPDATE_STATE_IDLE), "IDLE") == 0,
                "IDLE string");
    ASSERT_TRUE(strcmp(fwupdate_state_to_string(FWUPDATE_STATE_DOWNLOADING), 
                       "DOWNLOADING") == 0, "DOWNLOADING string");
    ASSERT_TRUE(strcmp(fwupdate_state_to_string(FWUPDATE_STATE_PENDING_REBOOT), 
                       "PENDING_REBOOT") == 0, "PENDING_REBOOT string");
    
    ASSERT_TRUE(strcmp(fwupdate_slot_to_string(FWUPDATE_SLOT_A), "A") == 0, "Slot A");
    ASSERT_TRUE(strcmp(fwupdate_slot_to_string(FWUPDATE_SLOT_B), "B") == 0, "Slot B");
    
    ASSERT_TRUE(strcmp(fwupdate_error_to_string(FWUPDATE_ERROR_NONE), "NONE") == 0,
                "Error NONE");
    
    printf("  All string conversions correct\n");
    
    TEST_PASS();
    return 0;
}

/*============================================================================
 * Main
 *============================================================================*/


// ── main                                     [ASIL=unknown cx=2 src=exact] [0.0s]
FUNCTION:main
