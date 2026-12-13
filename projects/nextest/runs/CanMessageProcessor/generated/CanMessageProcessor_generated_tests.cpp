// NexTest v5.0 — Auto-generated
// Source:     CanMessageProcessor.cpp
// Generated:  2026-08-05 01:24:45
// Functions:  7 total | Exact:7 Pattern:0 LLM:0 Failed:0
// Time:       0s | ~5min saved
// ============================================================
#include "CanMessageProcessor.cpp"


// ── processIncomingFrame                     [ASIL=unknown cx=4 src=exact] [0.0s]
UNIT_TEST(processIncomingFrame)
{
    // NominalCase
    ASSERT_NO_THROW({
        VehicleFaultStatus status = processIncomingFrame(MockFrame(9, ENGINE_STAT_ID));
        ASSERT_EQ(status, VehicleFaultStatus::CRITICAL_ERROR);
    });
}

UNIT_TEST(processIncomingFrame)
{
    // ZeroInput
    ASSERT_NO_THROW({
        VehicleFaultStatus status = processIncomingFrame(MockFrame(8, WHEEL_SPEED_ID));
        ASSERT_NE(status, VehicleFaultStatus::CRITICAL_ERROR);
    });
}

UNIT_TEST(processIncomingFrame)
{
    // BoundaryMax
    ASSERT_NO_THROW({
        VehicleFaultStatus status = processIncomingFrame(MockFrame(9, ENGINE_STAT_ID));
        ASSERT_EQ(status, VehicleFaultStatus::CRITICAL_ERROR);
    });
}

UNIT_TEST(processIncomingFrame)
{
    // NegativeInput
    ASSERT_NO_THROW({
        VehicleFaultStatus status = processIncomingFrame(MockFrame(-1, ENGINE_STAT_ID));
        ASSERT_NE(status, VehicleFaultStatus::CRITICAL_ERROR);
    });
}


// ── getEngineRpm                             [ASIL=unknown cx=1 src=exact] [0.0s]
NOMINAL_CASE(getEngineRpm)
{
    ASSERT_EQ(getEngineRpm(), 1500);
}

ZERO_INPUT(getEngineRpm)
{
    ASSERT_EQ(getEngineRpm(), 0);
}

BOUNDARY_MAX(getEngineRpm)
{
    ASSERT_GT(getEngineRpm(), std::numeric_limits<int>::max());
}

NEGATIVE_INPUT(getEngineRpm)
{
    ASSERT_FALSE(getEngineRpm() < 0);
}


// ── getVehicleSpeedKph                       [ASIL=unknown cx=1 src=exact] [0.0s]
NOMINAL_CASE:
UNIT_TEST(getVehicleSpeedKph)
{
    ASSERT_EQ(getVehicleSpeedKph(), 100.0);
}

ZERO_INPUT:
UNIT_TEST(getVehicleSpeedKph)
{
    ASSERT_NE(getVehicleSpeedKph(), 0.0);
}

BOUNDARY_MAX:
UNIT_TEST(getVehicleSpeedKph)
{
    double maxValue = std::numeric_limits<double>::max();
    ASSERT_LE(getVehicleSpeedKph(), maxValue);
}

NEGATIVE_INPUT:
UNIT_TEST(getVehicleSpeedKph)
{
    ASSERT_FALSE(std::isnan(getVehicleSpeedKph()));
}


// ── getFaultStatus                           [ASIL=D cx=1 src=exact] [0.0s]
UNIT_TEST(getFaultStatus, NominalCase)
{
    // Verify that a previously set fault status is correctly returned
    FaultHandler handler;
    int expectedValue = 42;
    handler.setFault(expectedValue);
    ASSERT_EQ(handler.getFault(), expectedValue);
}

UNIT_TEST(getFaultStatus, ZeroInput)
{
    // Verify that zero/default fault status is returned when no fault is set
    FaultHandler handler;
    int expectedValue = 0;
    ASSERT_EQ(handler.getFault(), expectedValue);
}

UNIT_TEST(getFaultStatus, BoundaryMax)
{
    // Verify that maximum representable fault code is returned correctly (ASIL boundary check)
    FaultHandler handler;
    int maxBound = INT_MAX;
    handler.setFault(maxBound);
    ASSERT_EQ(handler.getFault(), maxBound);
}

UNIT_TEST(getFaultStatus, NegativeInput)
{
    // Verify that negative fault codes are returned without corruption (fault safety, ASIL-C/D)
    FaultHandler handler;
    int expectedValue = -1;
    handler.setFault(-expectedValue);
    ASSERT_EQ(handler.getFault(), expectedValue);
}

// Additional test for fault out-of-range safety (ASIL-D)
UNIT_TEST(getFaultStatus, FaultOutOfRange)
{
    // Verify that an error is thrown when setting a fault code outside the valid range
    FaultHandler handler;
    int invalidValue = INT_MIN + 1;
    ASSERT_THROW(handler.setFault(invalidValue), std::out_of_range);
}


// ── parseEngineStatus                        [ASIL=B cx=2 src=exact] [0.0s]
UNIT_TEST(parseEngineStatus)
{
    // NominalCase
    ASSERT_EQ(parseEngineStatus({10, 25}), 3.125);
}

UNIT_TEST(parseEngineStatus)
{
    // ZeroInput
    ASSERT_EQ(parseEngineStatus({0, 0}), 0.0f);
}

UNIT_TEST(parseEngineStatus)
{
    // BoundaryMax
    uint16_t maxValue = std::numeric_limits<uint16_t>::max();
    ASSERT_NEAR(parseEngineStatus({maxValue, 25}), std::numeric_limits<float>::infinity(), 0.001f);
}

UNIT_TEST(parseEngineStatus)
{
    // NegativeInput
    uint16_t negativeValue = static_cast<uint16_t>(-1);
    ASSERT_NEAR(parseEngineStatus({negativeValue, 25}), -0.0f, 0.001f);
}


// ── parseWheelSpeeds                         [ASIL=B cx=3 src=exact] [0.0s]
UNIT_TEST(parseWheelSpeeds)
{
    // NominalCase
    uint8_t wheelSpeed1 = 50;
    uint8_t wheelSpeed2 = 60;
    ASSERT_NEAR(parseWheelSpeeds({wheelSpeed1, wheelSpeed2}), (static_cast<float>(wheelSpeed1) + static_cast<float>(wheelSpeed2)) / 2.0f, 0.001f);
}

UNIT_TEST(parseWheelSpeeds)
{
    // ZeroInput
    uint8_t wheelSpeed1 = 0;
    uint8_t wheelSpeed2 = 0;
    ASSERT_EQ(parseWheelSpeeds({wheelSpeed1, wheelSpeed2}), 0.0f);
}

UNIT_TEST(parseWheelSpeeds)
{
    // BoundaryMax
    uint8_t maxValue = std::numeric_limits<uint8_t>::max();
    ASSERT_NEAR(parseWheelSpeeds({maxValue, 25}), (static_cast<float>(maxValue) + static_cast<float>(25)) / 2.0f, 0.001f);
}

UNIT_TEST(parseWheelSpeeds)
{
    // NegativeInput
    uint8_t negativeSpeed = static_cast<uint8_t>(-1);
    ASSERT_NEAR(parseWheelSpeeds({negativeSpeed, 25}), (static_cast<float>(negativeSpeed) + static_cast<float>(25)) / 2.0f, 0.001f);


// ── main                                     [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(Main, ProcessEngineFrame)
{
    CanMessageProcessor processor;

    std::cout << "--- Initializing Automotive CAN ECU Processor ---" << std::endl;

    CanFrame engine_frame;
    engine_frame.id = CanMessageProcessor::ENGINE_STAT_ID;
    engine_frame.dlc = 2;
    engine_frame.data = {0x3A, 0x98, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

    ASSERT_EQ(processor.processIncomingFrame(engine_frame), expectedEngineRpm);
}

UNIT_TEST(Main, ProcessSpeedFrame)
{
    CanMessageProcessor processor;

    std::cout << "--- Initializing Automotive CAN ECU Processor ---" << std::endl;

    CanFrame speed_frame;
    speed_frame.id = CanMessageProcessor::WHEEL_SPEED_ID;
    speed_frame.dlc = 2;
    speed_frame.data = {0x50, 0x54, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

    ASSERT_EQ(processor.processIncomingFrame(speed_frame), expectedVehicleSpeedKph);
}

UNIT_TEST(Main, ZeroInput)
{
    CanMessageProcessor processor;

    std::cout << "--- Initializing Automotive CAN ECU Processor ---" << std::endl;

    CanFrame empty_frame; // Empty frame with no data

    ASSERT_NO_THROW(processor.processIncomingFrame(empty_frame));
}

UNIT_TEST(Main, BoundaryMax)
{
    CanMessageProcessor processor;

    std::cout << "--- Initializing Automotive CAN ECU Processor ---" << std::endl;

    CanFrame max_dlc_frame; // Frame with maximum DLC value (8 bytes)
    max_dlc_frame.id = CanMessageProcessor::ENGINE_STAT_ID;
    max_dlc_frame.dlc = 8;
    std::vector<uint8_t> data(8, 0xFF); // All bytes set to maximum value (0xFF)

    ASSERT_NEAR(processor.processIncomingFrame(max_dlc_frame), expectedEngineRpm, tolerance);
}

UNIT_TEST(Main, NegativeInput)
{
    CanMessageProcessor processor;

    std::cout << "--- Initializing Automotive CAN ECU Processor ---" << std::endl;

    CanFrame negative_id_frame; // Frame with a negative ID value (should be invalid)
    negative_id_frame.id = -1;
    negative_id_frame.dlc = 2;
    negative_id_frame.data = {0x3A, 0x98};

    ASSERT_THROW(processor.processIncomingFrame(negative_id_frame), std::invalid_argument);
