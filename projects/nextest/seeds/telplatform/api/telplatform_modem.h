/**
 * @file telplatform_modem.h
 * @brief Standard C API for Modem functionality
 *
 * This header provides a standard C interface for modem operations,
 * suitable for non-Legato applications and external integration.
 */

#ifndef TELPLATFORM_MODEM_H
#define TELPLATFORM_MODEM_H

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
    TELPLATFORM_RAT_UNKNOWN     = 0,
    TELPLATFORM_RAT_GSM         = 1,
    TELPLATFORM_RAT_WCDMA       = 2,
    TELPLATFORM_RAT_LTE         = 3,
    TELPLATFORM_RAT_5G          = 4,
} telplatform_rat_t;

typedef enum {
    TELPLATFORM_REG_NOT_REGISTERED  = 0,
    TELPLATFORM_REG_REGISTERED_HOME = 1,
    TELPLATFORM_REG_SEARCHING       = 2,
    TELPLATFORM_REG_DENIED          = 3,
    TELPLATFORM_REG_ROAMING         = 5,
} telplatform_reg_state_t;

typedef enum {
    TELPLATFORM_DATA_DISCONNECTED   = 0,
    TELPLATFORM_DATA_CONNECTING     = 1,
    TELPLATFORM_DATA_CONNECTED      = 2,
    TELPLATFORM_DATA_DISCONNECTING  = 3,
} telplatform_data_state_t;

typedef struct {
    int16_t rssi;
    int16_t rsrp;
    int16_t rsrq;
    int16_t sinr;
    telplatform_rat_t rat;
    bool valid;
} telplatform_signal_info_t;

typedef struct {
    char operator_name[64];
    char mcc[4];
    char mnc[4];
    uint32_t cell_id;
    uint16_t tac;
    telplatform_rat_t rat;
    telplatform_reg_state_t reg_state;
} telplatform_network_info_t;

typedef struct {
    char imei[32];
    char manufacturer[64];
    char model[64];
    char firmware[64];
} telplatform_modem_info_t;

typedef struct {
    char iccid[32];
    char imsi[32];
    char msisdn[32];
} telplatform_sim_info_t;

typedef struct {
    telplatform_data_state_t state;
    char ip_addr[64];
    char gateway[64];
    char dns_primary[64];
    char dns_secondary[64];
    char interface_name[32];
} telplatform_data_session_t;

typedef struct {
    char apn[64];
    char username[64];
    char password[64];
} telplatform_apn_config_t;

typedef void (*telplatform_data_callback_t)(const telplatform_data_session_t* session, void* user_data);
typedef void (*telplatform_signal_callback_t)(const telplatform_signal_info_t* signal, void* user_data);

/*============================================================================
 * Modem API
 *============================================================================*/

/**
 * @brief Initialize modem subsystem
 *
 * @return TELPLATFORM_OK on success
 */
int telplatform_modem_init(void);

/**
 * @brief Deinitialize modem subsystem
 *
 * @return TELPLATFORM_OK on success
 */
int telplatform_modem_deinit(void);

/**
 * @brief Get signal quality
 *
 * @param signal Output signal information
 * @return TELPLATFORM_OK on success
 */
int telplatform_modem_get_signal(telplatform_signal_info_t* signal);

/**
 * @brief Get network information
 *
 * @param info Output network information
 * @return TELPLATFORM_OK on success
 */
int telplatform_modem_get_network_info(telplatform_network_info_t* info);

/**
 * @brief Get modem information
 *
 * @param info Output modem information
 * @return TELPLATFORM_OK on success
 */
int telplatform_modem_get_info(telplatform_modem_info_t* info);

/**
 * @brief Get SIM information
 *
 * @param info Output SIM information
 * @return TELPLATFORM_OK on success
 */
int telplatform_modem_get_sim_info(telplatform_sim_info_t* info);

/**
 * @brief Start data session
 *
 * @param apn APN configuration
 * @return TELPLATFORM_OK on success
 */
int telplatform_modem_start_data(const telplatform_apn_config_t* apn);

/**
 * @brief Stop data session
 *
 * @return TELPLATFORM_OK on success
 */
int telplatform_modem_stop_data(void);

/**
 * @brief Get data session info
 *
 * @param session Output session information
 * @return TELPLATFORM_OK on success
 */
int telplatform_modem_get_data_session(telplatform_data_session_t* session);

/**
 * @brief Register data session callback
 *
 * @param callback Callback function
 * @param user_data User data
 * @return TELPLATFORM_OK on success
 */
int telplatform_modem_register_data_callback(telplatform_data_callback_t callback, void* user_data);

/**
 * @brief Register signal callback
 *
 * @param callback Callback function
 * @param user_data User data
 * @return TELPLATFORM_OK on success
 */
int telplatform_modem_register_signal_callback(telplatform_signal_callback_t callback, void* user_data);

/**
 * @brief Send AT command
 *
 * @param command AT command
 * @param response Response buffer
 * @param response_size Response buffer size
 * @param timeout_ms Timeout in milliseconds
 * @return TELPLATFORM_OK on success
 */
int telplatform_modem_send_at(const char* command, char* response, size_t response_size, uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif /* TELPLATFORM_MODEM_H */
