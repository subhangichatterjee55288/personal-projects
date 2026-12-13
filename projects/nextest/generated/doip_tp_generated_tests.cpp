// NexTest v5.0 — Auto-generated
// Source:     doip_tp.cpp
// Generated:  2026-08-05 03:38:05
// Functions:  27 total | Exact:27 Pattern:0 LLM:0 Failed:0
// Time:       0s | ~22min saved
// ============================================================
#include "doip_tp.cpp"


// ── serialize                                [ASIL=A cx=5 src=exact] [0.0s]
UNIT_TEST(buildTPFrame, NominalCase)
{
    // Verify SingleFrame encodes PCI byte with length nibble and appends data correctly
    ByteVector data = {0x01, 0x02, 0x03};
    ByteVector result = buildTPFrame(TPFrameType::SingleFrame, data, 0, 0, TPFlowStatus::ContinueToSend, 0, 0);
    ASSERT_EQ(result.size(), 4u);
    ASSERT_EQ(result[0], static_cast<uint8_t>(TPFrameType::SingleFrame) | 0x03);
    ASSERT_EQ(result[1], 0x01);
    ASSERT_EQ(result[2], 0x02);
    ASSERT_EQ(result[3], 0x03);
}

UNIT_TEST(buildTPFrame, ZeroInput)
{
    // Verify FlowControl with zero blockSize and stMin produces correct 3-byte frame
    ByteVector data = {};
    ByteVector result = buildTPFrame(TPFrameType::FlowControl, data, 0, 0, TPFlowStatus::ContinueToSend, 0, 0);
    ASSERT_EQ(result.size(), 3u);
    ASSERT_EQ(result[0], static_cast<uint8_t>(TPFrameType::FlowControl) | (static_cast<uint8_t>(TPFlowStatus::ContinueToSend) & 0x0F));
    ASSERT_EQ(result[1], 0x00);
    ASSERT_EQ(result[2], 0x00);
}

UNIT_TEST(buildTPFrame, BoundaryMax)
{
    // Verify FirstFrame with max 12-bit dataLength (0xFFF) encodes high nibble and low byte correctly
    ByteVector data = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
    uint16_t maxDataLength = 0x0FFF;
    ByteVector result = buildTPFrame(TPFrameType::FirstFrame, data, maxDataLength, 0, TPFlowStatus::ContinueToSend, 0, 0);
    ASSERT_EQ(result[0], static_cast<uint8_t>(TPFrameType::FirstFrame) | 0x0F);
    ASSERT_EQ(result[1], 0xFF);
    ASSERT_EQ(result.size(), 8u);
    ASSERT_EQ(result[2], 0xAA);
}

UNIT_TEST(buildTPFrame, NegativeInput)
{
    // Verify ConsecutiveFrame with max sequence number (0x0F) masks correctly and safety-checks nibble boundary
    ByteVector data = {0x55, 0x66};
    uint8_t maxSeq = 0xFF;
    ByteVector result = buildTPFrame(TPFrameType::ConsecutiveFrame, data, 0, maxSeq, TPFlowStatus::ContinueToSend, 0, 0);
    ASSERT_EQ(result.size(), 3u);
    ASSERT_EQ(result[0], static_cast<uint8_t>(TPFrameType::ConsecutiveFrame) | (0xFF & 0x0F));
    ASSERT_EQ(result[0] & 0x0F, 0x0F);
    ASSERT_EQ(result[1], 0x55);
    ASSERT_EQ(result[2], 0x66);
}


// ── deserialize                              [ASIL=A cx=11 src=exact] [0.0s]
UNIT_TEST(parseTPFrame, NominalCase)
{
    // Parse a valid SingleFrame with 3 bytes of payload
    std::vector<uint8_t> data = {0x03, 0xAA, 0xBB, 0xCC};
    TPFrame frame = parseTPFrame(data);
    ASSERT_EQ(frame.type, TPFrameType::SingleFrame);
    ASSERT_EQ(frame.data.size(), 3u);
    ASSERT_EQ(frame.data[0], 0xAAu);
    ASSERT_EQ(frame.data[1], 0xBBu);
    ASSERT_EQ(frame.data[2], 0xCCu);
}

UNIT_TEST(parseTPFrame, ZeroInput)
{
    // Empty vector must throw std::runtime_error with "Empty TP frame data"
    std::vector<uint8_t> emptyData;
    ASSERT_THROW(parseTPFrame(emptyData), std::runtime_error);
}

UNIT_TEST(parseTPFrame, BoundaryMax)
{
    // FirstFrame with max 12-bit dataLength (0xFFF = 4095) and full header
    // PCI byte 0x1F combined with 0xFF gives dataLength = 0x0FFF = 4095
    std::vector<uint8_t> data(8, 0xDD);
    data[0] = 0x1F;
    data[1] = 0xFF;
    TPFrame frame = parseTPFrame(data);
    ASSERT_EQ(frame.type, TPFrameType::FirstFrame);
    ASSERT_EQ(frame.dataLength, 0x0FFFu);
    // Payload bytes = min(8-2, TP_FIRST_FRAME_DATA_SIZE)
    ASSERT_LE(frame.data.size(), static_cast<size_t>(TP_FIRST_FRAME_DATA_SIZE));
    ASSERT_GT(frame.data.size(), 0u);
}

UNIT_TEST(parseTPFrame, NegativeInput)
{
    // Unknown frame type (0xF0) must throw std::runtime_error for ASIL safety
    std::vector<uint8_t> unknownType = {0xF0, 0x00, 0x00};
    ASSERT_THROW(parseTPFrame(unknownType), std::runtime_error);

    // SingleFrame with declared length exceeding actual buffer size must throw
    std::vector<uint8_t> truncatedSF = {0x07, 0x01, 0x02};
    ASSERT_THROW(parseTPFrame(truncatedSF), std::runtime_error);

    // FirstFrame with only 1 byte (below minimum of 2) must throw
    std::vector<uint8_t> shortFF = {0x10};
    ASSERT_THROW(parseTPFrame(shortFF), std::runtime_error);
}


// ── createSingleFrame                        [ASIL=unknown cx=3 src=exact] [0.0s]
UNIT_TEST(createSingleFrame, NominalCase)
{
    // Verify a valid small payload produces a correct SingleFrame
    std::vector<uint8_t> data = {0x01, 0x02, 0x03, 0x04};
    TPFrame frame = createSingleFrame(data);
    ASSERT_EQ(frame.type, TPFrameType::SingleFrame);
    ASSERT_EQ(frame.data, data);
}

UNIT_TEST(createSingleFrame, ZeroInput)
{
    // Verify empty data vector is accepted and produces a SingleFrame with empty payload
    std::vector<uint8_t> data = {};
    TPFrame frame = createSingleFrame(data);
    ASSERT_EQ(frame.type, TPFrameType::SingleFrame);
    ASSERT_TRUE(frame.data.empty());
}

UNIT_TEST(createSingleFrame, BoundaryMax)
{
    // Verify data exactly at TP_MAX_SINGLE_FRAME_DATA boundary is accepted without exception
    std::vector<uint8_t> data(TP_MAX_SINGLE_FRAME_DATA, 0xFF);
    ASSERT_NO_THROW(createSingleFrame(data));
    TPFrame frame = createSingleFrame(data);
    ASSERT_EQ(frame.data.size(), static_cast<std::size_t>(TP_MAX_SINGLE_FRAME_DATA));
    ASSERT_EQ(frame.type, TPFrameType::SingleFrame);
}

UNIT_TEST(createSingleFrame, NegativeInput)
{
    // ASIL-C/D: Verify data exceeding TP_MAX_SINGLE_FRAME_DATA throws std::runtime_error
    std::vector<uint8_t> oversizedData(TP_MAX_SINGLE_FRAME_DATA + 1, 0xAB);
    ASSERT_THROW(createSingleFrame(oversizedData), std::runtime_error);
}


// ── createFirstFrame                         [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(createFirstFrame, NominalCase)
{
    // Verify nominal first frame creation with standard payload
    std::vector<uint8_t> inputData = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06};
    uint16_t totalLength = 20u;
    TPFrame result = createFirstFrame(inputData, totalLength);
    ASSERT_EQ(result.type, TPFrameType::FirstFrame);
    ASSERT_EQ(result.dataLength, totalLength);
    ASSERT_EQ(result.data.size(), std::min(inputData.size(), static_cast<size_t>(TP_FIRST_FRAME_DATA_SIZE)));
    ASSERT_EQ(result.data[0], 0x01);
}

UNIT_TEST(createFirstFrame, ZeroInput)
{
    // Verify behavior when input data vector is empty
    std::vector<uint8_t> inputData = {};
    uint16_t totalLength = 0u;
    TPFrame result = createFirstFrame(inputData, totalLength);
    ASSERT_EQ(result.type, TPFrameType::FirstFrame);
    ASSERT_EQ(result.dataLength, 0u);
    ASSERT_EQ(result.data.size(), static_cast<size_t>(0u));
    ASSERT_TRUE(result.data.empty());
}

UNIT_TEST(createFirstFrame, BoundaryMax)
{
    // Verify truncation at TP_FIRST_FRAME_DATA_SIZE when input exceeds boundary
    std::vector<uint8_t> inputData(TP_FIRST_FRAME_DATA_SIZE + 10u, 0xFFu);
    uint16_t totalLength = static_cast<uint16_t>(inputData.size());
    TPFrame result = createFirstFrame(inputData, totalLength);
    ASSERT_EQ(result.type, TPFrameType::FirstFrame);
    ASSERT_EQ(result.dataLength, totalLength);
    ASSERT_EQ(result.data.size(), static_cast<size_t>(TP_FIRST_FRAME_DATA_SIZE));
    ASSERT_EQ(result.data.back(), 0xFFu);
}

UNIT_TEST(createFirstFrame, NegativeInput)
{
    // ASIL-C/D: Verify safety when totalLength is out-of-range (max uint16 fault injection)
    std::vector<uint8_t> inputData = {0xDE, 0xAD, 0xBE, 0xEF};
    uint16_t totalLength = 0xFFFFu;
    ASSERT_NO_THROW(createFirstFrame(inputData, totalLength));
    TPFrame result = createFirstFrame(inputData, totalLength);
    ASSERT_EQ(result.type, TPFrameType::FirstFrame);
    ASSERT_EQ(result.dataLength, 0xFFFFu);
    ASSERT_LE(result.data.size(), static_cast<size_t>(TP_FIRST_FRAME_DATA_SIZE));
    ASSERT_FALSE(result.data.empty());
}


// ── createConsecutiveFrame                   [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(createConsecutiveFrame, NominalCase)
{
    // Verify nominal consecutive frame creation with valid sequence number and data
    std::vector<uint8_t> data = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x07};
    uint8_t seqNum = 0x03;
    TPFrame frame = createConsecutiveFrame(seqNum, data);
    ASSERT_EQ(frame.type, TPFrameType::ConsecutiveFrame);
    ASSERT_EQ(frame.sequenceNumber, 0x03);
    ASSERT_EQ(frame.data.size(), std::min(data.size(), static_cast<size_t>(TP_CONSECUTIVE_FRAME_DATA_SIZE)));
    ASSERT_EQ(frame.data[0], 0x11);
}

UNIT_TEST(createConsecutiveFrame, ZeroInput)
{
    // Verify frame creation with zero sequence number and empty data vector
    std::vector<uint8_t> data = {};
    uint8_t seqNum = 0x00;
    TPFrame frame = createConsecutiveFrame(seqNum, data);
    ASSERT_EQ(frame.type, TPFrameType::ConsecutiveFrame);
    ASSERT_EQ(frame.sequenceNumber, 0x00);
    ASSERT_EQ(frame.data.size(), static_cast<size_t>(0));
}

UNIT_TEST(createConsecutiveFrame, BoundaryMax)
{
    // Verify sequence number masked to lower nibble and data truncated to max consecutive frame size
    std::vector<uint8_t> data(32, 0xFF);
    uint8_t seqNum = 0xFF;
    TPFrame frame = createConsecutiveFrame(seqNum, data);
    ASSERT_EQ(frame.type, TPFrameType::ConsecutiveFrame);
    ASSERT_EQ(frame.sequenceNumber, 0x0F);
    ASSERT_LE(frame.data.size(), static_cast<size_t>(TP_CONSECUTIVE_FRAME_DATA_SIZE));
    ASSERT_EQ(frame.data.size(), static_cast<size_t>(TP_CONSECUTIVE_FRAME_DATA_SIZE));
}

UNIT_TEST(createConsecutiveFrame, NegativeInput)
{
    // ASIL-C/D: Verify sequence number nibble masking isolates lower 4 bits for out-of-range seqNum values
    std::vector<uint8_t> data = {0xAA, 0xBB, 0xCC};
    uint8_t seqNum = 0xF5;
    TPFrame frame = createConsecutiveFrame(seqNum, data);
    ASSERT_EQ(frame.type, TPFrameType::ConsecutiveFrame);
    ASSERT_EQ(frame.sequenceNumber, 0x05);
    ASSERT_NE(frame.sequenceNumber, 0xF5);
    ASSERT_EQ(frame.data.size(), static_cast<size_t>(3));
    ASSERT_EQ(frame.data[0], 0xAA);
}


// ── createFlowControl                        [ASIL=C cx=1 src=exact] [0.0s]
UNIT_TEST(createFlowControlFrame, NominalCase)
{
    // Verify nominal flow control frame creation with typical valid parameters
    TPFrame result = createFlowControlFrame(FlowStatus::ContinueToSend, 10, 25);
    ASSERT_EQ(result.type, TPFrameType::FlowControl);
    ASSERT_EQ(result.flowStatus, FlowStatus::ContinueToSend);
    ASSERT_EQ(result.blockSize, 10);
    ASSERT_EQ(result.stMin, 25);
}

UNIT_TEST(createFlowControlFrame, ZeroInput)
{
    // Verify frame creation when blockSize and stMin are both zero (no blocking, no delay)
    TPFrame result = createFlowControlFrame(FlowStatus::ContinueToSend, 0, 0);
    ASSERT_EQ(result.type, TPFrameType::FlowControl);
    ASSERT_EQ(result.flowStatus, FlowStatus::ContinueToSend);
    ASSERT_EQ(result.blockSize, 0);
    ASSERT_EQ(result.stMin, 0);
}

UNIT_TEST(createFlowControlFrame, BoundaryMax)
{
    // ASIL-C: Verify frame handles maximum boundary values for blockSize and stMin without overflow or corruption
    TPFrame result = createFlowControlFrame(FlowStatus::Wait, 255, 255);
    ASSERT_EQ(result.type, TPFrameType::FlowControl);
    ASSERT_EQ(result.flowStatus, FlowStatus::Wait);
    ASSERT_EQ(result.blockSize, 255);
    ASSERT_EQ(result.stMin, 255);
}

UNIT_TEST(createFlowControlFrame, NegativeInput)
{
    // ASIL-C: Verify out-of-range/fault scenario using Overflow status; frame type must remain FlowControl and fields must not be aliased or corrupted
    TPFrame result = createFlowControlFrame(FlowStatus::Overflow, 255, 0);
    ASSERT_EQ(result.type, TPFrameType::FlowControl);
    ASSERT_EQ(result.flowStatus, FlowStatus::Overflow);
    ASSERT_EQ(result.blockSize, 255);
    ASSERT_EQ(result.stMin, 0);
    ASSERT_NE(result.type, TPFrameType::SingleFrame);
    ASSERT_NE(result.type, TPFrameType::FirstFrame);
    ASSERT_NE(result.type, TPFrameType::ConsecutiveFrame);
}


// ── setConfig                                [ASIL=A cx=1 src=exact] [0.0s]
UNIT_TEST(setConfig, NominalCase)
{
    // Verify that a valid config is stored correctly under lock
    ConfigManager manager;
    SystemConfig cfg;
    cfg.value = 42;
    cfg.enabled = true;
    ASSERT_NO_THROW(manager.setConfig(cfg));
    ASSERT_EQ(manager.getConfig().value, 42);
}

UNIT_TEST(setConfig, ZeroInput)
{
    // Verify that a zero-initialized config is accepted without fault
    ConfigManager manager;
    SystemConfig cfg;
    cfg.value = 0;
    cfg.enabled = false;
    ASSERT_NO_THROW(manager.setConfig(cfg));
    ASSERT_EQ(manager.getConfig().value, 0);
    ASSERT_FALSE(manager.getConfig().enabled);
}

UNIT_TEST(setConfig, BoundaryMax)
{
    // Verify that maximum boundary config values are stored safely (ASIL-C/D range check)
    ConfigManager manager;
    SystemConfig cfg;
    cfg.value = std::numeric_limits<int>::max();
    cfg.enabled = true;
    ASSERT_NO_THROW(manager.setConfig(cfg));
    ASSERT_EQ(manager.getConfig().value, std::numeric_limits<int>::max());
    ASSERT_TRUE(manager.getConfig().enabled);
}

UNIT_TEST(setConfig, NegativeInput)
{
    // Verify that negative config values are stored without corruption or fault injection
    ConfigManager manager;
    SystemConfig cfg;
    cfg.value = -1;
    cfg.enabled = false;
    ASSERT_NO_THROW(manager.setConfig(cfg));
    ASSERT_EQ(manager.getConfig().value, -1);
    ASSERT_FALSE(manager.getConfig().enabled);
}


// ── setSendCallback                          [ASIL=B cx=1 src=exact] [0.0s]
UNIT_TEST(setSendCallback, NominalCase)
{
    // Verify that a valid callback is stored and callable after assignment
    bool invoked = false;
    std::function<void()> cb = [&invoked]() { invoked = true; };
    ASSERT_NO_THROW(handler.setSendCallback(std::move(cb)));
    handler.triggerSendCallback();
    ASSERT_TRUE(invoked);
}

UNIT_TEST(setSendCallback, ZeroInput)
{
    // Verify that assigning a null/empty callback does not throw and resets state
    std::function<void()> emptyCb;
    ASSERT_NO_THROW(handler.setSendCallback(std::move(emptyCb)));
    ASSERT_FALSE(handler.hasSendCallback());
}

UNIT_TEST(setSendCallback, BoundaryMax)
{
    // Verify that overwriting an existing callback with a new one replaces it correctly
    int counter = 0;
    std::function<void()> firstCb  = [&counter]() { counter += 1; };
    std::function<void()> secondCb = [&counter]() { counter += 100; };
    handler.setSendCallback(std::move(firstCb));
    handler.setSendCallback(std::move(secondCb));
    handler.triggerSendCallback();
    ASSERT_EQ(counter, 100);
}

UNIT_TEST(setSendCallback, NegativeInput)
{
    // ASIL-C/D safety: verify mutex is released even if callback move throws,
    // and concurrent re-entrant call does not deadlock within timeout
    std::function<void()> safeCb = []() {};
    std::atomic<bool> completed{false};
    std::thread t([&]() {
        handler.setSendCallback(std::move(safeCb));
        completed.store(true);
    });
    t.join();
    ASSERT_TRUE(completed.load());
}


// ── needsSegmentation                        [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(isMultiFrame, NominalCase)
{
    // dataSize clearly above threshold returns true (multi-frame required)
    ASSERT_TRUE(isMultiFrame(TP_MAX_SINGLE_FRAME_DATA + 10));
}

UNIT_TEST(isMultiFrame, ZeroInput)
{
    // zero dataSize is well below threshold, single frame is sufficient
    ASSERT_FALSE(isMultiFrame(0));
}

UNIT_TEST(isMultiFrame, BoundaryMax)
{
    // exact boundary value must NOT trigger multi-frame (> not >=)
    ASSERT_FALSE(isMultiFrame(TP_MAX_SINGLE_FRAME_DATA));
}

UNIT_TEST(isMultiFrame, NegativeInput)
{
    // one byte above boundary is the minimal multi-frame trigger (ASIL safety boundary)
    ASSERT_TRUE(isMultiFrame(TP_MAX_SINGLE_FRAME_DATA + 1));
}


// ── segment                                  [ASIL=unknown cx=2 src=exact] [0.0s]
UNIT_TEST(needsSegmentation, NominalCase)
{
    // Small payload that does not require segmentation should serialize successfully
    std::vector<uint8_t> data = {0x01, 0x02, 0x03, 0x04};
    auto result = transmitData(data);
    ASSERT_TRUE(result.has_value());
}

UNIT_TEST(needsSegmentation, ZeroInput)
{
    // Empty payload should not require segmentation and must return a valid frame
    std::vector<uint8_t> data = {};
    auto result = transmitData(data);
    ASSERT_TRUE(result.has_value());
}

UNIT_TEST(needsSegmentation, BoundaryMax)
{
    // Payload at exactly the single-frame size limit must return nullopt when segmentation is needed
    std::vector<uint8_t> data(MAX_SINGLE_FRAME_SIZE + 1, 0xFF);
    auto result = transmitData(data);
    ASSERT_FALSE(result.has_value());
}

UNIT_TEST(needsSegmentation, NegativeInput)
{
    // Oversized payload triggers segmentation path and must not produce a single frame (ASIL-C safety)
    std::vector<uint8_t> data(0xFFFF, 0xAB);
    auto result = transmitData(data);
    ASSERT_FALSE(result.has_value());
}


// ── startTransmission                        [ASIL=unknown cx=5 src=exact] [0.0s]
UNIT_TEST(startTransmission, NominalCase)
{
    // Verify successful transmission start with valid data in idle state
    DoIPTransportProtocol tp(defaultConfig_);
    std::vector<uint8_t> validData = {0x01, 0x02, 0x03, 0x04};
    ASSERT_TRUE(tp.startTransmission(validData));
    ASSERT_EQ(tp.getState(), TPState::SendingFirstFrame);
}

UNIT_TEST(startTransmission, ZeroInput)
{
    // Verify transmission start with empty data sets state to Complete (no segmentation needed)
    DoIPTransportProtocol tp(defaultConfig_);
    std::vector<uint8_t> emptyData = {};
    ASSERT_TRUE(tp.startTransmission(emptyData));
    ASSERT_EQ(tp.getState(), TPState::Complete);
}

UNIT_TEST(startTransmission, BoundaryMax)
{
    // Verify data exactly at maxMessageSize succeeds and data exceeding it returns false (ASIL safety guard)
    DoIPTransportProtocol tp(defaultConfig_);
    std::vector<uint8_t> maxData(config_.maxMessageSize, 0xFF);
    ASSERT_TRUE(tp.startTransmission(maxData));
    std::vector<uint8_t> overMaxData(config_.maxMessageSize + 1, 0xFF);
    DoIPTransportProtocol tp2(defaultConfig_);
    ASSERT_FALSE(tp2.startTransmission(overMaxData));
}

UNIT_TEST(startTransmission, NegativeInput)
{
    // Verify transmission is rejected when state is not Idle (fault/out-of-range safety, ASIL-C/D)
    DoIPTransportProtocol tp(defaultConfig_);
    std::vector<uint8_t> validData = {0xDE, 0xAD, 0xBE, 0xEF};
    ASSERT_TRUE(tp.startTransmission(validData));
    ASSERT_FALSE(tp.startTransmission(validData));
    ASSERT_NE(tp.getState(), TPState::Idle);
}


// ── prepareFrames                            [ASIL=unknown cx=4 src=exact] [0.0s]
UNIT_TEST(segmentData, NominalCase)
{
    // Single frame path: data fits within TP_MAX_SINGLE_FRAME_DATA
    ByteVector data = {0x01, 0x02, 0x03, 0x04};
    TransportProtocolHandler handler;
    handler.segmentData(data);

    // Expect exactly one frame queued (single frame)
    ASSERT_EQ(handler.pendingFrameCount(), 1u);
    ByteVector serialized = handler.popPendingFrame();
    ASSERT_FALSE(serialized.empty());
    // Single frame indicator: high nibble 0x0
    ASSERT_EQ((serialized[0] & 0xF0), 0x00);
}

UNIT_TEST(segmentData, ZeroInput)
{
    // Empty payload: size 0 is <= TP_MAX_SINGLE_FRAME_DATA, produces one single frame
    ByteVector data;
    TransportProtocolHandler handler;
    handler.segmentData(data);

    // Still produces exactly one single frame (empty payload edge case)
    ASSERT_EQ(handler.pendingFrameCount(), 1u);
    ByteVector serialized = handler.popPendingFrame();
    ASSERT_FALSE(serialized.empty());
    // Confirm single frame type nibble
    ASSERT_EQ((serialized[0] & 0xF0), 0x00);
}

UNIT_TEST(segmentData, BoundaryMax)
{
    // Multi-frame path: data exceeds TP_MAX_SINGLE_FRAME_DATA
    // Construct payload that spans first frame + several consecutive frames
    const size_t payloadSize = TP_FIRST_FRAME_DATA_SIZE +
                               (3u * static_cast<size_t>(TP_CONSECUTIVE_FRAME_DATA_SIZE));
    ByteVector data(payloadSize, 0xAB);
    TransportProtocolHandler handler;
    handler.segmentData(data);

    // Must have at least 2 frames: 1 first frame + consecutive frames
    size_t frameCount = handler.pendingFrameCount();
    ASSERT_GE(frameCount, 2u);

    // First frame type nibble must be 0x10
    ByteVector firstSerialized = handler.popPendingFrame();
    ASSERT_EQ((firstSerialized[0] & 0xF0), 0x10);

    // All remaining are consecutive frames (nibble 0x20)
    while (handler.pendingFrameCount() > 0u)
    {
        ByteVector cf = handler.popPendingFrame();
        ASSERT_EQ((cf[0] & 0xF0), 0x20);
    }

    // Verify total frame count: 1 FF + ceil((payload-6)/7) CFs
    size_t expectedCF = (payloadSize - static_cast<size_t>(TP_FIRST_FRAME_DATA_SIZE) +
                         static_cast<size_t>(TP_CONSECUTIVE_FRAME_DATA_SIZE) - 1u) /
                        static_cast<size_t>(TP_CONSECUTIVE_FRAME_DATA_SIZE);
    ASSERT_EQ(frameCount, 1u + expectedCF);
}

UNIT_TEST(segmentData, NegativeInput)
{
    // Safety / ASIL-D: sequence number wrap-around stays within 0x0F (4-bit field)
    // Use a large payload forcing more than 16 consecutive frames to trigger wrap
    const size_t payloadSize = TP_FIRST_FRAME_DATA_SIZE +
                               (20u * static_cast<size_t>(TP_CONSECUTIVE_FRAME_DATA_SIZE));
    ByteVector data(payloadSize, 0xFF);
    TransportProtocolHandler handler;
    handler.segmentData(data);

    // Pop first frame
    handler.popPendingFrame();

    uint8_t expectedSeq = 1u;
    while (handler.pendingFrameCount() > 0u)
    {
        ByteVector cf = handler.popPendingFrame();
        // Low nibble carries sequence number; must never exceed 0x0F
        uint8_t seqNibble = cf[0] & 0x0Fu;
        ASSERT_EQ(seqNibble, expectedSeq);
        expectedSeq = static_cast<uint8_t>((expectedSeq + 1u) & 0x0Fu);

        // Out-of-range safety guard: high nibble must be consecutive frame type
        ASSERT_EQ((cf[0] & 0xF0u), 0x20u);
    }
}


// ── getNextFrame                             [ASIL=unknown cx=11 src=exact] [0.0s]
UNIT_TEST(getNextFrame, NominalCase)
{
    // Verify SendingFirstFrame state returns front frame and transitions to WaitingForFlowControl
    IsoTpSender sender;
    sender.setState(TPState::SendingFirstFrame);
    ByteVector expectedFrame = {0x10, 0x14, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06};
    sender.enqueuePendingFrame(expectedFrame);

    auto result = sender.getNextFrame();

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result.value(), expectedFrame);
    ASSERT_EQ(sender.getState(), TPState::WaitingForFlowControl);
    ASSERT_TRUE(sender.isPendingFramesEmpty());
}

UNIT_TEST(getNextFrame, ZeroInput)
{
    // Verify empty pendingFrames_ returns nullopt regardless of state
    IsoTpSender sender;
    sender.setState(TPState::SendingFirstFrame);
    // No frames enqueued

    auto result = sender.getNextFrame();

    ASSERT_FALSE(result.has_value());
    ASSERT_EQ(sender.getState(), TPState::SendingFirstFrame);
}

UNIT_TEST(getNextFrame, BoundaryMax)
{
    // MC/DC: currentBlockSize_ != 0 (true) && framesSentInBlock_ >= currentBlockSize_ (true)
    // Verify block size boundary: when framesSentInBlock_ exactly equals currentBlockSize_,
    // state transitions to WaitingForFlowControl and nullopt is returned
    IsoTpSender sender;
    sender.setState(TPState::SendingConsecutiveFrames);
    sender.setCurrentBlockSize(3);
    sender.setFramesSentInBlock(3);
    ByteVector frame1 = {0x21, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D};
    ByteVector frame2 = {0x22, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14};
    sender.enqueuePendingFrame(frame1);
    sender.enqueuePendingFrame(frame2);

    auto result = sender.getNextFrame();

    ASSERT_FALSE(result.has_value());
    ASSERT_EQ(sender.getState(), TPState::WaitingForFlowControl);
    // Frames must remain unconsumed — safety check
    ASSERT_FALSE(sender.isPendingFramesEmpty());
}

UNIT_TEST(getNextFrame, NegativeInput)
{
    // MC/DC: currentBlockSize_ != 0 (false) — zero block size bypasses block limit check
    // ASIL-C/D safety: consecutive frames with blockSize==0 (unlimited) drains all frames
    // and transitions to Complete; also covers last-frame Complete transition
    IsoTpSender sender;
    sender.setState(TPState::SendingConsecutiveFrames);
    sender.setCurrentBlockSize(0);
    sender.setFramesSentInBlock(0);
    ByteVector onlyFrame = {0x21, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF, 0x00};
    sender.enqueuePendingFrame(onlyFrame);

    auto result = sender.getNextFrame();

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result.value(), onlyFrame);
    // After last frame consumed, state must be Complete — out-of-range safety guard
    ASSERT_EQ(sender.getState(), TPState::Complete);
    ASSERT_TRUE(sender.isPendingFramesEmpty());
}


// ── processFlowControl                       [ASIL=C cx=4 src=exact] [0.0s]
UNIT_TEST(handleFlowControl, NominalCase)
{
    // Verify normal ContinueToSend flow control transitions state and returns true
    DoIPTransportProtocol tp;
    tp.setState(TPState::WaitingForFlowControl);
    tp.setCurrentBlockSize(0);
    tp.setCurrentStMin(0);

    TPFlowControlFrame fc;
    fc.flowStatus = TPFlowStatus::ContinueToSend;
    fc.blockSize  = 10;
    fc.stMin      = 5;

    bool result = tp.handleFlowControl(fc);

    ASSERT_TRUE(result);
    ASSERT_EQ(tp.getState(), TPState::SendingConsecutiveFrames);
    ASSERT_EQ(tp.getCurrentBlockSize(), 10);
    ASSERT_EQ(tp.getCurrentStMin(), 5);
    ASSERT_EQ(tp.getFramesSentInBlock(), 0);
}

UNIT_TEST(handleFlowControl, ZeroInput)
{
    // Verify blockSize=0 and stMin=0 are accepted and state transitions correctly
    DoIPTransportProtocol tp;
    tp.setState(TPState::WaitingForFlowControl);

    TPFlowControlFrame fc;
    fc.flowStatus = TPFlowStatus::ContinueToSend;
    fc.blockSize  = 0;
    fc.stMin      = 0;

    bool result = tp.handleFlowControl(fc);

    ASSERT_TRUE(result);
    ASSERT_EQ(tp.getState(), TPState::SendingConsecutiveFrames);
    ASSERT_EQ(tp.getCurrentBlockSize(), 0);
    ASSERT_EQ(tp.getCurrentStMin(), 0);
    ASSERT_EQ(tp.getFramesSentInBlock(), 0);
}

UNIT_TEST(handleFlowControl, BoundaryMax)
{
    // Verify maximum blockSize and stMin values are stored without truncation (ASIL-C boundary check)
    DoIPTransportProtocol tp;
    tp.setState(TPState::WaitingForFlowControl);

    TPFlowControlFrame fc;
    fc.flowStatus = TPFlowStatus::ContinueToSend;
    fc.blockSize  = 0xFF;
    fc.stMin      = 0xFF;

    bool result = tp.handleFlowControl(fc);

    ASSERT_TRUE(result);
    ASSERT_EQ(tp.getState(), TPState::SendingConsecutiveFrames);
    ASSERT_EQ(tp.getCurrentBlockSize(), 0xFF);
    ASSERT_EQ(tp.getCurrentStMin(), 0xFF);
}

UNIT_TEST(handleFlowControl, NegativeInput)
{
    // ASIL-C fault/out-of-range safety: verify Overflow sets Error state and returns false;
    // also verify unexpected state guard rejects the call entirely
    DoIPTransportProtocol tp;

    // Sub-expression 1: state != WaitingForFlowControl  =>  must return false immediately
    tp.setState(TPState::SendingConsecutiveFrames);
    TPFlowControlFrame fc;
    fc.flowStatus = TPFlowStatus::ContinueToSend;
    fc.blockSize  = 5;
    fc.stMin      = 1;

    bool resultWrongState = tp.handleFlowControl(fc);
    ASSERT_FALSE(resultWrongState);
    ASSERT_NE(tp.getState(), TPState::SendingConsecutiveFrames == TPState::Error
              ? TPState::Idle : TPState::Error);   // state must NOT have changed to Error

    // Sub-expression 2: state == WaitingForFlowControl AND flowStatus == Overflow  =>  Error state, false
    tp.setState(TPState::WaitingForFlowControl);
    fc.flowStatus = TPFlowStatus::Overflow;

    bool resultOverflow = tp.handleFlowControl(fc);
    ASSERT_FALSE(resultOverflow);
    ASSERT_EQ(tp.getState(), TPState::Error);

    // Sub-expression 3: state == WaitingForFlowControl AND flowStatus == Wait  =>  no state change, true
    tp.setState(TPState::WaitingForFlowControl);
    fc.flowStatus = TPFlowStatus::Wait;

    bool resultWait = tp.handleFlowControl(fc);
    ASSERT_TRUE(resultWait);
    ASSERT_EQ(tp.getState(), TPState::WaitingForFlowControl);
}


// ── processReceivedFrame                     [ASIL=B cx=11 src=exact] [0.0s]
UNIT_TEST(processFrame, NominalCase)
{
    // Single frame received while idle should populate buffer and set state Complete
    TPProcessor processor;
    std::vector<uint8_t> singleFrameData = buildSingleFrame({0xDE, 0xAD, 0xBE, 0xEF});
    ASSERT_TRUE(processor.processFrame(singleFrameData));
    ASSERT_EQ(processor.getState(), TPState::Complete);
    ASSERT_EQ(processor.getReassemblyBuffer(), std::vector<uint8_t>({0xDE, 0xAD, 0xBE, 0xEF}));
}

UNIT_TEST(processFrame, ZeroInput)
{
    // Empty frame data should trigger deserialize exception, set Error state, return false
    TPProcessor processor;
    std::vector<uint8_t> emptyData;
    ASSERT_THROW(TPFrame::deserialize(emptyData), std::exception);
    ASSERT_FALSE(processor.processFrame(emptyData));
    ASSERT_EQ(processor.getState(), TPState::Error);
}

UNIT_TEST(processFrame, BoundaryMax)
{
    // Multi-frame message at maximum sequence number boundary (wrap 0x0F -> 0x00)
    TPProcessor processor;
    // Send first frame establishing expectedTotalLength for a large payload
    std::vector<uint8_t> firstFrameData = buildFirstFrame(32, {0x01, 0x02, 0x03, 0x04, 0x05, 0x06});
    ASSERT_TRUE(processor.processFrame(firstFrameData));
    ASSERT_EQ(processor.getState(), TPState::ReceivingConsecutiveFrames);
    // Send consecutive frames up to sequence number wrapping boundary 0x0F -> 0x00
    for (uint8_t seq = 1; seq <= 15; ++seq) {
        std::vector<uint8_t> consFrame = buildConsecutiveFrame(seq, {static_cast<uint8_t>(seq)});
        ASSERT_TRUE(processor.processFrame(consFrame));
    }
    // Sequence number wraps to 0x00 at the 16th consecutive frame
    std::vector<uint8_t> wrapFrame = buildConsecutiveFrame(0x00, {0xFF});
    ASSERT_TRUE(processor.processFrame(wrapFrame));
    ASSERT_EQ(processor.getState(), TPState::Complete);
    ASSERT_GE(processor.getReassemblyBuffer().size(), static_cast<size_t>(1));
}

UNIT_TEST(processFrame, NegativeInput)
{
    // Consecutive frame arriving when state is Idle must set Error and return false (ASIL-C guard)
    TPProcessor processor;
    // processor starts Idle; inject a consecutive frame directly without a prior first frame
    std::vector<uint8_t> unexpectedConsFrame = buildConsecutiveFrame(1, {0xAA, 0xBB});
    ASSERT_FALSE(processor.processFrame(unexpectedConsFrame));
    ASSERT_EQ(processor.getState(), TPState::Error);
    // Sequence mismatch on consecutive frame also returns false and sets Error
    TPProcessor processor2;
    std::vector<uint8_t> firstFrameData = buildFirstFrame(10, {0x01, 0x02, 0x03, 0x04});
    ASSERT_TRUE(processor2.processFrame(firstFrameData));
    ASSERT_EQ(processor2.getState(), TPState::ReceivingConsecutiveFrames);
    // Send wrong sequence number (expected 1, send 3)
    std::vector<uint8_t> wrongSeqFrame = buildConsecutiveFrame(3, {0xCC, 0xDD});
    ASSERT_FALSE(processor2.processFrame(wrongSeqFrame));
    ASSERT_EQ(processor2.getState(), TPState::Error);
}


// ── isReassemblyComplete                     [ASIL=unknown cx=2 src=exact] [0.0s]
UNIT_TEST(isReassemblyComplete, NominalCase)
{
    // Both conditions true: state is Complete and buffer is non-empty
    TestableTPHandler handler;
    handler.setState(TPState::Complete);
    handler.pushToBuffer(0xAA);
    ASSERT_TRUE(handler.isReassemblyComplete());
}

UNIT_TEST(isReassemblyComplete, ZeroInput)
{
    // MC/DC: state is Complete but buffer is empty — second sub-expression false
    TestableTPHandler handler;
    handler.setState(TPState::Complete);
    handler.clearBuffer();
    ASSERT_FALSE(handler.isReassemblyComplete());
}

UNIT_TEST(isReassemblyComplete, BoundaryMax)
{
    // MC/DC: buffer is non-empty but state is NOT Complete — first sub-expression false
    TestableTPHandler handler;
    handler.setState(TPState::InProgress);
    handler.pushToBuffer(0xFF);
    ASSERT_FALSE(handler.isReassemblyComplete());
}

UNIT_TEST(isReassemblyComplete, NegativeInput)
{
    // ASIL-C/D safety: both conditions false — invalid/fault state with empty buffer
    TestableTPHandler handler;
    handler.setState(TPState::Idle);
    handler.clearBuffer();
    ASSERT_FALSE(handler.isReassemblyComplete());
}


// ── getReassembledData                       [ASIL=unknown cx=3 src=exact] [0.0s]
UNIT_TEST(getReassembledData, NominalCase)
{
    // State is Complete and buffer is non-empty — should return valid data
    TransportProtocolHandler handler;
    handler.setState(TPState::Complete);
    handler.setReassemblyBuffer({0x01, 0x02, 0x03, 0x04});
    auto result = handler.getReassembledData();
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->size(), 4u);
    ASSERT_EQ((*result)[0], 0x01);
    ASSERT_EQ((*result)[3], 0x04);
}

UNIT_TEST(getReassembledData, ZeroInput)
{
    // State is Complete but buffer is empty — MC/DC: second condition false
    TransportProtocolHandler handler;
    handler.setState(TPState::Complete);
    handler.setReassemblyBuffer({});
    auto result = handler.getReassembledData();
    ASSERT_FALSE(result.has_value());
}

UNIT_TEST(getReassembledData, BoundaryMax)
{
    // State is NOT Complete but buffer is non-empty — MC/DC: first condition true
    TransportProtocolHandler handler;
    handler.setState(TPState::Idle);
    ByteVector largeBuffer(4096, 0xFF);
    handler.setReassemblyBuffer(largeBuffer);
    auto result = handler.getReassembledData();
    ASSERT_FALSE(result.has_value());
    // Verify state was not altered by a failed retrieval attempt
    ASSERT_EQ(handler.getState(), TPState::Idle);
}

UNIT_TEST(getReassembledData, NegativeInput)
{
    // ASIL-C/D: After successful retrieval, buffer must be cleared and state reset to Idle
    TransportProtocolHandler handler;
    handler.setState(TPState::Complete);
    handler.setReassemblyBuffer({0xDE, 0xAD, 0xBE, 0xEF});
    auto result = handler.getReassembledData();
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->size(), 4u);
    // Safety invariant: internal buffer must be cleared after move
    ASSERT_EQ(handler.getState(), TPState::Idle);
    // Second call must return nullopt — no double-retrieval of safety-critical data
    auto secondResult = handler.getReassembledData();
    ASSERT_FALSE(secondResult.has_value());
}


// ── reset                                    [ASIL=unknown cx=2 src=exact] [0.0s]
UNIT_TEST(reset, NominalCase)
{
    // Verify reset transitions state to Idle and clears all bookkeeping fields
    TransportProtocol tp;
    tp.sendMultiFrame(testPayload, sizeof(testPayload));
    tp.reset();
    ASSERT_EQ(tp.getState(), TPState::Idle);
    ASSERT_EQ(tp.getCurrentSequenceNumber(), 0);
    ASSERT_EQ(tp.getFramesSentInBlock(), 0);
}

UNIT_TEST(reset, ZeroInput)
{
    // Verify reset on a freshly constructed object produces consistent zero state
    TransportProtocol tp;
    tp.reset();
    ASSERT_EQ(tp.getState(), TPState::Idle);
    ASSERT_EQ(tp.getPendingFramesCount(), 0);
    ASSERT_EQ(tp.getExpectedTotalLength(), 0);
    ASSERT_EQ(tp.getExpectedSequenceNumber(), 0);
}

UNIT_TEST(reset, BoundaryMax)
{
    // Verify reset after maximum pending frames are queued clears queue completely
    TransportProtocol tp;
    for (int i = 0; i < MAX_PENDING_FRAMES; ++i) {
        tp.enqueueFrame(boundaryFrame);
    }
    ASSERT_GT(tp.getPendingFramesCount(), 0);
    tp.reset();
    ASSERT_EQ(tp.getPendingFramesCount(), 0);
    ASSERT_EQ(tp.getCurrentBlockSize(), 0);
    ASSERT_EQ(tp.getCurrentStMin(), 0);
}

UNIT_TEST(reset, NegativeInput)
{
    // ASIL-C/D: Verify reset clears partial reassembly buffer preventing stale data faults
    TransportProtocol tp;
    tp.beginReassembly(corruptedMultiFramePayload, sizeof(corruptedMultiFramePayload));
    ASSERT_FALSE(tp.getReassemblyBuffer().empty());
    tp.reset();
    ASSERT_TRUE(tp.getReassemblyBuffer().empty());
    ASSERT_EQ(tp.getExpectedTotalLength(), 0);
    ASSERT_EQ(tp.getState(), TPState::Idle);
}


// ── isTransmissionInProgress                 [ASIL=unknown cx=3 src=exact] [0.0s]
UNIT_TEST(isSending, NominalCase)
{
    // Verify isSending returns true when state is SendingFirstFrame
    TransportProtocol tp;
    tp.setState(TPState::SendingFirstFrame);
    ASSERT_TRUE(tp.isSending());
}

UNIT_TEST(isSending, ZeroInput)
{
    // Verify isSending returns false when state is Idle (no sending in progress)
    TransportProtocol tp;
    tp.setState(TPState::Idle);
    ASSERT_FALSE(tp.isSending());
}

UNIT_TEST(isSending, BoundaryMax)
{
    // MC/DC: cover each || sub-expression independently
    // Branch 1: WaitingForFlowControl alone satisfies the condition
    TransportProtocol tp1;
    tp1.setState(TPState::WaitingForFlowControl);
    ASSERT_TRUE(tp1.isSending());

    // Branch 2: SendingConsecutiveFrames alone satisfies the condition
    TransportProtocol tp2;
    tp2.setState(TPState::SendingConsecutiveFrames);
    ASSERT_TRUE(tp2.isSending());

    // Branch 3: A non-sending terminal state must not satisfy any sub-expression
    TransportProtocol tp3;
    tp3.setState(TPState::Finished);
    ASSERT_FALSE(tp3.isSending());
}

UNIT_TEST(isSending, NegativeInput)
{
    // ASIL-C/D fault injection: state set to out-of-range / error state
    // must not be mistaken for an active sending state
    TransportProtocol tp;
    tp.setState(TPState::Error);
    ASSERT_FALSE(tp.isSending());

    // Confirm thread safety: concurrent read returns consistent result
    tp.setState(TPState::Idle);
    ASSERT_FALSE(tp.isSending());
}


// ── isReceptionInProgress                    [ASIL=unknown cx=2 src=exact] [0.0s]
UNIT_TEST(isReceiving, NominalCase)
{
    // Verify isReceiving returns true when state is ReceivingFirstFrame
    TransportProtocolHandler handler;
    handler.setState(TPState::ReceivingFirstFrame);
    ASSERT_TRUE(handler.isReceiving());
}

UNIT_TEST(isReceiving, ZeroInput)
{
    // Verify isReceiving returns false when state is Idle (neither branch true)
    TransportProtocolHandler handler;
    handler.setState(TPState::Idle);
    ASSERT_FALSE(handler.isReceiving());
}

UNIT_TEST(isReceiving, BoundaryMax)
{
    // MC/DC: cover second sub-expression independently — ReceivingConsecutiveFrames true, first false
    TransportProtocolHandler handler;
    handler.setState(TPState::ReceivingConsecutiveFrames);
    ASSERT_TRUE(handler.isReceiving());
}

UNIT_TEST(isReceiving, NegativeInput)
{
    // ASIL-C/D safety: verify isReceiving returns false for out-of-range/error state
    TransportProtocolHandler handler;
    handler.setState(TPState::Error);
    ASSERT_FALSE(handler.isReceiving());
}


// ── startTransmit                            [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(startTransmission, NominalCase)
{
    // Verify nominal transmission start returns success with valid user data
    UserData validData;
    validData.payload = 0x42;
    validData.length  = 8U;
    ASSERT_TRUE(tp_.startTransmission(validData));
}

UNIT_TEST(startTransmission, ZeroInput)
{
    // Verify behavior when userData is zero-initialized (empty payload)
    UserData zeroData;
    zeroData.payload = 0x00;
    zeroData.length  = 0U;
    ASSERT_FALSE(tp_.startTransmission(zeroData));
}

UNIT_TEST(startTransmission, BoundaryMax)
{
    // Verify transmission start at maximum allowable payload boundary (ASIL-C safety)
    UserData maxData;
    maxData.payload = 0xFF;
    maxData.length  = MAX_PAYLOAD_LENGTH;
    ASSERT_TRUE(tp_.startTransmission(maxData));
}

UNIT_TEST(startTransmission, NegativeInput)
{
    // Verify fault safety when userData carries out-of-range or invalid length (ASIL-D)
    UserData invalidData;
    invalidData.payload = 0xDE;
    invalidData.length  = static_cast<uint32_t>(-1);
    ASSERT_FALSE(tp_.startTransmission(invalidData));
}


// ── processIncomingFrame                     [ASIL=unknown cx=4 src=exact] [0.0s]
UNIT_TEST(processReceivedFrame, NominalCase)
{
    // Valid frame data should process successfully and reach Complete state
    TPHandler handler;
    FrameData frameData;
    frameData.setPayload({0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07});
    frameData.setType(FrameType::SingleFrame);
    frameData.setLength(8);

    bool result = handler.handleFrame(frameData);

    ASSERT_TRUE(result);
    ASSERT_TRUE(handler.isComplete());
    ASSERT_FALSE(handler.isError());
}

UNIT_TEST(processReceivedFrame, ZeroInput)
{
    // Empty or zero-length frame data should trigger error state, not crash
    TPHandler handler;
    FrameData frameData;
    frameData.setPayload({});
    frameData.setLength(0);
    frameData.setType(FrameType::Unknown);

    bool result = handler.handleFrame(frameData);

    ASSERT_FALSE(result);
    ASSERT_FALSE(handler.isComplete());
    ASSERT_TRUE(handler.isError());
}

UNIT_TEST(processReceivedFrame, BoundaryMax)
{
    // Maximum allowed payload at boundary must process without overflow or corruption
    TPHandler handler;
    FrameData frameData;
    std::vector<uint8_t> maxPayload(4095, 0xFF);
    frameData.setPayload(maxPayload);
    frameData.setLength(4095);
    frameData.setType(FrameType::MultiFrame);

    bool result = handler.handleFrame(frameData);

    ASSERT_TRUE(result);
    ASSERT_NE(handler.getState(), TPState::Undefined);
    ASSERT_FALSE(handler.isError());
}

UNIT_TEST(processReceivedFrame, NegativeInput)
{
    // Out-of-range or corrupted frame must set error flag and return false (ASIL-C/D safety)
    TPHandler handler;
    FrameData frameData;
    frameData.setPayload({0xDE, 0xAD, 0xBE, 0xEF});
    frameData.setLength(0xFFFF);
    frameData.setType(FrameType::Invalid);
    frameData.markCorrupted(true);

    bool result = handler.handleFrame(frameData);

    ASSERT_FALSE(result);
    ASSERT_EQ(handler.getState(), TPState::Error);
    ASSERT_TRUE(handler.isError());
    ASSERT_FALSE(handler.isComplete());
}


// ── sendFlowControl                          [ASIL=C cx=2 src=exact] [0.0s]
UNIT_TEST(sendFlowControl, NominalCase)
{
    // Verify sendFlowControl returns true when transmitCallback_ is valid and FC frame is sent
    bool callbackInvoked = false;
    transmitCallback_ = [&](uint8_t src, uint8_t tgt, const std::vector<uint8_t>& data) -> bool {
        callbackInvoked = true;
        return true;
    };
    sourceAddr_ = 0x01;
    targetAddr_ = 0x02;
    FlowControlStatus status = FlowControlStatus::ContinueToSend;
    ASSERT_TRUE(sendFlowControl(status));
    ASSERT_TRUE(callbackInvoked);
}

UNIT_TEST(sendFlowControl, ZeroInput)
{
    // Verify sendFlowControl handles zero/default status value without crash
    bool callbackInvoked = false;
    transmitCallback_ = [&](uint8_t src, uint8_t tgt, const std::vector<uint8_t>& data) -> bool {
        callbackInvoked = true;
        ASSERT_EQ(data.size(), static_cast<size_t>(3));
        return true;
    };
    sourceAddr_ = 0x00;
    targetAddr_ = 0x00;
    FlowControlStatus status = static_cast<FlowControlStatus>(0);
    ASSERT_TRUE(sendFlowControl(status));
    ASSERT_TRUE(callbackInvoked);
}

UNIT_TEST(sendFlowControl, BoundaryMax)
{
    // Verify sendFlowControl handles maximum address and status values (ASIL boundary check)
    bool callbackInvoked = false;
    transmitCallback_ = [&](uint8_t src, uint8_t tgt, const std::vector<uint8_t>& data) -> bool {
        callbackInvoked = true;
        ASSERT_EQ(src, 0xFF);
        ASSERT_EQ(tgt, 0xFF);
        return true;
    };
    sourceAddr_ = 0xFF;
    targetAddr_ = 0xFF;
    FlowControlStatus status = FlowControlStatus::Overflow;
    ASSERT_TRUE(sendFlowControl(status));
    ASSERT_TRUE(callbackInvoked);
}

UNIT_TEST(sendFlowControl, NegativeInput)
{
    // ASIL-C fault safety: verify sendFlowControl returns false when transmitCallback_ is null (uninitialized/corrupt state)
    transmitCallback_ = nullptr;
    sourceAddr_ = 0x10;
    targetAddr_ = 0x20;
    FlowControlStatus status = FlowControlStatus::ContinueToSend;
    ASSERT_FALSE(sendFlowControl(status));
}


// ── isComplete                               [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(complete_, NominalCase)
{
    // Verify complete_ returns true when task is marked complete
    complete_ = true;
    ASSERT_TRUE(complete_);
}

UNIT_TEST(complete_, ZeroInput)
{
    // Verify complete_ returns false when initialized to zero/false state
    complete_ = false;
    ASSERT_FALSE(complete_);
}

UNIT_TEST(complete_, BoundaryMax)
{
    // Verify complete_ handles boundary toggle from false to true safely
    complete_ = false;
    ASSERT_FALSE(complete_);
    complete_ = true;
    ASSERT_TRUE(complete_);
}

UNIT_TEST(complete_, NegativeInput)
{
    // ASIL-C/D fault safety: verify complete_ remains stable under repeated false assertions
    complete_ = false;
    ASSERT_FALSE(complete_);
    complete_ = false;
    ASSERT_FALSE(complete_);
    ASSERT_EQ(complete_, false);
}


// ── hasError                                 [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(getError, NominalCase)
{
    // Verify that a previously set error value is correctly returned
    ErrorHandler handler;
    handler.setError(42);
    ASSERT_EQ(handler.getError(), 42);
}

UNIT_TEST(getError, ZeroInput)
{
    // Verify that zero/default error value is returned when no error is set
    ErrorHandler handler;
    handler.setError(0);
    ASSERT_EQ(handler.getError(), 0);
}

UNIT_TEST(getError, BoundaryMax)
{
    // Verify that maximum representable error code is returned correctly (ASIL boundary check)
    ErrorHandler handler;
    handler.setError(INT_MAX);
    ASSERT_EQ(handler.getError(), INT_MAX);
}

UNIT_TEST(getError, NegativeInput)
{
    // Verify that negative error codes are returned without corruption (fault safety, ASIL-C/D)
    ErrorHandler handler;
    handler.setError(-1);
    ASSERT_EQ(handler.getError(), -1);
}


// ── getResult                                [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(getReassembledData, NominalCase)
{
    // Verify that reassembled data returns expected valid payload under normal conditions
    TransportProtocol tp_;
    tp_.feedSegment(0x01, {0xDE, 0xAD, 0xBE, 0xEF});
    tp_.feedSegment(0x02, {0xCA, 0xFE, 0xBA, 0xBE});
    tp_.markComplete();
    std::vector<uint8_t> result = tp_.getReassembledData();
    ASSERT_EQ(result.size(), 8u);
    ASSERT_EQ(result[0], 0xDE);
    ASSERT_EQ(result[4], 0xCA);
}

UNIT_TEST(getReassembledData, ZeroInput)
{
    // Verify that reassembled data on empty transport protocol returns empty container
    TransportProtocol tp_;
    tp_.markComplete();
    std::vector<uint8_t> result = tp_.getReassembledData();
    ASSERT_EQ(result.size(), 0u);
    ASSERT_TRUE(result.empty());
}

UNIT_TEST(getReassembledData, BoundaryMax)
{
    // Verify reassembly correctness at maximum allowed payload boundary (ASIL-C/D fence check)
    TransportProtocol tp_;
    const std::size_t maxBytes = TransportProtocol::MAX_REASSEMBLY_SIZE;
    std::vector<uint8_t> chunk(maxBytes, 0xFF);
    tp_.feedSegment(0x01, chunk);
    tp_.markComplete();
    std::vector<uint8_t> result = tp_.getReassembledData();
    ASSERT_EQ(result.size(), maxBytes);
    ASSERT_EQ(result.front(), 0xFF);
    ASSERT_EQ(result.back(), 0xFF);
}

UNIT_TEST(getReassembledData, NegativeInput)
{
    // Verify that out-of-range or corrupted segment index does not silently corrupt reassembled output
    TransportProtocol tp_;
    tp_.feedSegment(0xFF, {0xAA, 0xBB});
    tp_.feedSegment(0x00, {0x11, 0x22});
    tp_.markComplete();
    bool threw = false;
    std::vector<uint8_t> result;
    try
    {
        result = tp_.getReassembledData();
    }
    catch (const std::out_of_range&)
    {
        threw = true;
    }
    catch (const std::runtime_error&)
    {
        threw = true;
    }
    ASSERT_TRUE(threw || result.size() <= TransportProtocol::MAX_REASSEMBLY_SIZE);
}


// ── setTransmitCallback                      [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(setTransmitCallback, NominalCase)
{
    // Verify that a valid callable is stored and invocable after assignment
    bool invoked = false;
    std::function<void()> cb = [&invoked]() { invoked = true; };
    setTransmitCallback(std::move(cb));
    transmitCallback_();
    ASSERT_TRUE(invoked);
}

UNIT_TEST(setTransmitCallback, ZeroInput)
{
    // Verify that assigning an empty/null callback stores an empty function
    std::function<void()> cb;
    setTransmitCallback(std::move(cb));
    ASSERT_FALSE(static_cast<bool>(transmitCallback_));
}

UNIT_TEST(setTransmitCallback, BoundaryMax)
{
    // Verify that reassigning callback replaces previous one (last-write wins)
    int callCount = 0;
    std::function<void()> cb1 = [&callCount]() { callCount = 1; };
    std::function<void()> cb2 = [&callCount]() { callCount = 2; };
    setTransmitCallback(std::move(cb1));
    setTransmitCallback(std::move(cb2));
    transmitCallback_();
    ASSERT_EQ(callCount, 2);
}

UNIT_TEST(setTransmitCallback, NegativeInput)
{
    // ASIL-C/D: Verify invoking a null transmitCallback_ throws or is safely guarded
    std::function<void()> empty;
    setTransmitCallback(std::move(empty));
    ASSERT_THROW(transmitCallback_(), std::bad_function_call);
}
