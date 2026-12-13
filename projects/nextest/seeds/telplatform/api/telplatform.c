/**
 * @file telplatform.c
 * @brief Implementation of the Telematics Platform C API
 */

#include "telplatform.h"
#include "../../core/halLoader/halLoader.h"
#include "../../core/configManager/configManager.h"
#include "../../hal/include/hal_gnss.h"
#include "../../hal/include/hal_modem.h"
#include "../../hal/include/hal_sms.h"
#include <stdio.h>
#include <string.h>
#include <pthread.h>

/*============================================================================
 * Private Data
 *============================================================================*/

static bool s_initialized = false;
static pthread_mutex_t s_platform_mutex = PTHREAD_MUTEX_INITIALIZER;

static telplatform_gnss_callback_t s_gnss_callback = NULL;
static void* s_gnss_callback_data = NULL;

static telplatform_data_callback_t s_data_callback = NULL;
static void* s_data_callback_data = NULL;

static telplatform_signal_callback_t s_signal_callback = NULL;
static void* s_signal_callback_data = NULL;

static telplatform_sms_rx_callback_t s_sms_rx_callback = NULL;
static void* s_sms_rx_callback_data = NULL;

static telplatform_sms_tx_callback_t s_sms_tx_callback = NULL;
static void* s_sms_tx_callback_data = NULL;

/*============================================================================
 * HAL Callback Adapters
 *============================================================================*/

static void gnss_location_adapter(const hal_location_t* location, void* user_data) {
    (void)user_data;
    
    if (s_gnss_callback && location) {
        telplatform_location_t loc = {
            .latitude = location->latitude,
            .longitude = location->longitude,
            .altitude = location->altitude,
            .horizontal_accuracy = location->horizontal_accuracy,
            .vertical_accuracy = location->vertical_accuracy,
            .speed = location->speed,
            .bearing = location->bearing,
            .timestamp = location->timestamp,
            .valid = location->valid
        };
        s_gnss_callback(&loc, s_gnss_callback_data);
    }
}

static void modem_data_adapter(const hal_data_session_info_t* session, void* user_data) {
    (void)user_data;
    
    if (s_data_callback && session) {
        telplatform_data_session_t sess;
        memset(&sess, 0, sizeof(sess));
        
        switch (session->state) {
            case HAL_DATA_SESSION_DISCONNECTED:
                sess.state = TELPLATFORM_DATA_DISCONNECTED;
                break;
            case HAL_DATA_SESSION_CONNECTING:
                sess.state = TELPLATFORM_DATA_CONNECTING;
                break;
            case HAL_DATA_SESSION_CONNECTED:
                sess.state = TELPLATFORM_DATA_CONNECTED;
                break;
            case HAL_DATA_SESSION_DISCONNECTING:
                sess.state = TELPLATFORM_DATA_DISCONNECTING;
                break;
            default:
                sess.state = TELPLATFORM_DATA_DISCONNECTED;
                break;
        }
        
        strncpy(sess.ip_addr, session->ip_addr, sizeof(sess.ip_addr) - 1);
        strncpy(sess.gateway, session->gateway, sizeof(sess.gateway) - 1);
        strncpy(sess.dns_primary, session->dns_primary, sizeof(sess.dns_primary) - 1);
        strncpy(sess.dns_secondary, session->dns_secondary, sizeof(sess.dns_secondary) - 1);
        strncpy(sess.interface_name, session->interface_name, sizeof(sess.interface_name) - 1);
        
        s_data_callback(&sess, s_data_callback_data);
    }
}

static void sms_receive_adapter(const hal_sms_message_t* message, void* user_data) {
    (void)user_data;
    
    if (s_sms_rx_callback && message) {
        telplatform_sms_message_t msg;
        memset(&msg, 0, sizeof(msg));
        
        msg.id = message->id;
        strncpy(msg.address, message->address, sizeof(msg.address) - 1);
        strncpy(msg.text, message->text, sizeof(msg.text) - 1);
        
        if (message->pdu_len > 0 && message->pdu_len <= sizeof(msg.pdu)) {
            memcpy(msg.pdu, message->pdu, message->pdu_len);
            msg.pdu_len = message->pdu_len;
        }
        
        msg.format = (message->format == HAL_SMS_FORMAT_TEXT) ? 
                     TELPLATFORM_SMS_FORMAT_TEXT : TELPLATFORM_SMS_FORMAT_PDU;
        msg.status = TELPLATFORM_SMS_STATUS_UNREAD;
        msg.timestamp = message->timestamp;
        
        s_sms_rx_callback(&msg, s_sms_rx_callback_data);
    }
}

/*============================================================================
 * Platform API Implementation
 *============================================================================*/

int telplatform_init(const char* config_path) {
    pthread_mutex_lock(&s_platform_mutex);
    
    if (s_initialized) {
        pthread_mutex_unlock(&s_platform_mutex);
        return TELPLATFORM_OK;
    }
    
    hal_error_t err = config_manager_init(config_path);
    if (err != HAL_OK && err != HAL_ERROR_NOT_FOUND) {
        pthread_mutex_unlock(&s_platform_mutex);
        return TELPLATFORM_ERROR;
    }
    
    const platform_config_t* config = config_manager_get_config();
    if (!config) {
        pthread_mutex_unlock(&s_platform_mutex);
        return TELPLATFORM_ERROR;
    }
    
    hal_loader_config_t loader_config = {
        .vendor = config->platform.vendor,
        .log_level = config->platform.log_level
    };
    
    err = hal_loader_init(&loader_config);
    if (err != HAL_OK) {
        config_manager_deinit();
        pthread_mutex_unlock(&s_platform_mutex);
        return TELPLATFORM_ERROR;
    }
    
    s_initialized = true;
    
    pthread_mutex_unlock(&s_platform_mutex);
    return TELPLATFORM_OK;
}

int telplatform_deinit(void) {
    pthread_mutex_lock(&s_platform_mutex);
    
    if (!s_initialized) {
        pthread_mutex_unlock(&s_platform_mutex);
        return TELPLATFORM_OK;
    }
    
    const hal_gnss_ops_t* gnss = hal_loader_get_gnss_ops();
    if (gnss && gnss->deinit) {
        gnss->deinit();
    }
    
    const hal_modem_ops_t* modem = hal_loader_get_modem_ops();
    if (modem && modem->deinit) {
        modem->deinit();
    }
    
    const hal_sms_ops_t* sms = hal_loader_get_sms_ops();
    if (sms && sms->deinit) {
        sms->deinit();
    }
    
    hal_loader_deinit();
    config_manager_deinit();
    
    s_gnss_callback = NULL;
    s_data_callback = NULL;
    s_signal_callback = NULL;
    s_sms_rx_callback = NULL;
    s_sms_tx_callback = NULL;
    
    s_initialized = false;
    
    pthread_mutex_unlock(&s_platform_mutex);
    return TELPLATFORM_OK;
}

telplatform_vendor_t telplatform_get_vendor(void) {
    hal_vendor_t vendor = hal_loader_get_active_vendor();
    switch (vendor) {
        case HAL_VENDOR_QUALCOMM:   return TELPLATFORM_VENDOR_QUALCOMM;
        case HAL_VENDOR_MEDIATEK:   return TELPLATFORM_VENDOR_MEDIATEK;
        default:                    return TELPLATFORM_VENDOR_UNKNOWN;
    }
}

int telplatform_get_version(char* version, size_t size) {
    if (!version || size == 0) {
        return TELPLATFORM_ERROR_INVALID_PARAM;
    }
    
    snprintf(version, size, "%d.%d.%d",
             TELPLATFORM_VERSION_MAJOR,
             TELPLATFORM_VERSION_MINOR,
             TELPLATFORM_VERSION_PATCH);
    
    return TELPLATFORM_OK;
}

bool telplatform_is_initialized(void) {
    return s_initialized;
}

/*============================================================================
 * GNSS API Implementation
 *============================================================================*/

telplatform_result_t telplatform_gnss_init(const telplatform_gnss_config_t* config) {
    if (!s_initialized) return TELPLATFORM_ERROR_NOT_INIT;
    
    const hal_gnss_ops_t* gnss = hal_loader_get_gnss_ops();
    if (!gnss) return TELPLATFORM_ERROR;
    
    hal_gnss_config_t hal_config;
    hal_gnss_config_init_default(&hal_config);
    
    if (config) {
        hal_config.update_rate_ms = config->update_rate_ms;
        hal_config.min_accuracy_m = config->min_accuracy_m;
        hal_config.enable_gps = config->enable_gps;
        hal_config.enable_glonass = config->enable_glonass;
        hal_config.enable_galileo = config->enable_galileo;
        hal_config.enable_beidou = config->enable_beidou;
    }
    
    hal_error_t err = gnss->init(&hal_config);
    return (err == HAL_OK) ? TELPLATFORM_OK : TELPLATFORM_ERROR;
}

telplatform_result_t telplatform_gnss_deinit(void) {
    const hal_gnss_ops_t* gnss = hal_loader_get_gnss_ops();
    if (!gnss) return TELPLATFORM_ERROR;
    
    hal_error_t err = gnss->deinit();
    return (err == HAL_OK) ? TELPLATFORM_OK : TELPLATFORM_ERROR;
}

telplatform_result_t telplatform_gnss_start(void) {
    const hal_gnss_ops_t* gnss = hal_loader_get_gnss_ops();
    if (!gnss) return TELPLATFORM_ERROR;
    
    hal_error_t err = gnss->start();
    return (err == HAL_OK) ? TELPLATFORM_OK : TELPLATFORM_ERROR;
}

telplatform_result_t telplatform_gnss_stop(void) {
    const hal_gnss_ops_t* gnss = hal_loader_get_gnss_ops();
    if (!gnss) return TELPLATFORM_ERROR;
    
    hal_error_t err = gnss->stop();
    return (err == HAL_OK) ? TELPLATFORM_OK : TELPLATFORM_ERROR;
}

telplatform_result_t telplatform_gnss_get_position(telplatform_location_t* location) {
    if (!location) return TELPLATFORM_ERROR_INVALID_PARAM;
    
    const hal_gnss_ops_t* gnss = hal_loader_get_gnss_ops();
    if (!gnss) return TELPLATFORM_ERROR;
    
    hal_location_t hal_loc;
    hal_error_t err = gnss->get_position(&hal_loc);
    
    if (err != HAL_OK) {
        return (err == HAL_ERROR_NO_SIGNAL) ? TELPLATFORM_ERROR_NO_DATA : TELPLATFORM_ERROR;
    }
    
    location->latitude = hal_loc.latitude;
    location->longitude = hal_loc.longitude;
    location->altitude = hal_loc.altitude;
    location->horizontal_accuracy = hal_loc.horizontal_accuracy;
    location->vertical_accuracy = hal_loc.vertical_accuracy;
    location->speed = hal_loc.speed;
    location->bearing = hal_loc.bearing;
    location->timestamp = hal_loc.timestamp;
    location->valid = hal_loc.valid;
    
    return TELPLATFORM_OK;
}

telplatform_result_t telplatform_gnss_get_last_position(telplatform_location_t* location) {
    if (!location) return TELPLATFORM_ERROR_INVALID_PARAM;
    
    const hal_gnss_ops_t* gnss = hal_loader_get_gnss_ops();
    if (!gnss) return TELPLATFORM_ERROR;
    
    hal_location_t hal_loc;
    hal_error_t err = gnss->get_last_known_position(&hal_loc);
    
    if (err != HAL_OK) {
        return TELPLATFORM_ERROR_NO_DATA;
    }
    
    location->latitude = hal_loc.latitude;
    location->longitude = hal_loc.longitude;
    location->altitude = hal_loc.altitude;
    location->horizontal_accuracy = hal_loc.horizontal_accuracy;
    location->vertical_accuracy = hal_loc.vertical_accuracy;
    location->speed = hal_loc.speed;
    location->bearing = hal_loc.bearing;
    location->timestamp = hal_loc.timestamp;
    location->valid = hal_loc.valid;
    
    return TELPLATFORM_OK;
}

telplatform_result_t telplatform_gnss_get_satellites(telplatform_satellite_status_t* status) {
    if (!status) return TELPLATFORM_ERROR_INVALID_PARAM;
    
    const hal_gnss_ops_t* gnss = hal_loader_get_gnss_ops();
    if (!gnss) return TELPLATFORM_ERROR;
    
    hal_satellite_status_t hal_status;
    hal_error_t err = gnss->get_satellites(&hal_status);
    
    if (err != HAL_OK) return TELPLATFORM_ERROR;
    
    status->num_satellites = hal_status.num_satellites;
    for (int i = 0; i < hal_status.num_satellites && i < 64; i++) {
        status->satellites[i].svid = hal_status.satellites[i].svid;
        status->satellites[i].constellation = hal_status.satellites[i].constellation;
        status->satellites[i].elevation = hal_status.satellites[i].elevation;
        status->satellites[i].azimuth = hal_status.satellites[i].azimuth;
        status->satellites[i].cn0 = hal_status.satellites[i].cn0;
        status->satellites[i].used_in_fix = hal_status.satellites[i].used_in_fix;
    }
    
    return TELPLATFORM_OK;
}

telplatform_result_t telplatform_gnss_register_callback(telplatform_gnss_callback_t callback, void* user_data) {
    const hal_gnss_ops_t* gnss = hal_loader_get_gnss_ops();
    if (!gnss) return TELPLATFORM_ERROR;
    
    s_gnss_callback = callback;
    s_gnss_callback_data = user_data;
    
    hal_gnss_callbacks_t hal_callbacks = {
        .on_location = gnss_location_adapter,
        .on_satellite = NULL,
        .on_nmea = NULL,
        .on_status = NULL,
        .user_data = NULL
    };
    
    gnss->set_callbacks(&hal_callbacks);
    
    return TELPLATFORM_OK;
}

telplatform_result_t telplatform_gnss_unregister_callback(void) {
    const hal_gnss_ops_t* gnss = hal_loader_get_gnss_ops();
    if (!gnss) return TELPLATFORM_ERROR;
    
    s_gnss_callback = NULL;
    s_gnss_callback_data = NULL;
    
    gnss->clear_callbacks();
    
    return TELPLATFORM_OK;
}

telplatform_result_t telplatform_gnss_set_update_rate(uint32_t rate_ms) {
    const hal_gnss_ops_t* gnss = hal_loader_get_gnss_ops();
    if (!gnss) return TELPLATFORM_ERROR;
    
    hal_gnss_config_t config;
    gnss->get_config(&config);
    config.update_rate_ms = rate_ms;
    gnss->set_config(&config);
    
    return TELPLATFORM_OK;
}

bool telplatform_gnss_is_running(void) {
    const hal_gnss_ops_t* gnss = hal_loader_get_gnss_ops();
    if (!gnss) return false;
    
    return gnss->is_running();
}

/*============================================================================
 * GNSS Time API Implementation
 *============================================================================*/

telplatform_result_t telplatform_gnss_get_time(telplatform_gnss_time_t* time) {
    if (!time) {
        return TELPLATFORM_ERROR_INVALID_PARAM;
    }
    
    const hal_gnss_ops_t* gnss = hal_loader_get_gnss_ops();
    if (!gnss || !gnss->get_time) {
        return TELPLATFORM_ERROR_NOT_INIT;
    }
    
    hal_gnss_time_t hal_time;
    hal_error_t err = gnss->get_time(&hal_time);
    if (err != HAL_OK) {
        return (err == HAL_ERROR_NO_SIGNAL) ? TELPLATFORM_ERROR_NO_DATA : TELPLATFORM_ERROR;
    }
    
    /* Convert HAL time to API time */
    time->year = hal_time.year;
    time->month = hal_time.month;
    time->day = hal_time.day;
    time->hour = hal_time.hour;
    time->minute = hal_time.minute;
    time->second = hal_time.second;
    time->millisecond = hal_time.millisecond;
    time->nanosecond = hal_time.nanosecond;
    time->gps_week = hal_time.gps_week;
    time->gps_tow_ms = hal_time.gps_tow_ms;
    time->leap_seconds = hal_time.leap_seconds;
    time->leap_seconds_valid = hal_time.leap_seconds_valid;
    time->uncertainty_ns = hal_time.time_uncertainty_ns;
    time->source = (telplatform_time_source_t)hal_time.source;
    time->utc_valid = hal_time.utc_valid;
    time->gps_time_valid = hal_time.gps_time_valid;
    time->fully_resolved = hal_time.fully_resolved;
    
    return TELPLATFORM_OK;
}

telplatform_result_t telplatform_gnss_get_utc_time(telplatform_utc_time_t* utc) {
    if (!utc) {
        return TELPLATFORM_ERROR_INVALID_PARAM;
    }
    
    const hal_gnss_ops_t* gnss = hal_loader_get_gnss_ops();
    if (!gnss || !gnss->get_utc_time) {
        return TELPLATFORM_ERROR_NOT_INIT;
    }
    
    hal_utc_time_t hal_utc;
    hal_error_t err = gnss->get_utc_time(&hal_utc);
    if (err != HAL_OK) {
        return TELPLATFORM_ERROR;
    }
    
    utc->unix_time_s = hal_utc.unix_time_s;
    utc->unix_time_ns = hal_utc.unix_time_ns;
    utc->uncertainty_ns = hal_utc.uncertainty_ns;
    utc->source = (telplatform_time_source_t)hal_utc.source;
    utc->valid = hal_utc.valid;
    
    return TELPLATFORM_OK;
}

telplatform_result_t telplatform_gnss_get_gps_time(uint16_t* week, uint32_t* tow_ms) {
    const hal_gnss_ops_t* gnss = hal_loader_get_gnss_ops();
    if (!gnss || !gnss->get_gps_time) {
        return TELPLATFORM_ERROR_NOT_INIT;
    }
    
    hal_error_t err = gnss->get_gps_time(week, tow_ms);
    if (err != HAL_OK) {
        return (err == HAL_ERROR_NO_SIGNAL) ? TELPLATFORM_ERROR_NO_DATA : TELPLATFORM_ERROR;
    }
    
    return TELPLATFORM_OK;
}

telplatform_result_t telplatform_gnss_get_leap_seconds(int8_t* leap_seconds) {
    if (!leap_seconds) {
        return TELPLATFORM_ERROR_INVALID_PARAM;
    }
    
    const hal_gnss_ops_t* gnss = hal_loader_get_gnss_ops();
    if (!gnss || !gnss->get_leap_seconds) {
        return TELPLATFORM_ERROR_NOT_INIT;
    }
    
    hal_error_t err = gnss->get_leap_seconds(leap_seconds);
    if (err != HAL_OK) {
        return TELPLATFORM_ERROR;
    }
    
    return TELPLATFORM_OK;
}

telplatform_result_t telplatform_gnss_get_time_uncertainty(int64_t* uncertainty_ns) {
    if (!uncertainty_ns) {
        return TELPLATFORM_ERROR_INVALID_PARAM;
    }
    
    telplatform_gnss_time_t time;
    telplatform_result_t result = telplatform_gnss_get_time(&time);
    if (result != TELPLATFORM_OK) {
        return result;
    }
    
    *uncertainty_ns = time.uncertainty_ns;
    return TELPLATFORM_OK;
}

/* GPS epoch: January 6, 1980 00:00:00 UTC */
#define GPS_EPOCH_UNIX 315964800LL
#define SECONDS_PER_WEEK 604800LL

telplatform_result_t telplatform_gnss_gps_to_unix(
    uint16_t gps_week, 
    uint32_t gps_tow_ms, 
    int64_t* unix_time
) {
    if (!unix_time) {
        return TELPLATFORM_ERROR_INVALID_PARAM;
    }
    
    int64_t gps_seconds = (int64_t)gps_week * SECONDS_PER_WEEK + (gps_tow_ms / 1000);
    *unix_time = GPS_EPOCH_UNIX + gps_seconds;
    
    return TELPLATFORM_OK;
}

telplatform_result_t telplatform_gnss_unix_to_gps(
    int64_t unix_time, 
    uint16_t* gps_week, 
    uint32_t* gps_tow_ms
) {
    if (unix_time < GPS_EPOCH_UNIX) {
        return TELPLATFORM_ERROR_INVALID_PARAM;
    }
    
    int64_t gps_seconds = unix_time - GPS_EPOCH_UNIX;
    
    if (gps_week) {
        *gps_week = (uint16_t)(gps_seconds / SECONDS_PER_WEEK);
    }
    if (gps_tow_ms) {
        *gps_tow_ms = (uint32_t)((gps_seconds % SECONDS_PER_WEEK) * 1000);
    }
    
    return TELPLATFORM_OK;
}

/*============================================================================
 * Modem API Implementation
 *============================================================================*/

int telplatform_modem_init(void) {
    if (!s_initialized) return TELPLATFORM_ERROR_NOT_INIT;
    
    const hal_modem_ops_t* modem = hal_loader_get_modem_ops();
    if (!modem) return TELPLATFORM_ERROR;
    
    hal_modem_config_t config;
    hal_modem_config_init_default(&config);
    
    hal_error_t err = modem->init(&config);
    return (err == HAL_OK) ? TELPLATFORM_OK : TELPLATFORM_ERROR;
}

int telplatform_modem_deinit(void) {
    const hal_modem_ops_t* modem = hal_loader_get_modem_ops();
    if (!modem) return TELPLATFORM_ERROR;
    
    hal_error_t err = modem->deinit();
    return (err == HAL_OK) ? TELPLATFORM_OK : TELPLATFORM_ERROR;
}

int telplatform_modem_get_signal(telplatform_signal_info_t* signal) {
    if (!signal) return TELPLATFORM_ERROR_INVALID_PARAM;
    
    const hal_modem_ops_t* modem = hal_loader_get_modem_ops();
    if (!modem) return TELPLATFORM_ERROR;
    
    hal_signal_quality_t hal_signal;
    hal_error_t err = modem->get_signal_quality(&hal_signal);
    
    if (err != HAL_OK) return TELPLATFORM_ERROR;
    
    signal->rssi = hal_signal.rssi;
    signal->rsrp = hal_signal.rsrp;
    signal->rsrq = hal_signal.rsrq;
    signal->sinr = hal_signal.sinr;
    signal->rat = (telplatform_rat_t)hal_signal.rat;
    signal->valid = hal_signal.valid;
    
    return TELPLATFORM_OK;
}

int telplatform_modem_get_network_info(telplatform_network_info_t* info) {
    if (!info) return TELPLATFORM_ERROR_INVALID_PARAM;
    
    const hal_modem_ops_t* modem = hal_loader_get_modem_ops();
    if (!modem) return TELPLATFORM_ERROR;
    
    hal_network_info_t hal_info;
    hal_error_t err = modem->get_network_info(&hal_info);
    
    if (err != HAL_OK) return TELPLATFORM_ERROR;
    
    strncpy(info->operator_name, hal_info.operator_name, sizeof(info->operator_name) - 1);
    strncpy(info->mcc, hal_info.operator_mcc, sizeof(info->mcc) - 1);
    strncpy(info->mnc, hal_info.operator_mnc, sizeof(info->mnc) - 1);
    info->cell_id = hal_info.cell_id;
    info->tac = hal_info.tac;
    info->rat = (telplatform_rat_t)hal_info.rat;
    info->reg_state = (telplatform_reg_state_t)hal_info.reg_state;
    
    return TELPLATFORM_OK;
}

int telplatform_modem_get_info(telplatform_modem_info_t* info) {
    if (!info) return TELPLATFORM_ERROR_INVALID_PARAM;
    
    const hal_modem_ops_t* modem = hal_loader_get_modem_ops();
    if (!modem) return TELPLATFORM_ERROR;
    
    hal_modem_info_t hal_info;
    hal_error_t err = modem->get_info(&hal_info);
    
    if (err != HAL_OK) return TELPLATFORM_ERROR;
    
    strncpy(info->imei, hal_info.imei, sizeof(info->imei) - 1);
    strncpy(info->manufacturer, hal_info.manufacturer, sizeof(info->manufacturer) - 1);
    strncpy(info->model, hal_info.model, sizeof(info->model) - 1);
    strncpy(info->firmware, hal_info.firmware_version, sizeof(info->firmware) - 1);
    
    return TELPLATFORM_OK;
}

int telplatform_modem_get_sim_info(telplatform_sim_info_t* info) {
    if (!info) return TELPLATFORM_ERROR_INVALID_PARAM;
    
    const hal_modem_ops_t* modem = hal_loader_get_modem_ops();
    if (!modem) return TELPLATFORM_ERROR;
    
    hal_sim_info_t hal_info;
    hal_error_t err = modem->get_sim_info(&hal_info);
    
    if (err != HAL_OK) return TELPLATFORM_ERROR;
    
    strncpy(info->iccid, hal_info.iccid, sizeof(info->iccid) - 1);
    strncpy(info->imsi, hal_info.imsi, sizeof(info->imsi) - 1);
    strncpy(info->msisdn, hal_info.msisdn, sizeof(info->msisdn) - 1);
    
    return TELPLATFORM_OK;
}

int telplatform_modem_start_data(const telplatform_apn_config_t* apn) {
    const hal_modem_ops_t* modem = hal_loader_get_modem_ops();
    if (!modem) return TELPLATFORM_ERROR;
    
    hal_apn_config_t hal_apn;
    memset(&hal_apn, 0, sizeof(hal_apn));
    
    if (apn) {
        strncpy(hal_apn.apn, apn->apn, sizeof(hal_apn.apn) - 1);
        strncpy(hal_apn.username, apn->username, sizeof(hal_apn.username) - 1);
        strncpy(hal_apn.password, apn->password, sizeof(hal_apn.password) - 1);
    }
    
    hal_error_t err = modem->start_data_session(&hal_apn, 1);
    return (err == HAL_OK) ? TELPLATFORM_OK : TELPLATFORM_ERROR;
}

int telplatform_modem_stop_data(void) {
    const hal_modem_ops_t* modem = hal_loader_get_modem_ops();
    if (!modem) return TELPLATFORM_ERROR;
    
    hal_error_t err = modem->stop_data_session(1);
    return (err == HAL_OK) ? TELPLATFORM_OK : TELPLATFORM_ERROR;
}

int telplatform_modem_get_data_session(telplatform_data_session_t* session) {
    if (!session) return TELPLATFORM_ERROR_INVALID_PARAM;
    
    const hal_modem_ops_t* modem = hal_loader_get_modem_ops();
    if (!modem) return TELPLATFORM_ERROR;
    
    hal_data_session_info_t hal_session;
    hal_error_t err = modem->get_data_session_info(1, &hal_session);
    
    if (err != HAL_OK) return TELPLATFORM_ERROR;
    
    session->state = (telplatform_data_state_t)hal_session.state;
    strncpy(session->ip_addr, hal_session.ip_addr, sizeof(session->ip_addr) - 1);
    strncpy(session->gateway, hal_session.gateway, sizeof(session->gateway) - 1);
    strncpy(session->dns_primary, hal_session.dns_primary, sizeof(session->dns_primary) - 1);
    strncpy(session->dns_secondary, hal_session.dns_secondary, sizeof(session->dns_secondary) - 1);
    strncpy(session->interface_name, hal_session.interface_name, sizeof(session->interface_name) - 1);
    
    return TELPLATFORM_OK;
}

int telplatform_modem_register_data_callback(telplatform_data_callback_t callback, void* user_data) {
    const hal_modem_ops_t* modem = hal_loader_get_modem_ops();
    if (!modem) return TELPLATFORM_ERROR;
    
    s_data_callback = callback;
    s_data_callback_data = user_data;
    
    hal_modem_callbacks_t hal_callbacks = {
        .on_state_change = NULL,
        .on_network_change = NULL,
        .on_signal_change = NULL,
        .on_data_session_change = modem_data_adapter,
        .user_data = NULL
    };
    
    modem->set_callbacks(&hal_callbacks);
    
    return TELPLATFORM_OK;
}

int telplatform_modem_register_signal_callback(telplatform_signal_callback_t callback, void* user_data) {
    s_signal_callback = callback;
    s_signal_callback_data = user_data;
    return TELPLATFORM_OK;
}

int telplatform_modem_send_at(const char* command, char* response, size_t response_size, uint32_t timeout_ms) {
    if (!command || !response || response_size == 0) {
        return TELPLATFORM_ERROR_INVALID_PARAM;
    }
    
    const hal_modem_ops_t* modem = hal_loader_get_modem_ops();
    if (!modem) return TELPLATFORM_ERROR;
    
    hal_error_t err = modem->send_at_command(command, response, response_size, timeout_ms);
    return (err == HAL_OK) ? TELPLATFORM_OK : TELPLATFORM_ERROR;
}

/*============================================================================
 * SMS API Implementation
 *============================================================================*/

int telplatform_sms_init(void) {
    if (!s_initialized) return TELPLATFORM_ERROR_NOT_INIT;
    
    const hal_sms_ops_t* sms = hal_loader_get_sms_ops();
    if (!sms) return TELPLATFORM_ERROR;
    
    hal_sms_config_t config;
    hal_sms_config_init_default(&config);
    
    hal_error_t err = sms->init(&config);
    return (err == HAL_OK) ? TELPLATFORM_OK : TELPLATFORM_ERROR;
}

int telplatform_sms_deinit(void) {
    const hal_sms_ops_t* sms = hal_loader_get_sms_ops();
    if (!sms) return TELPLATFORM_ERROR;
    
    hal_error_t err = sms->deinit();
    return (err == HAL_OK) ? TELPLATFORM_OK : TELPLATFORM_ERROR;
}

int telplatform_sms_send_text(const char* destination, const char* text, uint32_t* message_id) {
    if (!destination || !text) return TELPLATFORM_ERROR_INVALID_PARAM;
    
    const hal_sms_ops_t* sms = hal_loader_get_sms_ops();
    if (!sms) return TELPLATFORM_ERROR;
    
    hal_error_t err = sms->send_text(destination, text, NULL, message_id);
    return (err == HAL_OK) ? TELPLATFORM_OK : TELPLATFORM_ERROR;
}

int telplatform_sms_send_pdu(const uint8_t* pdu, size_t pdu_len, uint32_t* message_id) {
    if (!pdu || pdu_len == 0) return TELPLATFORM_ERROR_INVALID_PARAM;
    
    const hal_sms_ops_t* sms = hal_loader_get_sms_ops();
    if (!sms) return TELPLATFORM_ERROR;
    
    hal_error_t err = sms->send_pdu(pdu, pdu_len, NULL, message_id);
    return (err == HAL_OK) ? TELPLATFORM_OK : TELPLATFORM_ERROR;
}

int telplatform_sms_read_message(uint32_t index, telplatform_sms_message_t* message) {
    if (!message) return TELPLATFORM_ERROR_INVALID_PARAM;
    
    const hal_sms_ops_t* sms = hal_loader_get_sms_ops();
    if (!sms) return TELPLATFORM_ERROR;
    
    hal_sms_message_t hal_msg;
    hal_error_t err = sms->read_message(index, &hal_msg);
    
    if (err != HAL_OK) return TELPLATFORM_ERROR;
    
    message->id = hal_msg.id;
    strncpy(message->address, hal_msg.address, sizeof(message->address) - 1);
    strncpy(message->text, hal_msg.text, sizeof(message->text) - 1);
    
    if (hal_msg.pdu_len > 0 && hal_msg.pdu_len <= sizeof(message->pdu)) {
        memcpy(message->pdu, hal_msg.pdu, hal_msg.pdu_len);
        message->pdu_len = hal_msg.pdu_len;
    }
    
    message->format = (hal_msg.format == HAL_SMS_FORMAT_TEXT) ?
                      TELPLATFORM_SMS_FORMAT_TEXT : TELPLATFORM_SMS_FORMAT_PDU;
    message->status = (telplatform_sms_status_t)hal_msg.status;
    message->timestamp = hal_msg.timestamp;
    
    return TELPLATFORM_OK;
}

int telplatform_sms_delete_message(uint32_t index) {
    const hal_sms_ops_t* sms = hal_loader_get_sms_ops();
    if (!sms) return TELPLATFORM_ERROR;
    
    hal_error_t err = sms->delete_message(index);
    return (err == HAL_OK) ? TELPLATFORM_OK : TELPLATFORM_ERROR;
}

int telplatform_sms_delete_all(telplatform_sms_status_t status) {
    const hal_sms_ops_t* sms = hal_loader_get_sms_ops();
    if (!sms) return TELPLATFORM_ERROR;
    
    hal_error_t err = sms->delete_all_messages((hal_sms_status_t)status);
    return (err == HAL_OK) ? TELPLATFORM_OK : TELPLATFORM_ERROR;
}

int telplatform_sms_get_storage_info(telplatform_sms_storage_t* storage) {
    if (!storage) return TELPLATFORM_ERROR_INVALID_PARAM;
    
    const hal_sms_ops_t* sms = hal_loader_get_sms_ops();
    if (!sms) return TELPLATFORM_ERROR;
    
    hal_sms_storage_info_t hal_storage;
    hal_error_t err = sms->get_storage_info(&hal_storage);
    
    if (err != HAL_OK) return TELPLATFORM_ERROR;
    
    storage->total_slots = hal_storage.total_slots;
    storage->used_slots = hal_storage.used_slots;
    
    return TELPLATFORM_OK;
}

int telplatform_sms_set_smsc(const char* smsc) {
    if (!smsc) return TELPLATFORM_ERROR_INVALID_PARAM;
    
    const hal_sms_ops_t* sms = hal_loader_get_sms_ops();
    if (!sms) return TELPLATFORM_ERROR;
    
    hal_error_t err = sms->set_smsc_address(smsc);
    return (err == HAL_OK) ? TELPLATFORM_OK : TELPLATFORM_ERROR;
}

int telplatform_sms_get_smsc(char* smsc, size_t size) {
    if (!smsc || size == 0) return TELPLATFORM_ERROR_INVALID_PARAM;
    
    const hal_sms_ops_t* sms = hal_loader_get_sms_ops();
    if (!sms) return TELPLATFORM_ERROR;
    
    hal_error_t err = sms->get_smsc_address(smsc, size);
    return (err == HAL_OK) ? TELPLATFORM_OK : TELPLATFORM_ERROR;
}

int telplatform_sms_register_rx_callback(telplatform_sms_rx_callback_t callback, void* user_data) {
    const hal_sms_ops_t* sms = hal_loader_get_sms_ops();
    if (!sms) return TELPLATFORM_ERROR;
    
    s_sms_rx_callback = callback;
    s_sms_rx_callback_data = user_data;
    
    hal_sms_callbacks_t hal_callbacks = {
        .on_receive = sms_receive_adapter,
        .on_send_complete = NULL,
        .on_delivery_report = NULL,
        .on_storage_full = NULL,
        .user_data = NULL
    };
    
    sms->set_callbacks(&hal_callbacks);
    
    return TELPLATFORM_OK;
}

int telplatform_sms_register_tx_callback(telplatform_sms_tx_callback_t callback, void* user_data) {
    s_sms_tx_callback = callback;
    s_sms_tx_callback_data = user_data;
    return TELPLATFORM_OK;
}

int telplatform_sms_unregister_callbacks(void) {
    const hal_sms_ops_t* sms = hal_loader_get_sms_ops();
    if (sms) {
        sms->clear_callbacks();
    }
    
    s_sms_rx_callback = NULL;
    s_sms_tx_callback = NULL;
    
    return TELPLATFORM_OK;
}
