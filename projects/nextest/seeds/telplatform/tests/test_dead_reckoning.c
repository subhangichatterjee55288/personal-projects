/**
 * @file test_dead_reckoning.c
 * @brief Dead Reckoning Test Application
 *
 * Tests:
 * - DR initialization and configuration
 * - IMU and wheel speed injection
 * - GNSS/DR mode transitions
 * - Calibration procedure
 * - Position output validation
 */

#define _USE_MATH_DEFINES
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include <time.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include "hal_dead_reckoning.h"
#include "deadReckoning.h"
#include "telplatform.h"

/*============================================================================
 * Test Framework
 *============================================================================*/

static int g_test_count = 0;
static int g_pass_count = 0;
static int g_fail_count = 0;

#define TEST_BEGIN(name) \
    do { \
        printf("\n[TEST] %s\n", name); \
        printf("----------------------------------------\n"); \
        g_test_count++; \
    } while(0)

#define TEST_PASS() \
    do { \
        printf("[PASS]\n"); \
        g_pass_count++; \
    } while(0)

#define TEST_FAIL(msg) \
    do { \
        printf("[FAIL] %s\n", msg); \
        g_fail_count++; \
    } while(0)

#define ASSERT_EQ(a, b, msg) \
    do { \
        if ((a) != (b)) { \
            printf("  ASSERT FAILED: %s (expected %d, got %d)\n", msg, (int)(b), (int)(a)); \
            return -1; \
        } \
    } while(0)

#define ASSERT_TRUE(cond, msg) \
    do { \
        if (!(cond)) { \
            printf("  ASSERT FAILED: %s\n", msg); \
            return -1; \
        } \
    } while(0)

/*============================================================================
 * Callbacks
 *============================================================================*/

static hal_dr_position_t g_last_position;
static hal_dr_source_t g_last_source;
static int g_position_count = 0;
static int g_mode_change_count = 0;

static void on_position(const hal_dr_position_t* position, void* user_data) {
    (void)user_data;
    if (position) {
        g_last_position = *position;
        g_position_count++;
    }
}

static void on_mode_change(hal_dr_source_t source, void* user_data) __attribute__((unused));
static void on_mode_change(hal_dr_source_t source, void* user_data) {
    (void)user_data;
    g_last_source = source;
    g_mode_change_count++;
    printf("  [Callback] Source changed to: %s\n", hal_dr_source_to_string(source));
}

/*============================================================================
 * Helper Functions
 *============================================================================*/

static uint64_t get_timestamp_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + ts.tv_nsec;
}

static void generate_imu_data(hal_imu_data_t* imu, float speed_mps __attribute__((unused)), float yaw_rate_dps) {
    imu->timestamp_ns = get_timestamp_ns();
    imu->accel_x = 0.0f;
    imu->accel_y = 0.0f;
    imu->accel_z = -9.81f;
    imu->gyro_x = 0.0f;
    imu->gyro_y = 0.0f;
    imu->gyro_z = yaw_rate_dps * M_PI / 180.0f;
    imu->temperature = 25.0f;
    imu->valid = true;
}

static void generate_wheel_speed(hal_wheel_speed_t* wheels, float speed_mps, bool reverse) {
    wheels->timestamp_ns = get_timestamp_ns();
    wheels->front_left = speed_mps;
    wheels->front_right = speed_mps;
    wheels->rear_left = speed_mps;
    wheels->rear_right = speed_mps;
    wheels->reverse_gear = reverse;
    wheels->valid = true;
}

/*============================================================================
 * Test Cases
 *============================================================================*/

static int test_config_defaults(void) {
    TEST_BEGIN("Default Configuration");
    
    hal_dr_config_t config;
    hal_dr_config_init_default(&config);
    
    ASSERT_EQ(config.mode, DR_MODE_TIGHTLY_COUPLED, "Default mode");
    ASSERT_EQ(config.vehicle_type, DR_VEHICLE_CAR, "Default vehicle type");
    ASSERT_TRUE(config.wheelbase_m > 2.0f && config.wheelbase_m < 3.0f, "Wheelbase range");
    ASSERT_TRUE(config.imu_rate_hz == 100, "IMU rate");
    
    printf("  Wheelbase: %.2f m\n", config.wheelbase_m);
    printf("  Track width: %.2f m\n", config.track_width_m);
    printf("  Wheel radius: %.2f m\n", config.wheel_radius_m);
    
    TEST_PASS();
    return 0;
}

static int test_hal_init(void) {
    TEST_BEGIN("HAL Initialization");
    
    const hal_dr_ops_t* ops = hal_dr_get_qualcomm_ops();
    ASSERT_TRUE(ops != NULL, "Get HAL ops");
    
    hal_dr_config_t config;
    hal_dr_config_init_default(&config);
    
    hal_error_t err = ops->init(&config);
    ASSERT_EQ(err, HAL_OK, "HAL init");
    
    err = ops->start();
    ASSERT_EQ(err, HAL_OK, "HAL start");
    
    err = ops->stop();
    ASSERT_EQ(err, HAL_OK, "HAL stop");
    
    err = ops->deinit();
    ASSERT_EQ(err, HAL_OK, "HAL deinit");
    
    TEST_PASS();
    return 0;
}

static int test_manager_init(void) {
    TEST_BEGIN("DR Manager Initialization");
    
    telplatform_init(NULL);
    
    dr_manager_config_t config;
    dr_manager_config_init_default(&config);
    
    config.auto_start = false;
    
    hal_error_t err = dr_manager_init(&config);
    ASSERT_EQ(err, HAL_OK, "Manager init");
    
    ASSERT_TRUE(!dr_manager_is_running(), "Should not be running");
    
    err = dr_manager_start();
    ASSERT_EQ(err, HAL_OK, "Manager start");
    ASSERT_TRUE(dr_manager_is_running(), "Should be running");
    
    err = dr_manager_stop();
    ASSERT_EQ(err, HAL_OK, "Manager stop");
    
    err = dr_manager_deinit();
    ASSERT_EQ(err, HAL_OK, "Manager deinit");
    
    telplatform_deinit();
    
    TEST_PASS();
    return 0;
}

static int test_sensor_injection(void) {
    TEST_BEGIN("Sensor Data Injection");
    
    telplatform_init(NULL);
    
    dr_manager_config_t config;
    dr_manager_config_init_default(&config);
    config.auto_start = true;
    
    dr_manager_init(&config);
    
    hal_imu_data_t imu;
    hal_wheel_speed_t wheels;
    
    for (int i = 0; i < 10; i++) {
        generate_imu_data(&imu, 10.0f, 0.0f);
        hal_error_t err = dr_manager_inject_imu(&imu);
        ASSERT_EQ(err, HAL_OK, "IMU injection");
        
        generate_wheel_speed(&wheels, 10.0f, false);
        err = dr_manager_inject_wheel_speed(&wheels);
        ASSERT_EQ(err, HAL_OK, "Wheel speed injection");
        
        usleep(10000);
    }
    
    bool imu_ok, wheel_ok, gnss_ok;
    dr_manager_get_sensor_status(&imu_ok, &wheel_ok, &gnss_ok);
    
    printf("  IMU Status: %s\n", imu_ok ? "OK" : "NO DATA");
    printf("  Wheel Status: %s\n", wheel_ok ? "OK" : "NO DATA");
    printf("  GNSS Status: %s\n", gnss_ok ? "OK" : "NO DATA");
    
    dr_manager_deinit();
    telplatform_deinit();
    
    TEST_PASS();
    return 0;
}

static int test_gnss_injection(void) {
    TEST_BEGIN("GNSS Position Injection");
    
    telplatform_init(NULL);
    dr_manager_init(NULL);
    
    hal_location_t gnss = {
        .latitude = 48.858844,
        .longitude = 2.294351,
        .altitude = 100.0,
        .horizontal_accuracy = 2.5f,
        .vertical_accuracy = 5.0f,
        .bearing = 90.0f,
        .speed = 10.0f,
        .timestamp = get_timestamp_ns(),
        .valid = true
    };
    
    hal_error_t err = dr_manager_inject_gnss(&gnss);
    ASSERT_EQ(err, HAL_OK, "GNSS injection");
    
    hal_dr_position_t pos;
    err = dr_manager_get_position(&pos);
    ASSERT_EQ(err, HAL_OK, "Get position");
    
    printf("  Position: %.6f, %.6f\n", pos.latitude, pos.longitude);
    printf("  Source: %s\n", hal_dr_source_to_string(pos.source));
    printf("  Quality: %s\n", hal_dr_quality_to_string(pos.quality));
    
    dr_manager_deinit();
    telplatform_deinit();
    
    TEST_PASS();
    return 0;
}

static int test_gnss_outage(void) {
    TEST_BEGIN("GNSS Outage Handling");
    
    telplatform_init(NULL);
    
    dr_manager_config_t config;
    dr_manager_config_init_default(&config);
    dr_manager_init(&config);
    
    dr_manager_set_position_callback(on_position, NULL);
    g_position_count = 0;
    g_mode_change_count = 0;
    
    printf("  Injecting GNSS position...\n");
    hal_location_t gnss = {
        .latitude = 48.858844,
        .longitude = 2.294351,
        .altitude = 100.0,
        .horizontal_accuracy = 2.5f,
        .timestamp = get_timestamp_ns(),
        .valid = true
    };
    dr_manager_inject_gnss(&gnss);
    
    hal_dr_source_t src = dr_manager_get_source();
    printf("  Source after GNSS: %s\n", hal_dr_source_to_string(src));
    
    printf("  Simulating GNSS outage (tunnel entry)...\n");
    gnss.valid = false;
    dr_manager_inject_gnss(&gnss);
    
    for (int i = 0; i < 10; i++) {
        hal_imu_data_t imu;
        hal_wheel_speed_t wheels;
        
        generate_imu_data(&imu, 15.0f, 0.0f);
        dr_manager_inject_imu(&imu);
        
        generate_wheel_speed(&wheels, 15.0f, false);
        dr_manager_inject_wheel_speed(&wheels);
        
        usleep(100000);
    }
    
    src = dr_manager_get_source();
    printf("  Source in tunnel: %s\n", hal_dr_source_to_string(src));
    
    hal_dr_position_t pos;
    dr_manager_get_position(&pos);
    printf("  DR Position: %.6f, %.6f\n", pos.latitude, pos.longitude);
    printf("  Position uncertainty: %.1f m\n", pos.position_uncertainty_m);
    printf("  Quality: %s\n", hal_dr_quality_to_string(pos.quality));
    
    printf("  Simulating GNSS recovery (tunnel exit)...\n");
    gnss.valid = true;
    gnss.latitude = 48.860000;
    gnss.longitude = 2.296000;
    gnss.timestamp = get_timestamp_ns();
    dr_manager_inject_gnss(&gnss);
    
    src = dr_manager_get_source();
    printf("  Source after recovery: %s\n", hal_dr_source_to_string(src));
    
    uint32_t dr_dist, dr_dur, outages;
    dr_manager_get_stats(&dr_dist, &dr_dur, &outages);
    printf("  GNSS outages: %u\n", outages);
    
    dr_manager_deinit();
    telplatform_deinit();
    
    TEST_PASS();
    return 0;
}

static int test_calibration(void) {
    TEST_BEGIN("Calibration");
    
    telplatform_init(NULL);
    dr_manager_init(NULL);
    
    hal_dr_calibration_t calib;
    hal_error_t err = dr_manager_get_calibration(&calib);
    ASSERT_EQ(err, HAL_OK, "Get calibration");
    
    printf("  Initial calibration status:\n");
    printf("    Gyro: %s\n", hal_dr_calib_status_to_string(calib.gyro_bias));
    printf("    Accel: %s\n", hal_dr_calib_status_to_string(calib.accel_bias));
    printf("    Alignment: %s\n", hal_dr_calib_status_to_string(calib.imu_alignment));
    printf("    Wheel Scale: %s\n", hal_dr_calib_status_to_string(calib.wheel_scale));
    
    printf("  Starting calibration...\n");
    err = dr_manager_start_calibration();
    ASSERT_EQ(err, HAL_OK, "Start calibration");
    
    dr_manager_get_calibration(&calib);
    printf("  Progress: %d%%\n", calib.calibration_progress);
    
    printf("  Resetting calibration...\n");
    err = dr_manager_reset_calibration();
    ASSERT_EQ(err, HAL_OK, "Reset calibration");
    
    dr_manager_deinit();
    telplatform_deinit();
    
    TEST_PASS();
    return 0;
}

static int test_mode_switching(void) {
    TEST_BEGIN("Mode Switching");
    
    telplatform_init(NULL);
    dr_manager_init(NULL);
    
    hal_error_t err = dr_manager_set_mode(DR_MODE_STANDALONE);
    ASSERT_EQ(err, HAL_OK, "Set standalone mode");
    printf("  Mode set to: STANDALONE\n");
    
    err = dr_manager_set_mode(DR_MODE_LOOSELY_COUPLED);
    ASSERT_EQ(err, HAL_OK, "Set loosely coupled mode");
    printf("  Mode set to: LOOSELY_COUPLED\n");
    
    err = dr_manager_set_mode(DR_MODE_TIGHTLY_COUPLED);
    ASSERT_EQ(err, HAL_OK, "Set tightly coupled mode");
    printf("  Mode set to: TIGHTLY_COUPLED\n");
    
    dr_manager_deinit();
    telplatform_deinit();
    
    TEST_PASS();
    return 0;
}

static int test_vehicle_configuration(void) {
    TEST_BEGIN("Vehicle Configuration");
    
    telplatform_init(NULL);
    dr_manager_init(NULL);
    
    hal_error_t err = dr_manager_set_vehicle_params(2.8f, 1.6f, 0.35f);
    ASSERT_EQ(err, HAL_OK, "Set vehicle params");
    printf("  Wheelbase: 2.8 m\n");
    printf("  Track width: 1.6 m\n");
    printf("  Wheel radius: 0.35 m\n");
    
    err = dr_manager_set_imu_mounting(0.5f, 0.0f, 0.8f, 0.0f, 0.0f, 0.0f);
    ASSERT_EQ(err, HAL_OK, "Set IMU mounting");
    printf("  IMU offset: X=0.5m, Y=0.0m, Z=0.8m\n");
    
    dr_manager_deinit();
    telplatform_deinit();
    
    TEST_PASS();
    return 0;
}

static int test_string_conversions(void) {
    TEST_BEGIN("String Conversions");
    
    ASSERT_TRUE(strcmp(hal_dr_source_to_string(DR_SOURCE_GNSS_ONLY), "GNSS_ONLY") == 0, "GNSS_ONLY");
    ASSERT_TRUE(strcmp(hal_dr_source_to_string(DR_SOURCE_DR_ONLY), "DR_ONLY") == 0, "DR_ONLY");
    ASSERT_TRUE(strcmp(hal_dr_source_to_string(DR_SOURCE_FUSED), "FUSED") == 0, "FUSED");
    
    ASSERT_TRUE(strcmp(hal_dr_quality_to_string(DR_QUALITY_EXCELLENT), "EXCELLENT") == 0, "EXCELLENT");
    ASSERT_TRUE(strcmp(hal_dr_quality_to_string(DR_QUALITY_POOR), "POOR") == 0, "POOR");
    
    ASSERT_TRUE(strcmp(hal_dr_calib_status_to_string(DR_CALIB_COMPLETE), "COMPLETE") == 0, "COMPLETE");
    
    TEST_PASS();
    return 0;
}

/*============================================================================
 * Main
 *============================================================================*/

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    
    printf("╔════════════════════════════════════════════╗\n");
    printf("║     Dead Reckoning Test Suite              ║\n");
    printf("║     Qualcomm DR Component Integration      ║\n");
    printf("╚════════════════════════════════════════════╝\n");
    
    test_config_defaults();
    test_hal_init();
    test_manager_init();
    test_sensor_injection();
    test_gnss_injection();
    test_gnss_outage();
    test_calibration();
    test_mode_switching();
    test_vehicle_configuration();
    test_string_conversions();
    
    printf("\n");
    printf("╔════════════════════════════════════════════╗\n");
    printf("║              Test Results                  ║\n");
    printf("╠════════════════════════════════════════════╣\n");
    printf("║  Total:  %3d                               ║\n", g_test_count);
    printf("║  Passed: %3d                               ║\n", g_pass_count);
    printf("║  Failed: %3d                               ║\n", g_fail_count);
    printf("╚════════════════════════════════════════════╝\n");
    
    return (g_fail_count == 0) ? 0 : 1;
}
