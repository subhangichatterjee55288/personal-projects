/**
 * @file telplatform_dr.h
 * @brief Dead Reckoning C API
 *
 * Provides dead reckoning functionality for position estimation
 * when GNSS signals are unavailable (tunnels, urban canyons, parking).
 */

#ifndef TELPLATFORM_DR_H
#define TELPLATFORM_DR_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * Types
 *============================================================================*/

typedef enum {
    TELPLATFORM_DR_MODE_STANDALONE,         /* DR only */
    TELPLATFORM_DR_MODE_LOOSELY_COUPLED,    /* Position-level fusion */
    TELPLATFORM_DR_MODE_TIGHTLY_COUPLED,    /* Measurement-level fusion */
} telplatform_dr_mode_t;

typedef enum {
    TELPLATFORM_DR_VEHICLE_CAR,
    TELPLATFORM_DR_VEHICLE_TRUCK,
    TELPLATFORM_DR_VEHICLE_MOTORCYCLE,
    TELPLATFORM_DR_VEHICLE_PEDESTRIAN,
} telplatform_dr_vehicle_t;

typedef enum {
    TELPLATFORM_DR_SOURCE_GNSS,             /* Pure GNSS */
    TELPLATFORM_DR_SOURCE_DR,               /* Pure dead reckoning */
    TELPLATFORM_DR_SOURCE_FUSED,            /* GNSS+DR fusion */
} telplatform_dr_source_t;

typedef enum {
    TELPLATFORM_DR_QUALITY_UNKNOWN,
    TELPLATFORM_DR_QUALITY_POOR,
    TELPLATFORM_DR_QUALITY_FAIR,
    TELPLATFORM_DR_QUALITY_GOOD,
    TELPLATFORM_DR_QUALITY_EXCELLENT,
} telplatform_dr_quality_t;

typedef enum {
    TELPLATFORM_DR_CALIB_NOT_STARTED,
    TELPLATFORM_DR_CALIB_IN_PROGRESS,
    TELPLATFORM_DR_CALIB_COMPLETE,
    TELPLATFORM_DR_CALIB_FAILED,
} telplatform_dr_calib_status_t;

/*============================================================================
 * Data Structures
 *============================================================================*/

typedef struct {
    telplatform_dr_mode_t mode;
    telplatform_dr_vehicle_t vehicle_type;
    
    /* Vehicle geometry */
    float wheelbase_m;
    float track_width_m;
    float wheel_radius_m;
    
    /* IMU mounting */
    float imu_offset_x_m;
    float imu_offset_y_m;
    float imu_offset_z_m;
    float imu_yaw_deg;
    float imu_pitch_deg;
    float imu_roll_deg;
    
    /* Sensor rates */
    uint32_t imu_rate_hz;
    uint32_t wheel_rate_hz;
    
    /* Calibration file path */
    const char* calibration_file;
    
} telplatform_dr_config_t;

typedef struct {
    uint64_t timestamp_ns;
    float accel_x;                  /* Forward (m/s^2) */
    float accel_y;                  /* Left (m/s^2) */
    float accel_z;                  /* Up (m/s^2) */
    float gyro_x;                   /* Roll rate (rad/s) */
    float gyro_y;                   /* Pitch rate (rad/s) */
    float gyro_z;                   /* Yaw rate (rad/s) */
    float temperature;
    bool valid;
} telplatform_imu_data_t;

typedef struct {
    uint64_t timestamp_ns;
    float front_left_mps;
    float front_right_mps;
    float rear_left_mps;
    float rear_right_mps;
    bool reverse;
    bool valid;
} telplatform_wheel_speed_t;

typedef struct {
    uint64_t timestamp_ns;
    
    /* Position */
    double latitude;
    double longitude;
    double altitude;
    
    /* Velocity */
    float speed_mps;
    float heading_deg;
    float velocity_north_mps;
    float velocity_east_mps;
    
    /* Attitude */
    float pitch_deg;
    float roll_deg;
    
    /* Uncertainty */
    float position_uncertainty_m;
    float heading_uncertainty_deg;
    
    /* Status */
    telplatform_dr_source_t source;
    telplatform_dr_quality_t quality;
    bool gnss_available;
    uint32_t dr_distance_m;
    
    bool valid;
} telplatform_dr_position_t;

typedef struct {
    telplatform_dr_calib_status_t gyro;
    telplatform_dr_calib_status_t accel;
    telplatform_dr_calib_status_t alignment;
    telplatform_dr_calib_status_t wheel_scale;
    
    float gyro_bias_x;
    float gyro_bias_y;
    float gyro_bias_z;
    float accel_bias_x;
    float accel_bias_y;
    float accel_bias_z;
    float wheel_scale_factor;
    
    uint8_t progress_percent;
    uint32_t distance_m;
} telplatform_dr_calibration_t;

/*============================================================================
 * Callbacks
 *============================================================================*/

typedef void (*telplatform_dr_position_callback_t)(
    const telplatform_dr_position_t* position,
    void* user_data
);

typedef void (*telplatform_dr_source_callback_t)(
    telplatform_dr_source_t source,
    void* user_data
);

/*============================================================================
 * API Functions
 *============================================================================*/

/**
 * @brief Initialize dead reckoning
 *
 * @param config Configuration (NULL for defaults)
 * @return 0 on success, negative on error
 */
int telplatform_dr_init(const telplatform_dr_config_t* config);

/**
 * @brief Deinitialize dead reckoning
 *
 * @return 0 on success
 */
int telplatform_dr_deinit(void);

/**
 * @brief Start dead reckoning
 *
 * @return 0 on success
 */
int telplatform_dr_start(void);

/**
 * @brief Stop dead reckoning
 *
 * @return 0 on success
 */
int telplatform_dr_stop(void);

/**
 * @brief Check if DR is running
 *
 * @return true if running
 */
bool telplatform_dr_is_running(void);

/**
 * @brief Get current position
 *
 * @param position Output position
 * @return 0 on success
 */
int telplatform_dr_get_position(telplatform_dr_position_t* position);

/**
 * @brief Register position callback
 *
 * @param callback Position update callback
 * @param user_data User data
 * @return 0 on success
 */
int telplatform_dr_set_position_callback(telplatform_dr_position_callback_t callback,
                                          void* user_data);

/**
 * @brief Register source change callback
 *
 * @param callback Source change callback
 * @param user_data User data
 * @return 0 on success
 */
int telplatform_dr_set_source_callback(telplatform_dr_source_callback_t callback,
                                        void* user_data);

/**
 * @brief Inject IMU data
 *
 * @param imu IMU measurement
 * @return 0 on success
 */
int telplatform_dr_inject_imu(const telplatform_imu_data_t* imu);

/**
 * @brief Inject wheel speed data
 *
 * @param wheels Wheel speed measurement
 * @return 0 on success
 */
int telplatform_dr_inject_wheel_speed(const telplatform_wheel_speed_t* wheels);

/**
 * @brief Get calibration status
 *
 * @param calibration Output calibration status
 * @return 0 on success
 */
int telplatform_dr_get_calibration(telplatform_dr_calibration_t* calibration);

/**
 * @brief Start calibration
 *
 * @return 0 on success
 */
int telplatform_dr_start_calibration(void);

/**
 * @brief Save calibration
 *
 * @param path File path (NULL for default)
 * @return 0 on success
 */
int telplatform_dr_save_calibration(const char* path);

/**
 * @brief Load calibration
 *
 * @param path File path (NULL for default)
 * @return 0 on success
 */
int telplatform_dr_load_calibration(const char* path);

/**
 * @brief Set DR mode
 *
 * @param mode Coupling mode
 * @return 0 on success
 */
int telplatform_dr_set_mode(telplatform_dr_mode_t mode);

/**
 * @brief Set vehicle parameters
 *
 * @param wheelbase Wheelbase (m)
 * @param track_width Track width (m)
 * @param wheel_radius Wheel radius (m)
 * @return 0 on success
 */
int telplatform_dr_set_vehicle_params(float wheelbase, float track_width,
                                       float wheel_radius);

/**
 * @brief Get sensor status
 *
 * @param imu_ok IMU receiving data
 * @param wheel_ok Wheel speed receiving
 * @param gnss_ok GNSS available
 * @return 0 on success
 */
int telplatform_dr_get_sensor_status(bool* imu_ok, bool* wheel_ok, bool* gnss_ok);

/**
 * @brief Get current position source
 *
 * @return Current source
 */
telplatform_dr_source_t telplatform_dr_get_source(void);

/**
 * @brief Get position quality
 *
 * @return Current quality
 */
telplatform_dr_quality_t telplatform_dr_get_quality(void);

/**
 * @brief Convert source to string
 *
 * @param source Source type
 * @return Source name
 */
const char* telplatform_dr_source_to_string(telplatform_dr_source_t source);

/**
 * @brief Convert quality to string
 *
 * @param quality Quality level
 * @return Quality name
 */
const char* telplatform_dr_quality_to_string(telplatform_dr_quality_t quality);

/**
 * @brief Initialize default configuration
 *
 * @param config Configuration to initialize
 */
void telplatform_dr_config_init_default(telplatform_dr_config_t* config);

#ifdef __cplusplus
}
#endif

#endif /* TELPLATFORM_DR_H */
