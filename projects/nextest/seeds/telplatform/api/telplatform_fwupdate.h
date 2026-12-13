/**
 * @file telplatform_fwupdate.h
 * @brief Firmware Update C API with A/B Partitioning
 *
 * Provides software update functionality with:
 * - A/B dual-bank partitioning for reliable updates
 * - Atomic partition switching
 * - Automatic rollback on boot failure
 * - Update progress monitoring
 */

#ifndef TELPLATFORM_FWUPDATE_H
#define TELPLATFORM_FWUPDATE_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * Types
 *============================================================================*/

typedef enum {
    TELPLATFORM_FWU_SLOT_A = 0,
    TELPLATFORM_FWU_SLOT_B = 1,
} telplatform_fwu_slot_t;

typedef enum {
    TELPLATFORM_FWU_STATE_IDLE = 0,
    TELPLATFORM_FWU_STATE_DOWNLOADING,
    TELPLATFORM_FWU_STATE_VERIFYING,
    TELPLATFORM_FWU_STATE_APPLYING,
    TELPLATFORM_FWU_STATE_PENDING_REBOOT,
    TELPLATFORM_FWU_STATE_ROLLING_BACK,
    TELPLATFORM_FWU_STATE_COMPLETE,
    TELPLATFORM_FWU_STATE_ERROR,
} telplatform_fwu_state_t;

typedef enum {
    TELPLATFORM_FWU_ERROR_NONE = 0,
    TELPLATFORM_FWU_ERROR_DOWNLOAD,
    TELPLATFORM_FWU_ERROR_VERIFY,
    TELPLATFORM_FWU_ERROR_SPACE,
    TELPLATFORM_FWU_ERROR_WRITE,
    TELPLATFORM_FWU_ERROR_INVALID,
    TELPLATFORM_FWU_ERROR_SIGNATURE,
    TELPLATFORM_FWU_ERROR_VERSION,
    TELPLATFORM_FWU_ERROR_ROLLBACK,
    TELPLATFORM_FWU_ERROR_BATTERY,
    TELPLATFORM_FWU_ERROR_CANCELLED,
} telplatform_fwu_error_t;

/*============================================================================
 * Data Structures
 *============================================================================*/

typedef struct {
    telplatform_fwu_slot_t slot;
    char version[32];
    char build_date[32];
    uint32_t boot_count;
    bool is_active;
    bool is_bootable;
    bool is_verified;
} telplatform_fwu_slot_info_t;

typedef struct {
    telplatform_fwu_state_t state;
    telplatform_fwu_error_t error;
    uint8_t progress_percent;
    uint64_t bytes_downloaded;
    uint64_t bytes_total;
    char status_message[128];
} telplatform_fwu_progress_t;

typedef struct {
    char version[32];
    char current_version[32];
    uint64_t size;
    bool is_mandatory;
    bool is_security_update;
    char release_notes[512];
} telplatform_fwu_update_info_t;

typedef struct {
    telplatform_fwu_slot_t current_slot;
    char current_version[32];
    bool first_boot_after_update;
    bool boot_verified;
    bool rollback_available;
    char rollback_version[32];
} telplatform_fwu_boot_status_t;

/*============================================================================
 * Callbacks
 *============================================================================*/

typedef void (*telplatform_fwu_progress_callback_t)(
    const telplatform_fwu_progress_t* progress,
    void* user_data
);

typedef void (*telplatform_fwu_state_callback_t)(
    telplatform_fwu_state_t state,
    void* user_data
);

/*============================================================================
 * API Functions
 *============================================================================*/

/**
 * @brief Initialize firmware update subsystem
 *
 * @return 0 on success, negative on error
 */
int telplatform_fwu_init(void);

/**
 * @brief Deinitialize firmware update subsystem
 *
 * @return 0 on success
 */
int telplatform_fwu_deinit(void);

/**
 * @brief Check for available updates
 *
 * @param info Output: Update information
 * @return 0 if update available, 1 if no update, negative on error
 */
int telplatform_fwu_check_update(telplatform_fwu_update_info_t* info);

/**
 * @brief Check for updates from specific URL
 *
 * @param url Update server URL
 * @param info Output: Update information
 * @return 0 if update available
 */
int telplatform_fwu_check_update_url(const char* url, 
                                      telplatform_fwu_update_info_t* info);

/**
 * @brief Download and install update
 *
 * Non-blocking. Use progress callback or polling to monitor.
 *
 * @param url URL to download from (NULL to use default server)
 * @return 0 on success (started)
 */
int telplatform_fwu_download_install(const char* url);

/**
 * @brief Install update from local file
 *
 * @param package_path Path to update package
 * @return 0 on success (started)
 */
int telplatform_fwu_install_local(const char* package_path);

/**
 * @brief Cancel ongoing update
 *
 * @return 0 on success
 */
int telplatform_fwu_cancel(void);

/**
 * @brief Get update progress
 *
 * @param progress Output: Progress information
 * @return 0 on success
 */
int telplatform_fwu_get_progress(telplatform_fwu_progress_t* progress);

/**
 * @brief Get current update state
 *
 * @return Current state
 */
telplatform_fwu_state_t telplatform_fwu_get_state(void);

/*============================================================================
 * Slot Management
 *============================================================================*/

/**
 * @brief Get active slot
 *
 * @param slot Output: Active slot
 * @return 0 on success
 */
int telplatform_fwu_get_active_slot(telplatform_fwu_slot_t* slot);

/**
 * @brief Get slot information
 *
 * @param slot Slot to query
 * @param info Output: Slot information
 * @return 0 on success
 */
int telplatform_fwu_get_slot_info(telplatform_fwu_slot_t slot,
                                   telplatform_fwu_slot_info_t* info);

/**
 * @brief Switch to other slot
 *
 * Prepares system to boot from other slot on next reboot.
 *
 * @return 0 on success
 */
int telplatform_fwu_switch_slot(void);

/*============================================================================
 * Boot Verification
 *============================================================================*/

/**
 * @brief Get boot status
 *
 * @param status Output: Boot status
 * @return 0 on success
 */
int telplatform_fwu_get_boot_status(telplatform_fwu_boot_status_t* status);

/**
 * @brief Mark current boot as successful
 *
 * Call this after verifying the system works correctly.
 * Prevents automatic rollback.
 *
 * @return 0 on success
 */
int telplatform_fwu_mark_boot_successful(void);

/**
 * @brief Check if boot needs verification
 *
 * @return true if first boot after update
 */
bool telplatform_fwu_needs_verification(void);

/**
 * @brief Get remaining verification timeout
 *
 * @return Seconds remaining, 0 if verified
 */
uint32_t telplatform_fwu_get_verification_timeout(void);

/*============================================================================
 * Rollback
 *============================================================================*/

/**
 * @brief Rollback to previous version
 *
 * @return 0 on success
 */
int telplatform_fwu_rollback(void);

/**
 * @brief Check if rollback is available
 *
 * @return true if rollback possible
 */
bool telplatform_fwu_can_rollback(void);

/**
 * @brief Get rollback target version
 *
 * @param version Output buffer
 * @param len Buffer length
 * @return 0 on success
 */
int telplatform_fwu_get_rollback_version(char* version, size_t len);

/*============================================================================
 * Reboot
 *============================================================================*/

/**
 * @brief Schedule reboot
 *
 * @param delay_seconds Delay before reboot (0 for immediate)
 * @return 0 on success
 */
int telplatform_fwu_schedule_reboot(uint32_t delay_seconds);

/**
 * @brief Cancel scheduled reboot
 *
 * @return 0 on success
 */
int telplatform_fwu_cancel_reboot(void);

/**
 * @brief Reboot immediately
 *
 * @return Does not return on success
 */
int telplatform_fwu_reboot(void);

/*============================================================================
 * Callbacks
 *============================================================================*/

/**
 * @brief Register progress callback
 *
 * @param callback Progress callback
 * @param user_data User data
 * @return 0 on success
 */
int telplatform_fwu_set_progress_callback(telplatform_fwu_progress_callback_t callback,
                                           void* user_data);

/**
 * @brief Register state change callback
 *
 * @param callback State change callback
 * @param user_data User data
 * @return 0 on success
 */
int telplatform_fwu_set_state_callback(telplatform_fwu_state_callback_t callback,
                                        void* user_data);

/*============================================================================
 * Utility
 *============================================================================*/

/**
 * @brief Get current version
 *
 * @param version Output buffer
 * @param len Buffer length
 * @return 0 on success
 */
int telplatform_fwu_get_version(char* version, size_t len);

/**
 * @brief Convert state to string
 *
 * @param state State value
 * @return State name
 */
const char* telplatform_fwu_state_to_string(telplatform_fwu_state_t state);

/**
 * @brief Convert error to string
 *
 * @param error Error value
 * @return Error name
 */
const char* telplatform_fwu_error_to_string(telplatform_fwu_error_t error);

/**
 * @brief Convert slot to string
 *
 * @param slot Slot value
 * @return Slot name ("A" or "B")
 */
const char* telplatform_fwu_slot_to_string(telplatform_fwu_slot_t slot);

#ifdef __cplusplus
}
#endif

#endif /* TELPLATFORM_FWUPDATE_H */
