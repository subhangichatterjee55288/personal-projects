/**
 * @file telplatform.h
 * @brief Main header for Telematics Platform C API
 *
 * Include this header to access all telematics platform functionality.
 */

#ifndef TELPLATFORM_H
#define TELPLATFORM_H

#include "telplatform_gnss.h"
#include "telplatform_modem.h"
#include "telplatform_sms.h"

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * Platform Information
 *============================================================================*/

#define TELPLATFORM_VERSION_MAJOR   1
#define TELPLATFORM_VERSION_MINOR   0
#define TELPLATFORM_VERSION_PATCH   0

typedef enum {
    TELPLATFORM_VENDOR_UNKNOWN      = 0,
    TELPLATFORM_VENDOR_QUALCOMM     = 1,
    TELPLATFORM_VENDOR_MEDIATEK     = 2,
} telplatform_vendor_t;

/*============================================================================
 * Platform Initialization
 *============================================================================*/

/**
 * @brief Initialize the telematics platform
 *
 * This must be called before using any other platform functions.
 * Loads configuration and initializes the appropriate vendor HAL.
 *
 * @param config_path Path to configuration file (NULL for default)
 * @return TELPLATFORM_OK on success
 */
int telplatform_init(const char* config_path);

/**
 * @brief Deinitialize the telematics platform
 *
 * Releases all resources and shuts down all subsystems.
 *
 * @return TELPLATFORM_OK on success
 */
int telplatform_deinit(void);

/**
 * @brief Get the active vendor
 *
 * @return Active vendor
 */
telplatform_vendor_t telplatform_get_vendor(void);

/**
 * @brief Get platform version string
 *
 * @param version Output buffer
 * @param size Buffer size
 * @return TELPLATFORM_OK on success
 */
int telplatform_get_version(char* version, size_t size);

/**
 * @brief Check if platform is initialized
 *
 * @return true if initialized
 */
bool telplatform_is_initialized(void);

#ifdef __cplusplus
}
#endif

#endif /* TELPLATFORM_H */
