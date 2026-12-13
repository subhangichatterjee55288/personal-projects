/**
 * @file telplatform_gnss.h
 * @brief Standard C API for GNSS functionality
 *
 * This header provides a standard C interface for GNSS operations,
 * suitable for non-Legato applications and external integration.
 */

#ifndef TELPLATFORM_GNSS_H
#define TELPLATFORM_GNSS_H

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
    TELPLATFORM_OK                  = 0,
    TELPLATFORM_ERROR               = -1,
    TELPLATFORM_ERROR_INVALID_PARAM = -2,
    TELPLATFORM_ERROR_NOT_INIT      = -3,
    TELPLATFORM_ERROR_NO_DATA       = -4,
    TELPLATFORM_ERROR_TIMEOUT       = -5,
} telplatform_result_t;

typedef struct {
    double latitude;
    double longitude;
    double altitude;
    float horizontal_accuracy;
    float vertical_accuracy;
    float speed;
    float bearing;
    uint64_t timestamp;
    bool valid;
} telplatform_location_t;

typedef struct {
    uint16_t svid;
    uint8_t constellation;
    float elevation;
    float azimuth;
    float cn0;
    bool used_in_fix;
} telplatform_satellite_t;

typedef struct {
    uint8_t num_satellites;
    telplatform_satellite_t satellites[64];
} telplatform_satellite_status_t;

typedef void (*telplatform_gnss_callback_t)(const telplatform_location_t* location, void* user_data);

/*============================================================================
 * GNSS Time Structures
 *============================================================================*/

typedef enum {
    TELPLATFORM_TIME_SOURCE_UNKNOWN = 0,
    TELPLATFORM_TIME_SOURCE_GNSS    = 1,
    TELPLATFORM_TIME_SOURCE_NETWORK = 2,
    TELPLATFORM_TIME_SOURCE_NTP     = 3,
} telplatform_time_source_t;

typedef struct {
    /* UTC time components */
    uint16_t year;              /* Year (e.g., 2026) */
    uint8_t  month;             /* Month (1-12) */
    uint8_t  day;               /* Day of month (1-31) */
    uint8_t  hour;              /* Hour (0-23) */
    uint8_t  minute;            /* Minute (0-59) */
    uint8_t  second;            /* Second (0-59) */
    uint32_t millisecond;       /* Millisecond (0-999) */
    uint32_t nanosecond;        /* Nanosecond (0-999999999) */
    
    /* GPS time */
    uint16_t gps_week;          /* GPS week number */
    uint32_t gps_tow_ms;        /* Time of week (milliseconds) */
    
    /* Leap seconds */
    int8_t   leap_seconds;      /* Current UTC-GPS offset */
    bool     leap_seconds_valid;
    
    /* Accuracy */
    int64_t  uncertainty_ns;    /* Time uncertainty in nanoseconds */
    telplatform_time_source_t source;
    
    /* Validity flags */
    bool     utc_valid;
    bool     gps_time_valid;
    bool     fully_resolved;
    
} telplatform_gnss_time_t;

typedef struct {
    int64_t  unix_time_s;       /* Seconds since 1970-01-01 00:00:00 UTC */
    uint32_t unix_time_ns;      /* Nanosecond fraction */
    int64_t  uncertainty_ns;    /* Time uncertainty */
    telplatform_time_source_t source;
    bool     valid;
} telplatform_utc_time_t;

typedef void (*telplatform_gnss_time_callback_t)(const telplatform_gnss_time_t* time, void* user_data);

/*============================================================================
 * GNSS Configuration
 *============================================================================*/

typedef struct {
    uint32_t update_rate_ms;
    float min_accuracy_m;
    bool enable_gps;
    bool enable_glonass;
    bool enable_galileo;
    bool enable_beidou;
} telplatform_gnss_config_t;

/*============================================================================
 * GNSS API
 *============================================================================*/

/**
 * @brief Initialize GNSS subsystem
 *
 * @param config Configuration (NULL for defaults)
 * @return TELPLATFORM_OK on success
 */
telplatform_result_t telplatform_gnss_init(const telplatform_gnss_config_t* config);

/**
 * @brief Deinitialize GNSS subsystem
 *
 * @return TELPLATFORM_OK on success
 */
telplatform_result_t telplatform_gnss_deinit(void);

/**
 * @brief Start GNSS positioning
 *
 * @return TELPLATFORM_OK on success
 */
telplatform_result_t telplatform_gnss_start(void);

/**
 * @brief Stop GNSS positioning
 *
 * @return TELPLATFORM_OK on success
 */
telplatform_result_t telplatform_gnss_stop(void);

/**
 * @brief Get current position
 *
 * @param location Output location structure
 * @return TELPLATFORM_OK on success, TELPLATFORM_ERROR_NO_DATA if no fix
 */
telplatform_result_t telplatform_gnss_get_position(telplatform_location_t* location);

/**
 * @brief Get last known position
 *
 * @param location Output location structure
 * @return TELPLATFORM_OK on success
 */
telplatform_result_t telplatform_gnss_get_last_position(telplatform_location_t* location);

/**
 * @brief Get satellite information
 *
 * @param status Output satellite status
 * @return TELPLATFORM_OK on success
 */
telplatform_result_t telplatform_gnss_get_satellites(telplatform_satellite_status_t* status);

/**
 * @brief Register position callback
 *
 * @param callback Callback function
 * @param user_data User data passed to callback
 * @return TELPLATFORM_OK on success
 */
telplatform_result_t telplatform_gnss_register_callback(telplatform_gnss_callback_t callback, void* user_data);

/**
 * @brief Unregister position callback
 *
 * @return TELPLATFORM_OK on success
 */
telplatform_result_t telplatform_gnss_unregister_callback(void);

/**
 * @brief Set update rate
 *
 * @param rate_ms Update rate in milliseconds
 * @return TELPLATFORM_OK on success
 */
telplatform_result_t telplatform_gnss_set_update_rate(uint32_t rate_ms);

/**
 * @brief Check if GNSS is running
 *
 * @return true if running
 */
bool telplatform_gnss_is_running(void);

/*============================================================================
 * GNSS Time API
 *============================================================================*/

/**
 * @brief Get accurate GNSS time
 *
 * Returns the current time as received from GNSS satellites.
 * GNSS time is typically accurate to within 50 nanoseconds.
 *
 * @param time Output time structure
 * @return TELPLATFORM_OK on success, TELPLATFORM_ERROR_NO_DATA if no time fix
 */
telplatform_result_t telplatform_gnss_get_time(telplatform_gnss_time_t* time);

/**
 * @brief Get UTC time from GNSS
 *
 * Convenience function to get just the UTC timestamp.
 *
 * @param utc Output UTC time structure
 * @return TELPLATFORM_OK on success
 */
telplatform_result_t telplatform_gnss_get_utc_time(telplatform_utc_time_t* utc);

/**
 * @brief Get GPS time (week and time-of-week)
 *
 * GPS time is a continuous time scale without leap seconds.
 *
 * @param week Output: GPS week number (since Jan 6, 1980)
 * @param tow_ms Output: Time of week in milliseconds
 * @return TELPLATFORM_OK on success
 */
telplatform_result_t telplatform_gnss_get_gps_time(uint16_t* week, uint32_t* tow_ms);

/**
 * @brief Get current leap seconds (GPS-UTC offset)
 *
 * @param leap_seconds Output: Current leap second count
 * @return TELPLATFORM_OK on success
 */
telplatform_result_t telplatform_gnss_get_leap_seconds(int8_t* leap_seconds);

/**
 * @brief Register time update callback
 *
 * @param callback Callback function for time updates
 * @param user_data User data passed to callback
 * @return TELPLATFORM_OK on success
 */
telplatform_result_t telplatform_gnss_register_time_callback(
    telplatform_gnss_time_callback_t callback, 
    void* user_data
);

/**
 * @brief Get time uncertainty in nanoseconds
 *
 * @param uncertainty_ns Output: Time uncertainty
 * @return TELPLATFORM_OK on success
 */
telplatform_result_t telplatform_gnss_get_time_uncertainty(int64_t* uncertainty_ns);

/**
 * @brief Convert GPS time to Unix timestamp
 *
 * @param gps_week GPS week number
 * @param gps_tow_ms Time of week in milliseconds
 * @param unix_time Output: Unix timestamp in seconds
 * @return TELPLATFORM_OK on success
 */
telplatform_result_t telplatform_gnss_gps_to_unix(
    uint16_t gps_week, 
    uint32_t gps_tow_ms, 
    int64_t* unix_time
);

/**
 * @brief Convert Unix timestamp to GPS time
 *
 * @param unix_time Unix timestamp in seconds
 * @param gps_week Output: GPS week number
 * @param gps_tow_ms Output: Time of week in milliseconds
 * @return TELPLATFORM_OK on success
 */
telplatform_result_t telplatform_gnss_unix_to_gps(
    int64_t unix_time, 
    uint16_t* gps_week, 
    uint32_t* gps_tow_ms
);

#ifdef __cplusplus
}
#endif

#endif /* TELPLATFORM_GNSS_H */
