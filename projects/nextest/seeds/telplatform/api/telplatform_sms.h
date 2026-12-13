/**
 * @file telplatform_sms.h
 * @brief Standard C API for SMS functionality
 *
 * This header provides a standard C interface for SMS operations,
 * suitable for non-Legato applications and external integration.
 */

#ifndef TELPLATFORM_SMS_H
#define TELPLATFORM_SMS_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * Types
 *============================================================================*/

#define TELPLATFORM_SMS_MAX_TEXT    160
#define TELPLATFORM_SMS_MAX_ADDR    32
#define TELPLATFORM_SMS_MAX_PDU     256

typedef enum {
    TELPLATFORM_SMS_STATUS_UNREAD   = 0,
    TELPLATFORM_SMS_STATUS_READ     = 1,
    TELPLATFORM_SMS_STATUS_UNSENT   = 2,
    TELPLATFORM_SMS_STATUS_SENT     = 3,
    TELPLATFORM_SMS_STATUS_FAILED   = 4,
} telplatform_sms_status_t;

typedef enum {
    TELPLATFORM_SMS_FORMAT_TEXT     = 0,
    TELPLATFORM_SMS_FORMAT_PDU      = 1,
} telplatform_sms_format_t;

typedef struct {
    uint32_t id;
    char address[TELPLATFORM_SMS_MAX_ADDR];
    char text[TELPLATFORM_SMS_MAX_TEXT + 1];
    uint8_t pdu[TELPLATFORM_SMS_MAX_PDU];
    size_t pdu_len;
    telplatform_sms_format_t format;
    telplatform_sms_status_t status;
    uint64_t timestamp;
} telplatform_sms_message_t;

typedef struct {
    uint32_t total_slots;
    uint32_t used_slots;
} telplatform_sms_storage_t;

typedef void (*telplatform_sms_rx_callback_t)(const telplatform_sms_message_t* message, void* user_data);
typedef void (*telplatform_sms_tx_callback_t)(uint32_t message_id, bool success, void* user_data);

/*============================================================================
 * SMS API
 *============================================================================*/

/**
 * @brief Initialize SMS subsystem
 *
 * @return TELPLATFORM_OK on success
 */
int telplatform_sms_init(void);

/**
 * @brief Deinitialize SMS subsystem
 *
 * @return TELPLATFORM_OK on success
 */
int telplatform_sms_deinit(void);

/**
 * @brief Send text SMS
 *
 * @param destination Destination phone number
 * @param text Message text
 * @param message_id Output message ID (optional)
 * @return TELPLATFORM_OK on success
 */
int telplatform_sms_send_text(const char* destination, const char* text, uint32_t* message_id);

/**
 * @brief Send PDU SMS
 *
 * @param pdu PDU data
 * @param pdu_len PDU length
 * @param message_id Output message ID (optional)
 * @return TELPLATFORM_OK on success
 */
int telplatform_sms_send_pdu(const uint8_t* pdu, size_t pdu_len, uint32_t* message_id);

/**
 * @brief Read a message by index
 *
 * @param index Message index
 * @param message Output message
 * @return TELPLATFORM_OK on success
 */
int telplatform_sms_read_message(uint32_t index, telplatform_sms_message_t* message);

/**
 * @brief Delete a message
 *
 * @param index Message index
 * @return TELPLATFORM_OK on success
 */
int telplatform_sms_delete_message(uint32_t index);

/**
 * @brief Delete all messages with given status
 *
 * @param status Status of messages to delete
 * @return TELPLATFORM_OK on success
 */
int telplatform_sms_delete_all(telplatform_sms_status_t status);

/**
 * @brief Get storage information
 *
 * @param storage Output storage info
 * @return TELPLATFORM_OK on success
 */
int telplatform_sms_get_storage_info(telplatform_sms_storage_t* storage);

/**
 * @brief Set SMS center address
 *
 * @param smsc SMSC address
 * @return TELPLATFORM_OK on success
 */
int telplatform_sms_set_smsc(const char* smsc);

/**
 * @brief Get SMS center address
 *
 * @param smsc Output SMSC address buffer
 * @param size Buffer size
 * @return TELPLATFORM_OK on success
 */
int telplatform_sms_get_smsc(char* smsc, size_t size);

/**
 * @brief Register receive callback
 *
 * @param callback Callback function
 * @param user_data User data
 * @return TELPLATFORM_OK on success
 */
int telplatform_sms_register_rx_callback(telplatform_sms_rx_callback_t callback, void* user_data);

/**
 * @brief Register send callback
 *
 * @param callback Callback function
 * @param user_data User data
 * @return TELPLATFORM_OK on success
 */
int telplatform_sms_register_tx_callback(telplatform_sms_tx_callback_t callback, void* user_data);

/**
 * @brief Unregister all callbacks
 *
 * @return TELPLATFORM_OK on success
 */
int telplatform_sms_unregister_callbacks(void);

#ifdef __cplusplus
}
#endif

#endif /* TELPLATFORM_SMS_H */
