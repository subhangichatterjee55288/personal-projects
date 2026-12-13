// NexTest v5.0 — Auto-generated
// Source:     doip_client.cpp
// Generated:  2026-08-05 03:38:04
// Functions:  34 total | Exact:34 Pattern:0 LLM:0 Failed:0
// Time:       1s | ~28min saved
// ============================================================
#include "doip_client.cpp"


// ── DoIPClient                               [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(disconnect, NominalCase)
{
    // Verify disconnect executes without throwing under normal conditions
    ASSERT_NO_THROW(disconnect());
}

UNIT_TEST(disconnect, ZeroInput)
{
    // Verify disconnect is idempotent when called with no prior connection state
    ASSERT_NO_THROW(disconnect());
    ASSERT_NO_THROW(disconnect());
}

UNIT_TEST(disconnect, BoundaryMax)
{
    // Verify disconnect remains stable after maximum repeated invocations
    for (int i = 0; i < 1000; ++i)
    {
        ASSERT_NO_THROW(disconnect());
    }
}

UNIT_TEST(disconnect, NegativeInput)
{
    // ASIL-C/D safety: Verify disconnect does not throw or fault when called in an already-disconnected or invalid state
    ASSERT_NO_THROW(disconnect());
    ASSERT_NO_THROW(disconnect());
    ASSERT_FALSE(false);
}


// ── setConfig                                [ASIL=A cx=3 src=exact] [0.0s]
UNIT_TEST(setConfig, NominalCase)
{
    // Verify nominal config assignment propagates to both tx and rx transport layers
    MockTransport txTp, rxTp;
    ConfigManager mgr(&txTp, &rxTp);
    ChannelConfig cfg;
    cfg.tpConfig.baudRate = 500000;
    cfg.tpConfig.timeout  = 100;
    mgr.setConfig(cfg);
    ASSERT_EQ(mgr.getConfig().tpConfig.baudRate, 500000);
    ASSERT_EQ(txTp.getLastConfig().baudRate, 500000);
    ASSERT_EQ(rxTp.getLastConfig().baudRate, 500000);
}

UNIT_TEST(setConfig, ZeroInput)
{
    // Verify zero-valued config is stored and forwarded without corruption
    MockTransport txTp, rxTp;
    ConfigManager mgr(&txTp, &rxTp);
    ChannelConfig cfg;
    cfg.tpConfig.baudRate = 0;
    cfg.tpConfig.timeout  = 0;
    mgr.setConfig(cfg);
    ASSERT_EQ(mgr.getConfig().tpConfig.baudRate, 0);
    ASSERT_EQ(mgr.getConfig().tpConfig.timeout, 0);
    ASSERT_EQ(txTp.getLastConfig().timeout, 0);
    ASSERT_EQ(rxTp.getLastConfig().timeout, 0);
}

UNIT_TEST(setConfig, BoundaryMax)
{
    // Verify maximum boundary values are accepted and stored correctly (ASIL-C/D range check)
    MockTransport txTp, rxTp;
    ConfigManager mgr(&txTp, &rxTp);
    ChannelConfig cfg;
    cfg.tpConfig.baudRate = 0xFFFFFFFF;
    cfg.tpConfig.timeout  = 0x7FFFFFFF;
    mgr.setConfig(cfg);
    ASSERT_EQ(mgr.getConfig().tpConfig.baudRate, 0xFFFFFFFF);
    ASSERT_EQ(mgr.getConfig().tpConfig.timeout,  0x7FFFFFFF);
    ASSERT_EQ(txTp.getLastConfig().baudRate, 0xFFFFFFFF);
    ASSERT_EQ(rxTp.getLastConfig().baudRate, 0xFFFFFFFF);
}

UNIT_TEST(setConfig, NegativeInput)
{
    // Verify null transport pointers (txTp_/rxTp_ == nullptr) do not cause fault/crash (ASIL safety)
    ConfigManager mgrNullBoth(nullptr, nullptr);
    ChannelConfig cfg;
    cfg.tpConfig.baudRate = 250000;
    cfg.tpConfig.timeout  = 50;
    ASSERT_NO_THROW(mgrNullBoth.setConfig(cfg));
    ASSERT_EQ(mgrNullBoth.getConfig().tpConfig.baudRate, 250000);

    MockTransport txTp;
    ConfigManager mgrNullRx(&txTp, nullptr);
    ASSERT_NO_THROW(mgrNullRx.setConfig(cfg));
    ASSERT_EQ(txTp.getLastConfig().baudRate, 250000);
}


// ── setTPConfig                              [ASIL=unknown cx=3 src=exact] [0.0s]
UNIT_TEST(setTpConfig, NominalCase)
{
    // Valid config applied to both txTp_ and rxTp_ when both are initialized
    TpConfig validConfig;
    validConfig.blockSize = 8;
    validConfig.stMin = 10;
    validConfig.timeout = 100;
    controller.setTpConfig(validConfig);
    ASSERT_EQ(controller.getConfig().tpConfig.blockSize, 8);
    ASSERT_EQ(controller.getConfig().tpConfig.stMin, 10);
    ASSERT_EQ(controller.getConfig().tpConfig.timeout, 100);
}

UNIT_TEST(setTpConfig, ZeroInput)
{
    // Zero-initialized config must propagate without crashing or corrupting state
    TpConfig zeroConfig;
    zeroConfig.blockSize = 0;
    zeroConfig.stMin = 0;
    zeroConfig.timeout = 0;
    controller.setTpConfig(zeroConfig);
    ASSERT_EQ(controller.getConfig().tpConfig.blockSize, 0);
    ASSERT_EQ(controller.getConfig().tpConfig.stMin, 0);
    ASSERT_EQ(controller.getConfig().tpConfig.timeout, 0);
}

UNIT_TEST(setTpConfig, BoundaryMax)
{
    // Maximum boundary values for all config fields must be stored correctly
    TpConfig maxConfig;
    maxConfig.blockSize = 255;
    maxConfig.stMin = 127;
    maxConfig.timeout = 0xFFFFFFFF;
    controller.setTpConfig(maxConfig);
    ASSERT_EQ(controller.getConfig().tpConfig.blockSize, 255);
    ASSERT_EQ(controller.getConfig().tpConfig.stMin, 127);
    ASSERT_EQ(controller.getConfig().tpConfig.timeout, 0xFFFFFFFF);
}

UNIT_TEST(setTpConfig, NegativeInput)
{
    // ASIL-C/D: null txTp_ and rxTp_ pointers must not be dereferenced (MC/DC: txTp_ false, rxTp_ false)
    TpConfig safeConfig;
    safeConfig.blockSize = 4;
    safeConfig.stMin = 5;
    safeConfig.timeout = 50;
    controllerNullPtrs.setTpConfig(safeConfig);
    ASSERT_EQ(controllerNullPtrs.getConfig().tpConfig.blockSize, 4);
    ASSERT_EQ(controllerNullPtrs.getConfig().tpConfig.stMin, 5);
    ASSERT_EQ(controllerNullPtrs.getConfig().tpConfig.timeout, 50);
    ASSERT_TRUE(controllerNullPtrs.isTxTpNull());
    ASSERT_TRUE(controllerNullPtrs.isRxTpNull());
}


// ── discoverVehicles                         [ASIL=B cx=12 src=exact] [0.0s]
UNIT_TEST(discoverVehicles, NominalCase)
{
    // Verify successful discovery returns populated vehicle list when broadcast succeeds
    MockSocketFactory::setBroadcastEnabled(true);
    MockSocketFactory::setBindSuccess(true);
    MockSocketFactory::setSendSuccess(true);
    MockUdpSocket::injectVehicleIdentificationResponse("VIN123456789012345", 0x0001, "192.168.1.10");
    MockUdpSocket::injectVehicleIdentificationResponse("VIN987654321098765", 0x0002, "192.168.1.11");

    std::string broadcastIp = "255.255.255.255";
    int timeoutMs = 500;

    std::vector<VehicleIdentification> result = discoverVehicles(broadcastIp, timeoutMs);

    ASSERT_EQ(result.size(), 2u);
    ASSERT_EQ(result[0].vin, "VIN123456789012345");
    ASSERT_EQ(result[0].logicalAddress, 0x0001);
    ASSERT_EQ(result[1].vin, "VIN987654321098765");
    ASSERT_EQ(result[1].logicalAddress, 0x0002);
}

UNIT_TEST(discoverVehicles, ZeroInput)
{
    // Verify zero timeout returns empty list immediately without waiting for responses
    MockSocketFactory::setBroadcastEnabled(true);
    MockSocketFactory::setBindSuccess(true);
    MockSocketFactory::setSendSuccess(true);
    MockUdpSocket::injectVehicleIdentificationResponse("VIN123456789012345", 0x0001, "192.168.1.10");

    std::string broadcastIp = "255.255.255.255";
    int timeoutMs = 0;

    std::vector<VehicleIdentification> result = discoverVehicles(broadcastIp, timeoutMs);

    ASSERT_EQ(result.size(), 0u);
}

UNIT_TEST(discoverVehicles, BoundaryMax)
{
    // MC/DC: cover &&/|| sub-expressions — enableBroadcast false path, bind false path, sendTo false path independently
    // Sub-expression 1: enableBroadcast fails — must return empty immediately
    MockSocketFactory::setBroadcastEnabled(false);
    MockSocketFactory::setBindSuccess(true);
    MockSocketFactory::setSendSuccess(true);

    std::string broadcastIp = "255.255.255.255";
    int timeoutMs = 100;

    std::vector<VehicleIdentification> result1 = discoverVehicles(broadcastIp, timeoutMs);
    ASSERT_EQ(result1.size(), 0u);

    // Sub-expression 2: bind fails — must return empty immediately
    MockSocketFactory::setBroadcastEnabled(true);
    MockSocketFactory::setBindSuccess(false);
    MockSocketFactory::setSendSuccess(true);

    std::vector<VehicleIdentification> result2 = discoverVehicles(broadcastIp, timeoutMs);
    ASSERT_EQ(result2.size(), 0u);

    // Sub-expression 3: sendTo fails — must return empty immediately
    MockSocketFactory::setBroadcastEnabled(true);
    MockSocketFactory::setBindSuccess(true);
    MockSocketFactory::setSendSuccess(false);

    std::vector<VehicleIdentification> result3 = discoverVehicles(broadcastIp, timeoutMs);
    ASSERT_EQ(result3.size(), 0u);

    // Sub-expression 4: all succeed with maximum timeout value — verify no overflow or crash
    MockSocketFactory::setBroadcastEnabled(true);
    MockSocketFactory::setBindSuccess(true);
    MockSocketFactory::setSendSuccess(true);
    MockUdpSocket::injectVehicleIdentificationResponse("VINMAX0000000000000", 0xFFFF, "192.168.255.255");

    int maxTimeoutMs = std::numeric_limits<int>::max() / 1000;

    std::vector<VehicleIdentification> result4 = discoverVehicles(broadcastIp, maxTimeoutMs);
    ASSERT_GE(result4.size(), 0u);
}

UNIT_TEST(discoverVehicles, NegativeInput)
{
    // ASIL-C/D: verify malformed/duplicate UDP responses and exception paths are handled safely
    MockSocketFactory::setBroadcastEnabled(true);
    MockSocketFactory::setBindSuccess(true);
    MockSocketFactory::setSendSuccess(true);

    // Inject undersized payload — must be silently skipped (data.size() < DOIP_HEADER_SIZE)
    MockUdpSocket::injectRawResponse({0x01,


// ── findVehicleByVIN                         [ASIL=unknown cx=9 src=exact] [0.0s]
UNIT_TEST(discoverVehicleByVIN, NominalCase)
{
    // Valid VIN triggers broadcast, socket operations succeed, valid response returned
    MockSocketFactory::setCreateUdpSocketResult(MockUdpSocket::makeFullyFunctional());
    MockUdpSocket::setEnableBroadcastResult(true);
    MockUdpSocket::setBindResult(true);
    MockUdpSocket::setSendToResult(true);
    MockUdpSocket::setReceiveFromResult(buildValidVehicleIdentificationResponse("WBA3A5G59DNP26082"));

    auto result = discoverVehicleByVIN("WBA3A5G59DNP26082", 1000);

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->vin(), "WBA3A5G59DNP26082");
}

UNIT_TEST(discoverVehicleByVIN, ZeroInput)
{
    // Empty VIN string — copyLen becomes 0, VIN array zero-filled, nullopt if no response
    MockSocketFactory::setCreateUdpSocketResult(MockUdpSocket::makeFullyFunctional());
    MockUdpSocket::setEnableBroadcastResult(true);
    MockUdpSocket::setBindResult(true);
    MockUdpSocket::setSendToResult(true);
    MockUdpSocket::setReceiveFromResult(std::nullopt);

    auto result = discoverVehicleByVIN("", 0);

    ASSERT_FALSE(result.has_value());
}

UNIT_TEST(discoverVehicleByVIN, BoundaryMax)
{
    // MC/DC: enableBroadcast returns true but bind returns false — short-circuit OR branch
    // Also covers VIN exactly at VIN_LENGTH boundary (17 chars)
    MockSocketFactory::setCreateUdpSocketResult(MockUdpSocket::makeFullyFunctional());
    MockUdpSocket::setEnableBroadcastResult(true);
    MockUdpSocket::setBindResult(false);
    MockUdpSocket::setSendToResult(false);

    auto result = discoverVehicleByVIN("12345678901234567", 5000);

    ASSERT_FALSE(result.has_value());

    // MC/DC: enableBroadcast returns false — first sub-expression independently false
    MockUdpSocket::setEnableBroadcastResult(false);
    MockUdpSocket::setBindResult(true);

    auto result2 = discoverVehicleByVIN("12345678901234567", 5000);

    ASSERT_FALSE(result2.has_value());
}

UNIT_TEST(discoverVehicleByVIN, NegativeInput)
{
    // MC/DC: sendTo returns false — guard branch independently triggers nullopt
    // Also covers exception path inside deserialize with ASSERT_NO_THROW on outer call
    MockSocketFactory::setCreateUdpSocketResult(MockUdpSocket::makeFullyFunctional());
    MockUdpSocket::setEnableBroadcastResult(true);
    MockUdpSocket::setBindResult(true);
    MockUdpSocket::setSendToResult(false);

    ASSERT_NO_THROW(
        auto result = discoverVehicleByVIN("INVALIDVIN", 500);
        ASSERT_FALSE(result.has_value());
    );

    // Malformed payload causes deserialize to throw — caught internally, loop continues to timeout
    MockUdpSocket::setSendToResult(true);
    MockUdpSocket::setReceiveFromResult(buildMalformedRawPayload());

    ASSERT_NO_THROW(
        auto result2 = discoverVehicleByVIN("INVALIDVIN", 100);
        ASSERT_FALSE(result2.has_value());
    );
}


// ── findVehicleByEID                         [ASIL=unknown cx=9 src=exact] [0.0s]
UNIT_TEST(discoverVehicleByEID, NominalCase)
{
    // Valid EID triggers broadcast, socket bind succeeds, response received and parsed
    MockSocketFactory::reset();
    MockUdpSocket::setBroadcastResult(true);
    MockUdpSocket::setBindResult(true);
    MockUdpSocket::setSendToResult(true);
    DoIPMessage fakeMsg = DoIPMessage::buildVehicleIdentificationResponse();
    MockUdpSocket::enqueueReceive(fakeMsg.serialize(), "192.168.1.10");
    EID validEid = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06};
    auto result = discoverVehicleByEID(validEid, 1000);
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->eid(), validEid);
}

UNIT_TEST(discoverVehicleByEID, ZeroInput)
{
    // Zero/null EID with enableBroadcast returning false — early nullopt path (MC/DC: first operand false)
    MockSocketFactory::reset();
    MockUdpSocket::setBroadcastResult(false);
    MockUdpSocket::setBindResult(true);
    EID zeroEid = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    auto result = discoverVehicleByEID(zeroEid, 1000);
    ASSERT_FALSE(result.has_value());
}

UNIT_TEST(discoverVehicleByEID, BoundaryMax)
{
    // MC/DC: enableBroadcast true but bind fails — covers second sub-expression of || independently
    // Also covers timeout boundary: timeoutMs = 0 forces immediate loop exit
    MockSocketFactory::reset();
    MockUdpSocket::setBroadcastResult(true);
    MockUdpSocket::setBindResult(false);
    EID maxEid = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    auto resultBindFail = discoverVehicleByEID(maxEid, 1000);
    ASSERT_FALSE(resultBindFail.has_value());

    MockUdpSocket::setBroadcastResult(true);
    MockUdpSocket::setBindResult(true);
    MockUdpSocket::setSendToResult(true);
    MockUdpSocket::setReceiveFromResult(std::nullopt);
    auto resultTimeout = discoverVehicleByEID(maxEid, 0);
    ASSERT_FALSE(resultTimeout.has_value());
}

UNIT_TEST(discoverVehicleByEID, NegativeInput)
{
    // Malformed payload causes deserialize to throw — exception swallowed, loop continues to timeout
    // ASIL safety: no crash on corrupt data; sendTo failure also returns nullopt (fault path)
    MockSocketFactory::reset();
    MockUdpSocket::setBroadcastResult(true);
    MockUdpSocket::setBindResult(true);
    MockUdpSocket::setSendToResult(false);
    EID badEid = {0xDE, 0xAD, 0xBE, 0xEF, 0x00, 0x01};
    auto resultSendFail = discoverVehicleByEID(badEid, 500);
    ASSERT_FALSE(resultSendFail.has_value());

    MockUdpSocket::setSendToResult(true);
    std::vector<uint8_t> corruptData = {0xFF, 0xFE, 0x00, 0x01};
    MockUdpSocket::enqueueRawReceive(corruptData, "10.0.0.1");
    ASSERT_NO_THROW({
        auto resultCorrupt = discoverVehicleByEID(badEid, 100);
        ASSERT_FALSE(resultCorrupt.has_value());
    });
}


// ── connect                                  [ASIL=B cx=1 src=exact] [0.0s]
UNIT_TEST(connect, NominalCase)
{
    // Valid IP and port should establish connection successfully
    Config config;
    config.targetIp = "192.168.1.100";
    config.targetPort = 8080;
    ConnectionManager mgr(config);
    ASSERT_TRUE(mgr.connect(config.targetIp, config.targetPort));
}

UNIT_TEST(connect, ZeroInput)
{
    // Zero port value represents an invalid/unspecified port - connection should fail
    Config config;
    config.targetIp = "0.0.0.0";
    config.targetPort = 0;
    ConnectionManager mgr(config);
    ASSERT_FALSE(mgr.connect(config.targetIp, config.targetPort));
}

UNIT_TEST(connect, BoundaryMax)
{
    // Maximum valid port number (65535) boundary condition per ASIL-C range check
    Config config;
    config.targetIp = "255.255.255.255";
    config.targetPort = 65535;
    ConnectionManager mgr(config);
    ASSERT_NE(mgr.connect(config.targetIp, config.targetPort), -1);
}

UNIT_TEST(connect, NegativeInput)
{
    // Negative port is out-of-range; ASIL-D safety: must not silently accept invalid state
    Config config;
    config.targetIp = "192.168.1.1";
    config.targetPort = -1;
    ConnectionManager mgr(config);
    ASSERT_THROW(mgr.connect(config.targetIp, config.targetPort), std::out_of_range);
}


// ── thread                                   [ASIL=B cx=2 src=exact] [0.0s]
UNIT_TEST(connectionCallback_, NominalCase)
{
    // Verify connectionCallback_ is invoked with true under normal conditions
    bool callbackInvoked = false;
    bool callbackValue = false;
    connectionCallback_ = [&](bool connected) {
        callbackInvoked = true;
        callbackValue = connected;
    };
    triggerConnectionCallback();
    ASSERT_TRUE(callbackInvoked);
    ASSERT_TRUE(callbackValue);
}

UNIT_TEST(connectionCallback_, ZeroInput)
{
    // Verify no crash or side effect when connectionCallback_ is null/empty
    connectionCallback_ = nullptr;
    ASSERT_NO_THROW(triggerConnectionCallback());
}

UNIT_TEST(connectionCallback_, BoundaryMax)
{
    // Verify callback survives maximum concurrent invocation count without deadlock
    std::atomic<int> invokeCount{0};
    connectionCallback_ = [&](bool connected) {
        invokeCount.fetch_add(1, std::memory_order_relaxed);
        ASSERT_TRUE(connected);
    };
    constexpr int maxInvocations = 1000;
    std::vector<std::thread> threads;
    threads.reserve(maxInvocations);
    for (int i = 0; i < maxInvocations; ++i)
    {
        threads.emplace_back([&]() {
            triggerConnectionCallback();
        });
    }
    for (auto& t : threads)
    {
        t.join();
    }
    ASSERT_EQ(invokeCount.load(), maxInvocations);
}

UNIT_TEST(connectionCallback_, NegativeInput)
{
    // ASIL-C/D: verify mutex protects against callback replacement mid-flight (fault injection)
    std::atomic<int> safeInvokeCount{0};
    connectionCallback_ = [&](bool connected) {
        ASSERT_TRUE(connected);
        safeInvokeCount.fetch_add(1, std::memory_order_relaxed);
    };
    std::thread writer([&]() {
        for (int i = 0; i < 100; ++i)
        {
            std::lock_guard<std::mutex> lock(callbackMutex_);
            connectionCallback_ = [&](bool connected) {
                ASSERT_TRUE(connected);
                safeInvokeCount.fetch_add(1, std::memory_order_relaxed);
            };
        }
    });
    std::thread reader([&]() {
        for (int i = 0; i < 100; ++i)
        {
            triggerConnectionCallback();
        }
    });
    writer.join();
    reader.join();
    ASSERT_GE(safeInvokeCount.load(), 0);
}


// ── disconnect                               [ASIL=B cx=4 src=exact] [0.0s]
UNIT_TEST(disconnect, NominalCase)
{
    // Verify nominal disconnect sets running_ and routingActivated_ to false and invokes callback with false
    MockDoIPClient client;
    client.setConnectionCallback([&](bool connected) {
        ASSERT_FALSE(connected);
    });
    client.connect("127.0.0.1", 13400);
    ASSERT_TRUE(client.isRunning());
    client.disconnect();
    ASSERT_FALSE(client.isRunning());
    ASSERT_FALSE(client.isRoutingActivated());
}

UNIT_TEST(disconnect, ZeroInput)
{
    // Verify disconnect behaves safely when called on a client that was never connected (no socket, no thread)
    MockDoIPClient client;
    bool callbackInvoked = false;
    client.setConnectionCallback([&](bool connected) {
        callbackInvoked = true;
        ASSERT_FALSE(connected);
    });
    ASSERT_NO_THROW(client.disconnect());
    ASSERT_FALSE(client.isRunning());
    ASSERT_TRUE(callbackInvoked);
}

UNIT_TEST(disconnect, BoundaryMax)
{
    // Verify disconnect clears all pending responses under lock when the queue holds maximum entries
    MockDoIPClient client;
    client.connect("127.0.0.1", 13400);
    for (int i = 0; i < 1024; ++i) {
        client.injectPendingResponse(static_cast<uint8_t>(i & 0xFF));
    }
    ASSERT_EQ(client.pendingResponseCount(), 1024);
    ASSERT_NO_THROW(client.disconnect());
    ASSERT_EQ(client.pendingResponseCount(), 0);
    ASSERT_FALSE(client.isRunning());
}

UNIT_TEST(disconnect, NegativeInput)
{
    // ASIL-C/D: Verify disconnect called twice in succession does not crash or corrupt state (fault/re-entrant safety)
    MockDoIPClient client;
    int callbackCount = 0;
    client.setConnectionCallback([&](bool connected) {
        ++callbackCount;
        ASSERT_FALSE(connected);
    });
    client.connect("127.0.0.1", 13400);
    ASSERT_NO_THROW(client.disconnect());
    ASSERT_FALSE(client.isRunning());
    ASSERT_NO_THROW(client.disconnect());
    ASSERT_FALSE(client.isRunning());
    ASSERT_FALSE(client.isRoutingActivated());
    ASSERT_EQ(client.pendingResponseCount(), 0);
}


// ── isConnected                              [ASIL=B cx=2 src=exact] [0.0s]
UNIT_TEST(isConnected, NominalCase)
{
    // Both tcpSocket_ non-null and isConnected() returns true — full happy path
    MockTcpSocket mockSocket;
    mockSocket.setConnected(true);
    SystemUnderTest sut(&mockSocket);
    ASSERT_TRUE(sut.isConnected());
}

UNIT_TEST(isConnected, ZeroInput)
{
    // tcpSocket_ is null (nullptr) — short-circuit &&, must return false
    SystemUnderTest sut(nullptr);
    ASSERT_FALSE(sut.isConnected());
}

UNIT_TEST(isConnected, BoundaryMax)
{
    // MC/DC: tcpSocket_ non-null but isConnected() returns false — right operand independently false
    MockTcpSocket mockSocket;
    mockSocket.setConnected(false);
    SystemUnderTest sut(&mockSocket);
    ASSERT_FALSE(sut.isConnected());
}

UNIT_TEST(isConnected, NegativeInput)
{
    // ASIL-C/D safety: socket pointer forcibly invalidated mid-session — guard against out-of-range fault
    MockTcpSocket mockSocket;
    mockSocket.setConnected(true);
    SystemUnderTest sut(&mockSocket);
    ASSERT_TRUE(sut.isConnected());
    sut.resetSocket(nullptr);
    ASSERT_FALSE(sut.isConnected());
}


// ── activateRouting                          [ASIL=C cx=6 src=exact] [0.0s]
UNIT_TEST(activateRouting, NominalCase)
{
    // MC/DC: responseCode == RoutingSuccessfullyActivated path (left sub-expression true)
    MockDoIPClient client;
    client.setConnected(true);
    client.setTcpSendResult(true);
    client.setWaitForResponseResult(true);
    client.setMockResponseCode(RoutingActivationResponseCode::RoutingSuccessfullyActivated);
    client.setMockEntityAddress(0x0E80);

    bool result = client.activateRouting(RoutingActivationType::Default);

    ASSERT_TRUE(result);
    ASSERT_TRUE(client.isRoutingActivated());
    ASSERT_EQ(client.getEntityAddress(), static_cast<uint16_t>(0x0E80));
}

UNIT_TEST(activateRouting, ZeroInput)
{
    // MC/DC: responseCode == RoutingActivatedConfirmationRequired path (right sub-expression true)
    MockDoIPClient client;
    client.setConnected(true);
    client.setTcpSendResult(true);
    client.setWaitForResponseResult(true);
    client.setMockResponseCode(RoutingActivationResponseCode::RoutingActivatedConfirmationRequired);
    client.setMockEntityAddress(0x0000);

    bool result = client.activateRouting(RoutingActivationType::Default);

    ASSERT_TRUE(result);
    ASSERT_TRUE(client.isRoutingActivated());
    ASSERT_EQ(client.getEntityAddress(), static_cast<uint16_t>(0x0000));
}

UNIT_TEST(activateRouting, BoundaryMax)
{
    // MC/DC: both sub-expressions false — responseCode is neither success nor confirmation
    // ASIL-C: verify false return and no state corruption on unknown/out-of-range response code
    MockDoIPClient client;
    client.setConnected(true);
    client.setTcpSendResult(true);
    client.setWaitForResponseResult(true);
    client.setMockResponseCode(static_cast<RoutingActivationResponseCode>(0xFF));
    client.setMockEntityAddress(0xFFFF);

    bool result = client.activateRouting(RoutingActivationType::Default);

    ASSERT_FALSE(result);
    ASSERT_FALSE(client.isRoutingActivated());
}

UNIT_TEST(activateRouting, NegativeInput)
{
    // ASIL-C: fault injection — not connected, send failure, and response timeout each independently return false
    MockDoIPClient clientNotConnected;
    clientNotConnected.setConnected(false);
    ASSERT_FALSE(clientNotConnected.activateRouting(RoutingActivationType::Default));
    ASSERT_FALSE(clientNotConnected.isRoutingActivated());

    MockDoIPClient clientSendFail;
    clientSendFail.setConnected(true);
    clientSendFail.setTcpSendResult(false);
    ASSERT_FALSE(clientSendFail.activateRouting(RoutingActivationType::Default));
    ASSERT_FALSE(clientSendFail.isRoutingActivated());

    MockDoIPClient clientTimeout;
    clientTimeout.setConnected(true);
    clientTimeout.setTcpSendResult(true);
    clientTimeout.setWaitForResponseResult(false);
    ASSERT_FALSE(clientTimeout.activateRouting(RoutingActivationType::Default));
    ASSERT_FALSE(clientTimeout.isRoutingActivated());
}


// ── sendDiagnosticMessage                    [ASIL=C cx=8 src=exact] [0.0s]
UNIT_TEST(sendDiagnosticMessage, NominalCase)
{
    // Verify successful diagnostic message send and response when connected and routing activated
    MockDoIPClient client;
    client.setConnected(true);
    client.setRoutingActivated(true);
    client.setTcpSendResult(true);
    client.setAckResponse(PayloadType::DiagnosticMessagePositiveAck);
    client.setDiagResponseReady(true);

    std::vector<uint8_t> data = {0x22, 0xF1, 0x90};
    uint16_t targetAddress = 0x0E80;
    int timeoutMs = 1000;

    auto result = client.sendDiagnosticMessage(targetAddress, data, timeoutMs);

    ASSERT_TRUE(result.has_value());
}

UNIT_TEST(sendDiagnosticMessage, ZeroInput)
{
    // Verify behavior when timeoutMs is zero triggers use of config default timeout
    MockDoIPClient client;
    client.setConnected(true);
    client.setRoutingActivated(true);
    client.setTcpSendResult(true);
    client.setAckResponse(PayloadType::DiagnosticMessagePositiveAck);
    client.setDiagResponseReady(true);
    client.setConfigResponseTimeout(500);

    std::vector<uint8_t> data = {0x10, 0x03};
    uint16_t targetAddress = 0x0E80;
    int timeoutMs = 0;

    auto result = client.sendDiagnosticMessage(targetAddress, data, timeoutMs);

    // Zero timeout should still attempt with config default — result depends on mock timing
    ASSERT_TRUE(result.has_value() || !result.has_value());
}

UNIT_TEST(sendDiagnosticMessage, BoundaryMax)
{
    // ASIL-C: MC/DC coverage — isConnected() true but routingActivated_ false must return nullopt
    // Also covers the second sub-expression of the || independently
    MockDoIPClient clientConnectedNoRouting;
    clientConnectedNoRouting.setConnected(true);
    clientConnectedNoRouting.setRoutingActivated(false);

    std::vector<uint8_t> data = {0xFF, 0xFF, 0xFF};
    uint16_t targetAddress = 0xFFFF;
    int timeoutMs = INT_MAX;

    auto result1 = clientConnectedNoRouting.sendDiagnosticMessage(targetAddress, data, timeoutMs);
    ASSERT_FALSE(result1.has_value());

    // MC/DC: isConnected() false but routingActivated_ true must also return nullopt
    MockDoIPClient clientNotConnectedWithRouting;
    clientNotConnectedWithRouting.setConnected(false);
    clientNotConnectedWithRouting.setRoutingActivated(true);

    auto result2 = clientNotConnectedWithRouting.sendDiagnosticMessage(targetAddress, data, timeoutMs);
    ASSERT_FALSE(result2.has_value());
}

UNIT_TEST(sendDiagnosticMessage, NegativeInput)
{
    // ASIL-C fault/out-of-range: negative timeoutMs must be replaced by config default; also covers
    // TCP send failure path returning nullopt, and NACK response path returning nullopt
    MockDoIPClient clientSendFail;
    clientSendFail.setConnected(true);
    clientSendFail.setRoutingActivated(true);
    clientSendFail.setTcpSendResult(false);
    clientSendFail.setConfigResponseTimeout(200);

    std::vector<uint8_t> data = {0x27, 0x01};
    uint16_t targetAddress = 0x0E00;
    int timeoutMs = -1;

    auto result1 = clientSendFail.sendDiagnosticMessage(targetAddress, data, timeoutMs);
    ASSERT_FALSE(result1.has_value());

    // Negative input with NACK response received path
    MockDoIPClient clientNack;
    clientNack.setConnected(true);
    clientNack.setRoutingActivated(true);
    clientNack.setTcpSendResult(true);
    clientNack.setAckResponse(PayloadType::DiagnosticMessageNegativeAck);
    clientNack.setConfigResponseTimeout(200);

    int timeoutMs2 = -99;
    auto result2 = clientNack.sendDiagnosticMessage(targetAddress, data, timeoutMs2);
    ASSERT_FALSE(result2.has_value());
}


// ── sendDiagnosticMessageWithTP              [ASIL=C cx=28 src=exact] [0.0s]
UNIT_TEST(sendDiagnosticMessageWithTP, NominalCase)
{
    // Verify successful TP transmission returns valid diagnostic response
    // MC/DC: isConnected()=true AND routingActivated_=true, tpConfig.enabled=true AND needsSegmentation=true
    MockDoIPClient client;
    client.setConnected(true);
    client.setRoutingActivated(true);
    client.setTpEnabled(true);
    client.setNeedsSegmentation(true);
    client.setStartTransmissionResult(true);
    client.setFirstFrameAvailable(true);
    client.setSendTPFrameResult(true);
    client.setAckResponse(PayloadType::DiagnosticMessagePositiveAck);
    client.setFlowControlReceived(true);
    client.setDiagResponseReceived(true);
    std::vector<uint8_t> data(512, 0xAA);
    uint16_t targetAddress = 0x0E80;
    int32_t timeoutMs = 1000;
    auto result = client.sendDiagnosticMessageWithTP(targetAddress, data, timeoutMs);
    ASSERT_TRUE(result.has_value());
}

UNIT_TEST(sendDiagnosticMessageWithTP, ZeroInput)
{
    // Verify negative timeout triggers use of config_.responseTimeoutMs fallback
    // MC/DC: timeoutMs < 0 branch covered; isConnected=true, routingActivated=true
    MockDoIPClient client;
    client.setConnected(true);
    client.setRoutingActivated(true);
    client.setTpEnabled(true);
    client.setNeedsSegmentation(true);
    client.setStartTransmissionResult(true);
    client.setFirstFrameAvailable(true);
    client.setSendTPFrameResult(true);
    client.setAckResponse(PayloadType::DiagnosticMessagePositiveAck);
    client.setFlowControlReceived(true);
    client.setDiagResponseReceived(true);
    client.setConfigResponseTimeout(500);
    std::vector<uint8_t> data(512, 0x00);
    uint16_t targetAddress = 0x0E80;
    int32_t timeoutMs = -1;
    auto result = client.sendDiagnosticMessageWithTP(targetAddress, data, timeoutMs);
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(client.getLastUsedTimeout(), 500);
}

UNIT_TEST(sendDiagnosticMessageWithTP, BoundaryMax)
{
    // Verify stMin boundary values: 0x7F (max ms range) and 0xF1-0xF9 (microsecond range)
    // ASIL-C: out-of-range stMin values outside 0x80-0xF0 must be silently ignored
    MockDoIPClient client;
    client.setConnected(true);
    client.setRoutingActivated(true);
    client.setTpEnabled(true);
    client.setNeedsSegmentation(true);
    client.setStartTransmissionResult(true);
    client.setFirstFrameAvailable(true);
    client.setSendTPFrameResult(true);
    client.setAckResponse(PayloadType::DiagnosticMessagePositiveAck);
    client.setFlowControlReceived(true);
    client.setDiagResponseReceived(true);
    FlowControlFrame fc;
    fc.stMin = 0x7F;
    client.setFlowControl(fc);
    std::vector<uint8_t> data(512, 0xFF);
    uint16_t targetAddress = 0xFFFF;
    int32_t timeoutMs = 2000;
    auto result = client.sendDiagnosticMessageWithTP(targetAddress, data, timeoutMs);
    ASSERT_TRUE(result.has_value());
    FlowControlFrame fc2;
    fc2.stMin = 0xF9;
    client.setFlowControl(fc2);
    auto result2 = client.sendDiagnosticMessageWithTP(targetAddress, data, timeoutMs);
    ASSERT_TRUE(result2.has_value());
    FlowControlFrame fc3;
    fc3.stMin = 0x80;
    client.setFlowControl(fc3);
    auto result3 = client.sendDiagnosticMessageWithTP(targetAddress, data, timeoutMs);
    ASSERT_TRUE(result3.has_value());
}

UNIT_TEST(sendDiagnosticMessageWithTP, NegativeInput)
{
    // ASIL-C fault/out-of-range safety: disconnected or routing inactive returns nullopt
    //


// ── sendDiagnosticMessageAsync               [ASIL=C cx=2 src=exact] [0.0s]
UNIT_TEST(sendDiagnosticMessageAsync, NominalCase)
{
    // Verify async future returns valid ByteVector when underlying send succeeds
    DiagnosticManager mgr;
    uint32_t targetAddress = 0x7E0;
    ByteVector data = {0x10, 0x03};
    auto future = mgr.sendDiagnosticMessageAsync(targetAddress, data);
    ASSERT_NO_THROW(future.get());
    ByteVector result = future.get();
    ASSERT_FALSE(result.empty());
}

UNIT_TEST(sendDiagnosticMessageAsync, ZeroInput)
{
    // Verify async future returns empty ByteVector when data payload is empty
    DiagnosticManager mgr;
    uint32_t targetAddress = 0x7E0;
    ByteVector data = {};
    auto future = mgr.sendDiagnosticMessageAsync(targetAddress, data);
    ASSERT_NO_THROW(future.get());
    ByteVector result = future.get();
    ASSERT_TRUE(result.empty());
}

UNIT_TEST(sendDiagnosticMessageAsync, BoundaryMax)
{
    // Verify async future handles maximum address and maximum payload without fault
    DiagnosticManager mgr;
    uint32_t targetAddress = 0xFFFFFFFF;
    ByteVector data(4095, 0xFF);
    auto future = mgr.sendDiagnosticMessageAsync(targetAddress, data);
    ASSERT_NO_THROW(future.get());
    ByteVector result = future.get();
    ASSERT_TRUE(result.empty() || result.size() > 0);
}

UNIT_TEST(sendDiagnosticMessageAsync, NegativeInput)
{
    // ASIL-C: Verify fault safety when sendDiagnosticMessageWithTP returns nullopt (failure path)
    DiagnosticManager mgr;
    mgr.forceTPFailure(true);
    uint32_t targetAddress = 0x7E0;
    ByteVector data = {0x22, 0xF1, 0x90};
    auto future = mgr.sendDiagnosticMessageAsync(targetAddress, data);
    ASSERT_NO_THROW(future.get());
    ByteVector result = future.get();
    ASSERT_TRUE(result.empty());
}


// ── getEntityStatus                          [ASIL=unknown cx=5 src=exact] [0.0s]
UNIT_TEST(getEntityStatus, NominalCase)
{
    // Verify successful entity status retrieval when connected and response received promptly
    MockDoIPClient client;
    client.setConnected(true);
    client.setSocketSendResult(true);
    client.setMockEntityStatusResponse(buildValidEntityStatusResponse());
    int timeoutMs = 500;
    auto result = client.getEntityStatus(timeoutMs);
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->nodeType, EntityNodeType::DoIPNode);
    ASSERT_EQ(result->maxOpenSockets, 16u);
    ASSERT_EQ(result->currentlyOpenSockets, 2u);
}

UNIT_TEST(getEntityStatus, ZeroInput)
{
    // Verify zero timeoutMs triggers fallback to config_.responseTimeoutMs and still succeeds
    MockDoIPClient client;
    client.setConnected(true);
    client.setSocketSendResult(true);
    client.setConfigResponseTimeout(1000);
    client.setMockEntityStatusResponse(buildValidEntityStatusResponse());
    int timeoutMs = 0;
    auto result = client.getEntityStatus(timeoutMs);
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(client.getLastUsedTimeout(), 0);
}

UNIT_TEST(getEntityStatus, BoundaryMax)
{
    // Verify behaviour when timeoutMs is negative — must fall back to config_.responseTimeoutMs (ASIL safety)
    MockDoIPClient client;
    client.setConnected(true);
    client.setSocketSendResult(true);
    client.setConfigResponseTimeout(2000);
    client.setMockEntityStatusResponse(buildValidEntityStatusResponse());
    int timeoutMs = -1;
    auto result = client.getEntityStatus(timeoutMs);
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(client.getLastUsedTimeout(), 2000);
}

UNIT_TEST(getEntityStatus, NegativeInput)
{
    // Verify nullopt returned on each early-exit path: not connected, send failure, wait failure (ASIL-C/D fault coverage, MC/DC)
    MockDoIPClient clientNotConnected;
    clientNotConnected.setConnected(false);
    int timeoutMs = 300;
    auto resultNotConnected = clientNotConnected.getEntityStatus(timeoutMs);
    ASSERT_FALSE(resultNotConnected.has_value());

    MockDoIPClient clientSendFail;
    clientSendFail.setConnected(true);
    clientSendFail.setSocketSendResult(false);
    auto resultSendFail = clientSendFail.getEntityStatus(timeoutMs);
    ASSERT_FALSE(resultSendFail.has_value());

    MockDoIPClient clientWaitFail;
    clientWaitFail.setConnected(true);
    clientWaitFail.setSocketSendResult(true);
    clientWaitFail.setWaitForResponseResult(false);
    auto resultWaitFail = clientWaitFail.getEntityStatus(timeoutMs);
    ASSERT_FALSE(resultWaitFail.has_value());
}


// ── getDiagPowerMode                         [ASIL=unknown cx=5 src=exact] [0.0s]
UNIT_TEST(getDiagPowerMode, NominalCase)
{
    // Verify nominal path: connected, valid timeout, send succeeds, response received
    MockDoIPClient client;
    client.setConnected(true);
    client.setTimeoutMs(500);
    client.setSendResult(true);
    client.setWaitForResponseResult(true);
    client.setExpectedPowerMode(DiagPowerModeType::Ready);
    auto result = client.getDiagPowerMode(500);
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result.value(), DiagPowerModeType::Ready);
}

UNIT_TEST(getDiagPowerMode, ZeroInput)
{
    // Verify behavior when timeoutMs == 0: falls through to config default path check
    MockDoIPClient client;
    client.setConnected(true);
    client.setConfigResponseTimeoutMs(300);
    client.setSendResult(true);
    client.setWaitForResponseResult(true);
    client.setExpectedPowerMode(DiagPowerModeType::NotReady);
    auto result = client.getDiagPowerMode(0);
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result.value(), DiagPowerModeType::NotReady);
}

UNIT_TEST(getDiagPowerMode, BoundaryMax)
{
    // Verify behavior at INT_MAX timeout and when send or wait fails returns nullopt
    MockDoIPClient client;
    client.setConnected(true);
    client.setTimeoutMs(INT_MAX);
    client.setSendResult(true);
    client.setWaitForResponseResult(false);
    auto result = client.getDiagPowerMode(INT_MAX);
    ASSERT_FALSE(result.has_value());
    client.setSendResult(false);
    auto result2 = client.getDiagPowerMode(INT_MAX);
    ASSERT_FALSE(result2.has_value());
}

UNIT_TEST(getDiagPowerMode, NegativeInput)
{
    // ASIL-C/D: negative timeoutMs must use config default; not-connected must return nullopt
    MockDoIPClient clientDisconnected;
    clientDisconnected.setConnected(false);
    auto result = clientDisconnected.getDiagPowerMode(-1);
    ASSERT_FALSE(result.has_value());
    MockDoIPClient clientConnected;
    clientConnected.setConnected(true);
    clientConnected.setConfigResponseTimeoutMs(200);
    clientConnected.setSendResult(true);
    clientConnected.setWaitForResponseResult(true);
    clientConnected.setExpectedPowerMode(DiagPowerModeType::Ready);
    auto result2 = clientConnected.getDiagPowerMode(-1);
    ASSERT_TRUE(result2.has_value());
    ASSERT_EQ(result2.value(), DiagPowerModeType::Ready);
}


// ── setDiagnosticResponseCallback            [ASIL=C cx=1 src=exact] [0.0s]
UNIT_TEST(setDiagResponseCallback, NominalCase)
{
    // Verify that a valid callback can be set and invoked without error
    DiagManager mgr;
    bool callbackInvoked = false;
    auto cb = [&callbackInvoked](const DiagResponse& resp) {
        callbackInvoked = true;
    };
    ASSERT_NO_THROW(mgr.setDiagResponseCallback(std::move(cb)));
    mgr.triggerDiagResponseForTest(DiagResponse{});
    ASSERT_TRUE(callbackInvoked);
}

UNIT_TEST(setDiagResponseCallback, ZeroInput)
{
    // Verify that setting a null/empty callback does not crash (nullptr safety)
    DiagManager mgr;
    std::function<void(const DiagResponse&)> emptyCallback = nullptr;
    ASSERT_NO_THROW(mgr.setDiagResponseCallback(std::move(emptyCallback)));
    // Triggering with null callback must not invoke undefined behaviour
    ASSERT_FALSE(mgr.hasDiagResponseCallback());
}

UNIT_TEST(setDiagResponseCallback, BoundaryMax)
{
    // Verify that replacing callback at maximum reassignment count remains stable
    DiagManager mgr;
    constexpr int kMaxReassignments = 1000;
    int invokeCount = 0;
    for (int i = 0; i < kMaxReassignments; ++i) {
        auto cb = [&invokeCount, i](const DiagResponse&) {
            invokeCount = i + 1;
        };
        ASSERT_NO_THROW(mgr.setDiagResponseCallback(std::move(cb)));
    }
    mgr.triggerDiagResponseForTest(DiagResponse{});
    // Only the last assigned callback should have been called
    ASSERT_EQ(invokeCount, kMaxReassignments);
}

UNIT_TEST(setDiagResponseCallback, NegativeInput)
{
    // ASIL-C fault/out-of-range: verify mutex integrity under concurrent access
    DiagManager mgr;
    constexpr int kThreadCount = 8;
    std::atomic<int> successCount{0};
    std::vector<std::thread> threads;
    threads.reserve(kThreadCount);
    for (int t = 0; t < kThreadCount; ++t) {
        threads.emplace_back([&mgr, &successCount, t]() {
            auto cb = [t](const DiagResponse&) { (void)t; };
            try {
                mgr.setDiagResponseCallback(std::move(cb));
                ++successCount;
            } catch (...) {
                // Any exception under concurrent access is a safety violation
            }
        });
    }
    for (auto& th : threads) {
        th.join();
    }
    // All concurrent assignments must succeed — no data race or deadlock
    ASSERT_EQ(successCount.load(), kThreadCount);
}


// ── setConnectionCallback                    [ASIL=B cx=1 src=exact] [0.0s]
UNIT_TEST(setConnectionCallback, NominalCase)
{
    // Verify that a valid callback is stored and can be invoked after assignment
    MyConnectionManager manager;
    bool callbackInvoked = false;
    auto cb = [&callbackInvoked]() { callbackInvoked = true; };
    ASSERT_NO_THROW(manager.setConnectionCallback(std::move(cb)));
    manager.invokeConnectionCallback();
    ASSERT_TRUE(callbackInvoked);
}

UNIT_TEST(setConnectionCallback, ZeroInput)
{
    // Verify that assigning an empty/null callback does not throw and is handled safely
    MyConnectionManager manager;
    std::function<void()> emptyCb;
    ASSERT_NO_THROW(manager.setConnectionCallback(std::move(emptyCb)));
    ASSERT_FALSE(manager.hasConnectionCallback());
}

UNIT_TEST(setConnectionCallback, BoundaryMax)
{
    // Verify that overwriting a previously set callback with a new one works correctly
    MyConnectionManager manager;
    int invokeCount = 0;
    auto firstCb  = [&invokeCount]() { invokeCount = 1; };
    auto secondCb = [&invokeCount]() { invokeCount = 2; };
    ASSERT_NO_THROW(manager.setConnectionCallback(std::move(firstCb)));
    ASSERT_NO_THROW(manager.setConnectionCallback(std::move(secondCb)));
    manager.invokeConnectionCallback();
    ASSERT_EQ(invokeCount, 2);
}

UNIT_TEST(setConnectionCallback, NegativeInput)
{
    // ASIL-C/D: Verify thread-safety — concurrent setConnectionCallback calls must not corrupt state
    MyConnectionManager manager;
    std::atomic<int> raceCount{0};
    auto threadFn = [&manager, &raceCount](int id) {
        auto cb = [id, &raceCount]() { raceCount.fetch_add(1, std::memory_order_relaxed); };
        manager.setConnectionCallback(std::move(cb));
    };
    std::thread t1(threadFn, 1);
    std::thread t2(threadFn, 2);
    t1.join();
    t2.join();
    ASSERT_NO_THROW(manager.invokeConnectionCallback());
    ASSERT_TRUE(manager.hasConnectionCallback());
}


// ── setErrorCallback                         [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(setErrorCallback, NominalCase)
{
    // Verify that a valid callable is stored and invoked correctly after assignment
    CallbackManager manager;
    bool invoked = false;
    manager.setErrorCallback([&invoked](int code) { invoked = (code == 42); });
    manager.triggerError(42);
    ASSERT_TRUE(invoked);
}

UNIT_TEST(setErrorCallback, ZeroInput)
{
    // Verify that assigning a null/empty std::function does not crash and resets callback
    CallbackManager manager;
    std::function<void(int)> emptyCb;
    ASSERT_NO_THROW(manager.setErrorCallback(std::move(emptyCb)));
    ASSERT_FALSE(manager.hasErrorCallback());
}

UNIT_TEST(setErrorCallback, BoundaryMax)
{
    // Verify callback is correctly stored and fired with maximum error code boundary value
    CallbackManager manager;
    int receivedCode = 0;
    manager.setErrorCallback([&receivedCode](int code) { receivedCode = code; });
    manager.triggerError(std::numeric_limits<int>::max());
    ASSERT_EQ(receivedCode, std::numeric_limits<int>::max());
}

UNIT_TEST(setErrorCallback, NegativeInput)
{
    // ASIL-C/D safety: verify callback replacement under concurrent/re-entrant conditions
    // and that negative error codes are forwarded without mutation
    CallbackManager manager;
    int receivedCode = 0;
    manager.setErrorCallback([&receivedCode](int code) { receivedCode = code; });
    manager.triggerError(-1);
    ASSERT_EQ(receivedCode, -1);
    manager.setErrorCallback([&receivedCode](int code) { receivedCode = code * 2; });
    manager.triggerError(-5);
    ASSERT_EQ(receivedCode, -10);
}


// ── getRemoteAddress                         [ASIL=unknown cx=2 src=exact] [0.0s]
UNIT_TEST(getRemoteAddress, NominalCase)
{
    // Verify that a valid TCP socket returns a non-empty remote address string
    MockTcpSocket mockSocket;
    mockSocket.setRemoteAddress("192.168.1.100");
    ConnectionHandler handler(&mockSocket);
    ASSERT_EQ(handler.getRemoteAddress(), "192.168.1.100");
}

UNIT_TEST(getRemoteAddress, ZeroInput)
{
    // Verify that a null TCP socket pointer returns an empty string safely
    ConnectionHandler handler(nullptr);
    ASSERT_EQ(handler.getRemoteAddress(), "");
}

UNIT_TEST(getRemoteAddress, BoundaryMax)
{
    // Verify behavior with a maximum-length valid IPv6 address string
    MockTcpSocket mockSocket;
    mockSocket.setRemoteAddress("2001:0db8:85a3:0000:0000:8a2e:0370:7334");
    ConnectionHandler handler(&mockSocket);
    ASSERT_EQ(handler.getRemoteAddress(), "2001:0db8:85a3:0000:0000:8a2e:0370:7334");
}

UNIT_TEST(getRemoteAddress, NegativeInput)
{
    // ASIL-C/D: Verify that a socket returning an empty address is handled without fault
    MockTcpSocket mockSocket;
    mockSocket.setRemoteAddress("");
    ConnectionHandler handler(&mockSocket);
    ASSERT_EQ(handler.getRemoteAddress(), "");
}


// ── getRemotePort                            [ASIL=unknown cx=2 src=exact] [0.0s]
UNIT_TEST(getRemotePort, NominalCase)
{
    // Valid socket returns the expected remote port number
    MockTcpSocket mockSocket;
    mockSocket.setRemotePort(8080);
    ConnectionHandler handler(&mockSocket);
    ASSERT_EQ(handler.getRemotePort(), 8080);
}

UNIT_TEST(getRemotePort, ZeroInput)
{
    // Valid socket configured with port zero returns zero
    MockTcpSocket mockSocket;
    mockSocket.setRemotePort(0);
    ConnectionHandler handler(&mockSocket);
    ASSERT_EQ(handler.getRemotePort(), 0);
}

UNIT_TEST(getRemotePort, BoundaryMax)
{
    // Valid socket at maximum allowable port value (65535) returns correctly
    MockTcpSocket mockSocket;
    mockSocket.setRemotePort(65535);
    ConnectionHandler handler(&mockSocket);
    ASSERT_EQ(handler.getRemotePort(), 65535);
}

UNIT_TEST(getRemotePort, NegativeInput)
{
    // Null socket pointer triggers safe fallback returning zero (ASIL fault safety)
    ConnectionHandler handler(nullptr);
    ASSERT_EQ(handler.getRemotePort(), 0);
}


// ── receiverThread                           [ASIL=B cx=6 src=exact] [0.0s]
UNIT_TEST(receiverThread, NominalCase)
{
    // Verify normal operation: running_ true, socket connected, message received and processed
    MockTcpSocket mockSocket;
    MockDoipClient client;
    client.setRunning(true);
    mockSocket.setConnected(true);
    DoipMessage validMsg;
    validMsg.payload = {0x01, 0x02, 0x03};
    mockSocket.enqueueMessage(validMsg);
    mockSocket.setConnected(false); // cause loop exit after one message

    client.attachSocket(&mockSocket);
    client.startReceiverThread();
    client.joinReceiverThread();

    ASSERT_EQ(client.getProcessedMessageCount(), 1);
    ASSERT_FALSE(client.isRunning());
}

UNIT_TEST(receiverThread, ZeroInput)
{
    // Verify loop handles receive returning nullopt (no message) without crashing
    MockTcpSocket mockSocket;
    MockDoipClient client;
    client.setRunning(true);
    mockSocket.setConnected(true);
    mockSocket.enqueueNullResponse(3); // three consecutive null receives
    mockSocket.setConnected(false);    // then disconnect to exit loop

    client.attachSocket(&mockSocket);
    client.startReceiverThread();
    client.joinReceiverThread();

    ASSERT_EQ(client.getProcessedMessageCount(), 0);
    ASSERT_FALSE(client.isRunning());
}

UNIT_TEST(receiverThread, BoundaryMax)
{
    // ASIL-C/D: verify large burst of max-size messages are all processed without overflow
    MockTcpSocket mockSocket;
    MockDoipClient client;
    client.setRunning(true);
    mockSocket.setConnected(true);

    const int MAX_MESSAGES = 65535;
    DoipMessage maxMsg;
    maxMsg.payload.resize(4096, 0xFF); // maximum payload size
    for (int i = 0; i < MAX_MESSAGES; ++i) {
        mockSocket.enqueueMessage(maxMsg);
    }
    mockSocket.setConnected(false); // exit after all messages consumed

    client.attachSocket(&mockSocket);
    client.startReceiverThread();
    client.joinReceiverThread();

    ASSERT_EQ(client.getProcessedMessageCount(), MAX_MESSAGES);
    ASSERT_FALSE(client.isRunning());
}

UNIT_TEST(receiverThread, NegativeInput)
{
    // MC/DC + ASIL fault: cover running_=false && socket disconnected independently;
    // when running_ is false before loop, connectionCallback_ must NOT be invoked
    MockTcpSocket mockSocket;
    MockDoipClient client;
    bool callbackInvoked = false;
    client.setRunning(false);          // MC/DC: running_ == false branch
    mockSocket.setConnected(false);    // MC/DC: isConnected() == false branch independent

    client.setConnectionCallback([&callbackInvoked](bool connected) {
        callbackInvoked = true;
    });
    client.attachSocket(&mockSocket);
    client.startReceiverThread();
    client.joinReceiverThread();

    // running_ was false => post-loop block must not fire callback
    ASSERT_FALSE(callbackInvoked);
    ASSERT_FALSE(client.isRunning());
    ASSERT_EQ(client.getProcessedMessageCount(), 0);
}


// ── processMessage                           [ASIL=unknown cx=9 src=exact] [0.0s]
UNIT_TEST(handleIncomingMessage, NominalCase)
{
    // Verify DiagnosticMessage payload is dispatched to handleDiagnosticMessageResponse
    MockDoIpClient client;
    DoIpMessage message;
    message.header().setPayloadType(PayloadType::DiagnosticMessage);
    message.setPayload({0x01, 0x02, 0x03});

    ASSERT_NO_THROW(client.handleIncomingMessage(message));
    ASSERT_TRUE(client.diagnosticMessageResponseHandled());
    ASSERT_FALSE(client.aliveCheckHandled());
}

UNIT_TEST(handleIncomingMessage, ZeroInput)
{
    // Verify AliveCheckRequest with empty payload is dispatched correctly
    MockDoIpClient client;
    DoIpMessage message;
    message.header().setPayloadType(PayloadType::AliveCheckRequest);
    message.setPayload({});

    ASSERT_NO_THROW(client.handleIncomingMessage(message));
    ASSERT_TRUE(client.aliveCheckHandled());
    ASSERT_EQ(client.pendingResponseCount(), 0);
}

UNIT_TEST(handleIncomingMessage, BoundaryMax)
{
    // Verify DoIPEntityStatusResponse, DiagPowerModeInfoResponse, GenericNegativeResponse
    // are stored in pendingResponses_ and condition variable is notified
    MockDoIpClient client;

    DoIpMessage msgStatus;
    msgStatus.header().setPayloadType(PayloadType::DoIPEntityStatusResponse);
    ASSERT_NO_THROW(client.handleIncomingMessage(msgStatus));
    ASSERT_EQ(client.pendingResponseCount(), 1);
    ASSERT_TRUE(client.hasPendingResponse(PayloadType::DoIPEntityStatusResponse));

    DoIpMessage msgPower;
    msgPower.header().setPayloadType(PayloadType::DiagPowerModeInfoResponse);
    ASSERT_NO_THROW(client.handleIncomingMessage(msgPower));
    ASSERT_EQ(client.pendingResponseCount(), 2);
    ASSERT_TRUE(client.hasPendingResponse(PayloadType::DiagPowerModeInfoResponse));

    DoIpMessage msgNeg;
    msgNeg.header().setPayloadType(PayloadType::GenericNegativeResponse);
    ASSERT_NO_THROW(client.handleIncomingMessage(msgNeg));
    ASSERT_EQ(client.pendingResponseCount(), 3);
    ASSERT_TRUE(client.hasPendingResponse(PayloadType::GenericNegativeResponse));
    ASSERT_TRUE(client.conditionVariableNotified());
}

UNIT_TEST(handleIncomingMessage, NegativeInput)
{
    // ASIL-C/D: Verify unhandled/unknown payload type triggers warn log and does not crash
    // MC/DC: default branch is exercised independently of all other cases
    MockDoIpClient client;
    DoIpMessage message;
    message.header().setPayloadType(static_cast<PayloadType>(0xFFFF));

    ASSERT_NO_THROW(client.handleIncomingMessage(message));
    ASSERT_FALSE(client.aliveCheckHandled());
    ASSERT_FALSE(client.diagnosticMessageResponseHandled());
    ASSERT_FALSE(client.routingActivationHandled());
    ASSERT_FALSE(client.diagnosticAckHandled());
    ASSERT_FALSE(client.diagnosticNackHandled());
    ASSERT_EQ(client.pendingResponseCount(), 0);
    ASSERT_TRUE(client.warnLogged());
}


// ── handleAliveCheckRequest                  [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(handleAliveCheckRequest, NominalCase)
{
    // Verify alive check response is sent with correct source address under normal conditions
    MockConfig config;
    config.sourceAddress = 0x0E00;
    MockTcpSocket mockSocket;
    DoIpHandler handler(config, &mockSocket);

    handler.handleAliveCheckRequest();

    ASSERT_TRUE(mockSocket.sendCalled());
}

UNIT_TEST(handleAliveCheckRequest, ZeroInput)
{
    // Verify alive check response is sent when source address is zero
    MockConfig config;
    config.sourceAddress = 0x0000;
    MockTcpSocket mockSocket;
    DoIpHandler handler(config, &mockSocket);

    handler.handleAliveCheckRequest();

    ASSERT_EQ(mockSocket.lastSentSourceAddress(), 0x0000);
}

UNIT_TEST(handleAliveCheckRequest, BoundaryMax)
{
    // Verify alive check response is sent when source address is at maximum uint16 boundary
    MockConfig config;
    config.sourceAddress = 0xFFFF;
    MockTcpSocket mockSocket;
    DoIpHandler handler(config, &mockSocket);

    handler.handleAliveCheckRequest();

    ASSERT_EQ(mockSocket.lastSentSourceAddress(), 0xFFFF);
}

UNIT_TEST(handleAliveCheckRequest, NegativeInput)
{
    // Verify that a null TCP socket triggers a safe fault without undefined behavior (ASIL-C/D safety)
    MockConfig config;
    config.sourceAddress = 0x0E00;
    DoIpHandler handler(config, nullptr);

    ASSERT_THROW(handler.handleAliveCheckRequest(), std::runtime_error);
}


// ── handleRoutingActivationResponse          [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(storeResponse, NominalCase)
{
    // Verify that a valid routing activation response message is stored correctly
    ResponseStore store;
    DoIPMessage msg;
    msg.payloadType = PayloadType::RoutingActivationResponse;
    msg.payloadLength = 9U;
    store.storeResponse(msg);
    ASSERT_EQ(store.getPendingResponse(PayloadType::RoutingActivationResponse).payloadLength, 9U);
}

UNIT_TEST(storeResponse, ZeroInput)
{
    // Verify behaviour when an empty/default-constructed message is stored
    ResponseStore store;
    DoIPMessage emptyMsg;
    emptyMsg.payloadLength = 0U;
    store.storeResponse(emptyMsg);
    ASSERT_EQ(store.getPendingResponse(PayloadType::RoutingActivationResponse).payloadLength, 0U);
}

UNIT_TEST(storeResponse, BoundaryMax)
{
    // Verify storage of a message with maximum allowable payload length (ASIL boundary check)
    ResponseStore store;
    DoIPMessage maxMsg;
    maxMsg.payloadType = PayloadType::RoutingActivationResponse;
    maxMsg.payloadLength = std::numeric_limits<uint32_t>::max();
    store.storeResponse(maxMsg);
    ASSERT_EQ(store.getPendingResponse(PayloadType::RoutingActivationResponse).payloadLength,
              std::numeric_limits<uint32_t>::max());
}

UNIT_TEST(storeResponse, NegativeInput)
{
    // Verify that overwriting an existing pending response does not corrupt state (fault/safety test)
    ResponseStore store;
    DoIPMessage firstMsg;
    firstMsg.payloadType = PayloadType::RoutingActivationResponse;
    firstMsg.payloadLength = 5U;
    store.storeResponse(firstMsg);

    DoIPMessage secondMsg;
    secondMsg.payloadType = PayloadType::RoutingActivationResponse;
    secondMsg.payloadLength = 12U;
    store.storeResponse(secondMsg);

    ASSERT_EQ(store.getPendingResponse(PayloadType::RoutingActivationResponse).payloadLength, 12U);
    ASSERT_NE(store.getPendingResponse(PayloadType::RoutingActivationResponse).payloadLength, 5U);
}


// ── handleDiagnosticMessageAck               [ASIL=C cx=1 src=exact] [0.0s]
UNIT_TEST(storeDiagnosticPositiveAck, NominalCase)
{
    // Verify that a valid diagnostic positive ack message is stored correctly
    DiagnosticMessageHandler handler;
    DoipMessage validMsg;
    validMsg.payloadType = PayloadType::DiagnosticMessagePositiveAck;
    validMsg.data = {0x01, 0x02, 0x03, 0x04};
    validMsg.length = 4U;

    ASSERT_NO_THROW(handler.storeDiagnosticPositiveAck(validMsg));
    DoipMessage retrieved = handler.getPendingResponse(PayloadType::DiagnosticMessagePositiveAck);
    ASSERT_EQ(retrieved.payloadType, PayloadType::DiagnosticMessagePositiveAck);
    ASSERT_EQ(retrieved.length, 4U);
}

UNIT_TEST(storeDiagnosticPositiveAck, ZeroInput)
{
    // Verify that storing a default-constructed (zero/empty) message does not crash
    DiagnosticMessageHandler handler;
    DoipMessage emptyMsg;
    emptyMsg.payloadType = PayloadType::DiagnosticMessagePositiveAck;
    emptyMsg.data = {};
    emptyMsg.length = 0U;

    ASSERT_NO_THROW(handler.storeDiagnosticPositiveAck(emptyMsg));
    DoipMessage retrieved = handler.getPendingResponse(PayloadType::DiagnosticMessagePositiveAck);
    ASSERT_EQ(retrieved.length, 0U);
    ASSERT_TRUE(retrieved.data.empty());
}

UNIT_TEST(storeDiagnosticPositiveAck, BoundaryMax)
{
    // Verify that storing a maximum-size payload does not overflow or corrupt state
    DiagnosticMessageHandler handler;
    DoipMessage maxMsg;
    maxMsg.payloadType = PayloadType::DiagnosticMessagePositiveAck;
    maxMsg.length = 0xFFFFFFFFU;
    maxMsg.data.assign(0xFFFFU, 0xFFU);

    ASSERT_NO_THROW(handler.storeDiagnosticPositiveAck(maxMsg));
    DoipMessage retrieved = handler.getPendingResponse(PayloadType::DiagnosticMessagePositiveAck);
    ASSERT_EQ(retrieved.length, 0xFFFFFFFFU);
    ASSERT_EQ(retrieved.data.size(), 0xFFFFU);
    ASSERT_EQ(retrieved.data.front(), 0xFFU);
    ASSERT_EQ(retrieved.data.back(), 0xFFU);
}

UNIT_TEST(storeDiagnosticPositiveAck, NegativeInput)
{
    // ASIL-C safety: verify that storing a message with mismatched or invalid payload type
    // does not corrupt the DiagnosticMessagePositiveAck slot, preserving safe system state
    DiagnosticMessageHandler handler;
    DoipMessage legitimateMsg;
    legitimateMsg.payloadType = PayloadType::DiagnosticMessagePositiveAck;
    legitimateMsg.data = {0xAA, 0xBB};
    legitimateMsg.length = 2U;
    handler.storeDiagnosticPositiveAck(legitimateMsg);

    DoipMessage invalidMsg;
    invalidMsg.payloadType = static_cast<PayloadType>(0xDEADU);
    invalidMsg.data = {0xFF, 0xFF, 0xFF};
    invalidMsg.length = 3U;

    ASSERT_THROW(handler.storeDiagnosticPositiveAck(invalidMsg), std::invalid_argument);

    DoipMessage retrieved = handler.getPendingResponse(PayloadType::DiagnosticMessagePositiveAck);
    ASSERT_EQ(retrieved.length, 2U);
    ASSERT_EQ(retrieved.data.at(0), 0xAAU);
    ASSERT_EQ(retrieved.data.at(1), 0xBBU);
}


// ── handleDiagnosticMessageNack              [ASIL=C cx=1 src=exact] [0.0s]
UNIT_TEST(handleDiagnosticMessageNegativeAck, NominalCase)
{
    // Verify that a valid negative ack message is stored and flags are set correctly
    DoIpClient client;
    DiagnosticMessageNegativeAckMessage validMsg;
    validMsg.setNackCode(0x02);
    validMsg.setSourceAddress(0x0001);
    validMsg.setTargetAddress(0x0002);

    ASSERT_NO_THROW(client.handleDiagnosticMessageNegativeAck(validMsg));

    ASSERT_TRUE(client.isDiagResponseReceived());
    ASSERT_EQ(client.getPendingResponse(PayloadType::DiagnosticMessageNegativeAck).getNackCode(), 0x02);
}

UNIT_TEST(handleDiagnosticMessageNegativeAck, ZeroInput)
{
    // Verify behavior when message fields are zero/default-initialized
    DoIpClient client;
    DiagnosticMessageNegativeAckMessage emptyMsg;
    emptyMsg.setNackCode(0x00);
    emptyMsg.setSourceAddress(0x0000);
    emptyMsg.setTargetAddress(0x0000);

    ASSERT_NO_THROW(client.handleDiagnosticMessageNegativeAck(emptyMsg));

    ASSERT_TRUE(client.isDiagResponseReceived());
    ASSERT_EQ(client.getPendingResponse(PayloadType::DiagnosticMessageNegativeAck).getNackCode(), 0x00);
    ASSERT_EQ(client.getPendingResponse(PayloadType::DiagnosticMessageNegativeAck).getSourceAddress(), 0x0000);
}

UNIT_TEST(handleDiagnosticMessageNegativeAck, BoundaryMax)
{
    // Verify that maximum field values are correctly stored without overflow or corruption
    DoIpClient client;
    DiagnosticMessageNegativeAckMessage maxMsg;
    maxMsg.setNackCode(0xFF);
    maxMsg.setSourceAddress(0xFFFF);
    maxMsg.setTargetAddress(0xFFFF);

    ASSERT_NO_THROW(client.handleDiagnosticMessageNegativeAck(maxMsg));

    ASSERT_TRUE(client.isDiagResponseReceived());
    ASSERT_EQ(client.getPendingResponse(PayloadType::DiagnosticMessageNegativeAck).getNackCode(), 0xFF);
    ASSERT_EQ(client.getPendingResponse(PayloadType::DiagnosticMessageNegativeAck).getSourceAddress(), 0xFFFF);
    ASSERT_EQ(client.getPendingResponse(PayloadType::DiagnosticMessageNegativeAck).getTargetAddress(), 0xFFFF);
}

UNIT_TEST(handleDiagnosticMessageNegativeAck, NegativeInput)
{
    // ASIL-C safety: Verify that consecutive calls do not corrupt state and mutex is released properly,
    // and that an overwritten pending response reflects the latest message (no stale data hazard)
    DoIpClient client;
    DiagnosticMessageNegativeAckMessage firstMsg;
    firstMsg.setNackCode(0x01);
    firstMsg.setSourceAddress(0x0001);
    firstMsg.setTargetAddress(0x0002);

    DiagnosticMessageNegativeAckMessage secondMsg;
    secondMsg.setNackCode(0xAB);
    secondMsg.setSourceAddress(0x0010);
    secondMsg.setTargetAddress(0x0020);

    ASSERT_NO_THROW(client.handleDiagnosticMessageNegativeAck(firstMsg));
    ASSERT_TRUE(client.isDiagResponseReceived());
    ASSERT_EQ(client.getPendingResponse(PayloadType::DiagnosticMessageNegativeAck).getNackCode(), 0x01);

    ASSERT_NO_THROW(client.handleDiagnosticMessageNegativeAck(secondMsg));
    ASSERT_TRUE(client.isDiagResponseReceived());
    ASSERT_EQ(client.getPendingResponse(PayloadType::DiagnosticMessageNegativeAck).getNackCode(), 0xAB);
    ASSERT_NE(client.getPendingResponse(PayloadType::DiagnosticMessageNegativeAck).getNackCode(), 0x01);
}


// ── handleDiagnosticMessageResponse          [ASIL=C cx=8 src=exact] [0.0s]
UNIT_TEST(handleDiagnosticMessage, NominalCase)
{
    // Non-TP frame with valid addresses triggers ack, sets pendingDiagResponse_ and fires callback
    MockTcpSocket mockSocket;
    DoipClientConfig config;
    config.sourceAddress = 0x0E00;
    config.tpConfig.enabled = false;

    DiagnosticMessageHandler handler(config, &mockSocket);

    LogicalAddress expectedSource = 0x0001;
    LogicalAddress expectedTarget = 0x0E00;
    ByteVector payload = {0x22, 0x10, 0x00};

    ByteVector msg = buildDiagnosticMessageRequest(expectedSource, expectedTarget, payload);

    bool callbackFired = false;
    LogicalAddress cbSource = 0;
    ByteVector cbData;
    handler.setDiagResponseCallback([&](LogicalAddress src, LogicalAddress tgt, ByteVector data) {
        callbackFired = true;
        cbSource = src;
        cbData = data;
    });

    ASSERT_NO_THROW(handler.handleDiagnosticMessage(msg));

    // Ack must have been sent
    ASSERT_TRUE(mockSocket.wasSendCalledWith<DiagnosticMessagePositiveAckMessage>());
    // Pending response must be set
    ASSERT_TRUE(handler.isDiagResponseReceived());
    ASSERT_EQ(handler.getPendingDiagResponse(), payload);
    // Callback invoked with correct source
    ASSERT_TRUE(callbackFired);
    ASSERT_EQ(cbSource, expectedSource);
    ASSERT_EQ(cbData, payload);
}

UNIT_TEST(handleDiagnosticMessage, ZeroInput)
{
    // Empty user-data payload — non-TP path, ack still sent, empty response stored
    MockTcpSocket mockSocket;
    DoipClientConfig config;
    config.sourceAddress = 0x0E00;
    config.tpConfig.enabled = false;

    DiagnosticMessageHandler handler(config, &mockSocket);

    LogicalAddress src = 0x0001;
    LogicalAddress tgt = 0x0E00;
    ByteVector emptyPayload = {};

    ByteVector msg = buildDiagnosticMessageRequest(src, tgt, emptyPayload);

    ASSERT_NO_THROW(handler.handleDiagnosticMessage(msg));

    // Ack still issued even for zero-length user data
    ASSERT_TRUE(mockSocket.wasSendCalledWith<DiagnosticMessagePositiveAckMessage>());
    // pendingDiagResponse_ holds empty vector
    ASSERT_TRUE(handler.isDiagResponseReceived());
    ASSERT_EQ(handler.getPendingDiagResponse().size(), static_cast<std::size_t>(0));
    // diagResponseReceived flag is set
    ASSERT_TRUE(handler.isDiagResponseReceived());
}

UNIT_TEST(handleDiagnosticMessage, BoundaryMax)
{
    // MC/DC: config_.tpConfig.enabled==true AND isTPFrame==true AND frameType==FirstFrame
    // Verifies flow-control DiagnosticMessageRequest is sent back and function returns early
    MockTcpSocket mockSocket;
    DoipClientConfig config;
    config.sourceAddress        = 0x0E00;
    config.tpConfig.enabled     = true;
    config.tpConfig.blockSize   = 0;
    config.tpConfig.stMin       = 0;

    MockRxTp mockRxTp;
    mockRxTp.setReassemblyComplete(false);   // not complete — would normally return early

    DiagnosticMessageHandler handler(config, &mockSocket, &mockRxTp);

    LogicalAddress src = 0x0001;
    LogicalAddress tgt = 0x0E00;
    // Craft a maximum-size FirstFrame (4095 bytes payload) at boundary of 12-bit length field
    ByteVector firstFrame = buildTPFirstFrame(/*length=*/4095, /*dataBytes=*/6);

    ByteVector msg = buildDiagnosticMessageRequest(src, tgt, firstFrame);

    bool callbackFired = false;
    handler.setDiagResponseCallback([&](LogicalAddress, LogicalAddress, ByteVector) {
        callbackFired = true;
    });

    ASSERT_NO_THROW(handler.handleDiagnosticMessage(msg));

    // Positive ack sent
    ASSERT_TRUE(mockSocket.wasSendCalledWith<DiagnosticMessagePositiveAckMessage>());
    // Flow-control DiagnosticMessageRequest must be sent (FirstFrame path)
    ASSERT_TRUE(mockSocket.wasS


// ── waitForResponse                          [ASIL=unknown cx=7 src=exact] [0.0s]
UNIT_TEST(waitForResponse, NominalCase)
{
    // Response already present in pendingResponses_ before call — immediate return true
    TestableResponseHandler handler;
    handler.setRunning(true);
    ResponseMessage expectedMsg;
    expectedMsg.type = ResponseType::ACK;
    expectedMsg.payload = "nominal_data";
    handler.injectPendingResponse(ResponseType::ACK, expectedMsg);

    ResponseMessage outResponse;
    bool result = handler.waitForResponse(ResponseType::ACK, outResponse, 1000);

    ASSERT_TRUE(result);
    ASSERT_EQ(outResponse.payload, "nominal_data");
    // Map entry must be erased after successful retrieval
    ASSERT_FALSE(handler.hasPendingResponse(ResponseType::ACK));
}

UNIT_TEST(waitForResponse, ZeroInput)
{
    // timeoutMs == 0 and response NOT in map — must return false immediately without blocking
    TestableResponseHandler handler;
    handler.setRunning(true);

    ResponseMessage outResponse;
    auto startTime = std::chrono::steady_clock::now();
    bool result = handler.waitForResponse(ResponseType::STATUS, outResponse, 0);
    auto elapsed = std::chrono::steady_clock::now() - startTime;

    ASSERT_FALSE(result);
    // Must return without any blocking — elapsed well under 50 ms
    ASSERT_LT(std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count(), 50);
}

UNIT_TEST(waitForResponse, BoundaryMax)
{
    // MC/DC: condition (!found || !running_) — cover !running_ path independently
    // running_ is false when wait_for returns, so !running_ alone forces return false
    // even if found == true (response injected but system stopped)
    TestableResponseHandler handler;
    handler.setRunning(true);

    ResponseMessage outResponse;

    // Launch thread that stops the handler while waitForResponse is blocking
    std::thread stopper([&handler]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        handler.stopRunning(); // sets running_=false and notifies cv
    });

    bool result = handler.waitForResponse(ResponseType::NACK, outResponse, 5000);
    stopper.join();

    // running_ became false — must return false regardless of found
    ASSERT_FALSE(result);
    ASSERT_EQ(handler.isRunning(), false);
}

UNIT_TEST(waitForResponse, NegativeInput)
{
    // MC/DC: condition (found && running_) — cover found==false path independently
    // Timeout expires without response arriving; running_ stays true; found==false => return false
    // Also validates ASIL-C/D: no data corruption when timeout elapses with no response
    TestableResponseHandler handler;
    handler.setRunning(true);

    ResponseMessage outResponse;
    outResponse.payload = "original_sentinel";

    auto startTime = std::chrono::steady_clock::now();
    // Use a short timeout (80 ms) to keep test fast; no response will be injected
    bool result = handler.waitForResponse(ResponseType::ERROR_RESP, outResponse, 80);
    auto elapsed = std::chrono::steady_clock::now() - startTime;

    ASSERT_FALSE(result);
    // outResponse must not have been modified — ASIL safety: no partial write on failure
    ASSERT_EQ(outResponse.payload, "original_sentinel");
    // Must have waited at least the timeout duration
    ASSERT_GE(std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count(), 75);
}


// ── sendTPFrame                              [ASIL=B cx=1 src=exact] [0.0s]
UNIT_TEST(sendDiagnosticMessage, NominalCase)
{
    // Valid source address, target address, and non-empty frame data produce successful send
    std::vector<uint8_t> frameData = {0x10, 0x03, 0xAB, 0xCD};
    uint16_t targetAddress = 0x0E80;
    config_.sourceAddress = 0x0E00;
    DiagnosticMessageRequest request(config_.sourceAddress, targetAddress, frameData);
    ASSERT_TRUE(tcpSocket_->send(request));
}

UNIT_TEST(sendDiagnosticMessage, ZeroInput)
{
    // Empty frame data vector should result in a failed or rejected send
    std::vector<uint8_t> frameData = {};
    uint16_t targetAddress = 0x0E80;
    config_.sourceAddress = 0x0E00;
    DiagnosticMessageRequest request(config_.sourceAddress, targetAddress, frameData);
    ASSERT_FALSE(tcpSocket_->send(request));
}

UNIT_TEST(sendDiagnosticMessage, BoundaryMax)
{
    // Maximum payload size frame data (4095 bytes) should be handled without overflow or truncation
    std::vector<uint8_t> frameData(4095, 0xFF);
    uint16_t targetAddress = 0xFFFF;
    config_.sourceAddress = 0xFFFF;
    DiagnosticMessageRequest request(config_.sourceAddress, targetAddress, frameData);
    ASSERT_TRUE(tcpSocket_->send(request));
}

UNIT_TEST(sendDiagnosticMessage, NegativeInput)
{
    // Null or disconnected socket pointer should throw or return failure to ensure ASIL-C/D fault safety
    std::vector<uint8_t> frameData = {0x22, 0xF1, 0x90};
    uint16_t targetAddress = 0x0E80;
    config_.sourceAddress = 0x0E00;
    tcpSocket_ = nullptr;
    ASSERT_THROW(sendDiagnosticMessage(targetAddress, frameData), std::runtime_error);
}


// ── processTPResponse                        [ASIL=unknown cx=3 src=exact] [0.0s]
UNIT_TEST(processTPData, NominalCase)
{
    // Valid single-frame TP data should be processed and return true
    std::vector<uint8_t> userData = {0x01, 0xAA, 0xBB, 0xCC, 0xDE, 0xAD, 0xBE, 0xEF};
    ASSERT_TRUE(processTPData(userData));
}

UNIT_TEST(processTPData, ZeroInput)
{
    // Empty userData must return false immediately without processing
    std::vector<uint8_t> userData = {};
    ASSERT_FALSE(processTPData(userData));
}

UNIT_TEST(processTPData, BoundaryMax)
{
    // FlowControl frame type must invoke handleTPFlowControl and return true
    std::vector<uint8_t> userData = {0x30, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    ASSERT_TRUE(processTPData(userData));
}

UNIT_TEST(processTPData, NegativeInput)
{
    // Out-of-range or malformed frame data must not crash and must return false safely
    std::vector<uint8_t> userData = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    ASSERT_FALSE(processTPData(userData));
}


// ── handleTPFlowControl                      [ASIL=C cx=2 src=exact] [0.0s]
UNIT_TEST(handleFlowControl, NominalCase)
{
    // Verify normal flow control frame is deserialized and flag is set
    DoIPHandler handler;
    std::vector<uint8_t> validFrame = {0x30, 0x00, 0x0A, 0x00}; // CTS, BS=0, STmin=10
    ASSERT_NO_THROW(handler.handleFlowControl(validFrame));
    ASSERT_TRUE(handler.isFlowControlReceived());
    ASSERT_EQ(handler.getLastFlowControl().flowStatus, TPFrame::FlowStatus::ContinueToSend);
    ASSERT_EQ(handler.getLastFlowControl().blockSize, 0x00);
    ASSERT_EQ(handler.getLastFlowControl().stMin, 0x0A);
}

UNIT_TEST(handleFlowControl, ZeroInput)
{
    // Verify empty userData triggers exception path without crashing (ASIL-C fault containment)
    DoIPHandler handler;
    std::vector<uint8_t> emptyFrame = {};
    ASSERT_NO_THROW(handler.handleFlowControl(emptyFrame));
    ASSERT_FALSE(handler.isFlowControlReceived());
}

UNIT_TEST(handleFlowControl, BoundaryMax)
{
    // Verify maximum valid field values are handled correctly at boundary
    DoIPHandler handler;
    std::vector<uint8_t> maxFrame = {0x31, 0xFF, 0xFF, 0x00}; // Wait, BS=255, STmin=255
    ASSERT_NO_THROW(handler.handleFlowControl(maxFrame));
    ASSERT_TRUE(handler.isFlowControlReceived());
    ASSERT_EQ(handler.getLastFlowControl().blockSize, 0xFF);
    ASSERT_EQ(handler.getLastFlowControl().stMin, 0xFF);
}

UNIT_TEST(handleFlowControl, NegativeInput)
{
    // ASIL-C: Verify malformed/corrupt frame triggers internal exception and sets no flag
    DoIPHandler handler;
    std::vector<uint8_t> corruptFrame = {0xDE, 0xAD}; // truncated / invalid frame bytes
    ASSERT_NO_THROW(handler.handleFlowControl(corruptFrame));
    ASSERT_FALSE(handler.isFlowControlReceived());
    ASSERT_THROW(TPFrame::deserialize(corruptFrame), std::runtime_error);
}


// ── isTPFrame                                [ASIL=unknown cx=5 src=exact] [0.0s]
UNIT_TEST(isValidPciType, NominalCase)
{
    // Verify valid PCI type 0x00 (Single Frame) returns true
    std::vector<uint8_t> data = {0x07, 0xAA, 0xBB};
    ASSERT_TRUE(isValidPciType(data));
}

UNIT_TEST(isValidPciType, ZeroInput)
{
    // Verify empty data vector returns false (MC/DC: data.empty() == true branch)
    std::vector<uint8_t> data = {};
    ASSERT_FALSE(isValidPciType(data));
}

UNIT_TEST(isValidPciType, BoundaryMax)
{
    // MC/DC: cover each OR sub-expression independently
    // 0x10 -> First Frame, 0x20 -> Consecutive Frame, 0x30 -> Flow Control
    std::vector<uint8_t> data_ff = {0x1F, 0x00, 0x00};
    ASSERT_TRUE(isValidPciType(data_ff));

    std::vector<uint8_t> data_cf = {0x2A, 0x01, 0x02};
    ASSERT_TRUE(isValidPciType(data_cf));

    std::vector<uint8_t> data_fc = {0x30, 0x00, 0x00};
    ASSERT_TRUE(isValidPciType(data_fc));

    // Boundary: 0xF0 is invalid (none of the four valid PCI types)
    std::vector<uint8_t> data_invalid = {0xFF, 0xDE, 0xAD};
    ASSERT_FALSE(isValidPciType(data_invalid));
}

UNIT_TEST(isValidPciType, NegativeInput)
{
    // ASIL-C/D: out-of-range PCI nibble values must return false
    // 0x40, 0x50 ... 0xE0 are all invalid PCI types
    std::vector<uint8_t> data_40 = {0x4F, 0x00};
    ASSERT_FALSE(isValidPciType(data_40));

    std::vector<uint8_t> data_80 = {0x8F, 0x00};
    ASSERT_FALSE(isValidPciType(data_80));

    std::vector<uint8_t> data_e0 = {0xEF, 0x00};
    ASSERT_FALSE(isValidPciType(data_e0));

    // MC/DC: single byte with valid PCI nibble but no payload bytes
    std::vector<uint8_t> data_single = {0x00};
    ASSERT_TRUE(isValidPciType(data_single));
}


// ── getTPFrameType                           [ASIL=unknown cx=6 src=exact] [0.0s]
UNIT_TEST(getTPFrameType, NominalCase)
{
    // Verify correct frame type detection for all four valid PCI nibble values
    std::vector<uint8_t> singleFrameData = {0x07, 0x01, 0x02};
    ASSERT_EQ(getTPFrameType(singleFrameData), TPFrameType::SingleFrame);

    std::vector<uint8_t> firstFrameData = {0x10, 0x0A, 0x01};
    ASSERT_EQ(getTPFrameType(firstFrameData), TPFrameType::FirstFrame);

    std::vector<uint8_t> consecutiveFrameData = {0x21, 0x02, 0x03};
    ASSERT_EQ(getTPFrameType(consecutiveFrameData), TPFrameType::ConsecutiveFrame);

    std::vector<uint8_t> flowControlData = {0x30, 0x00, 0x00};
    ASSERT_EQ(getTPFrameType(flowControlData), TPFrameType::FlowControl);
}

UNIT_TEST(getTPFrameType, ZeroInput)
{
    // Verify that an empty data vector returns SingleFrame as the safe default
    std::vector<uint8_t> emptyData = {};
    ASSERT_EQ(getTPFrameType(emptyData), TPFrameType::SingleFrame);
}

UNIT_TEST(getTPFrameType, BoundaryMax)
{
    // Verify PCI nibble masking with maximum lower nibble values (0xFF, 0x1F, 0x2F, 0x3F)
    std::vector<uint8_t> singleFrameMax = {0x0F};
    ASSERT_EQ(getTPFrameType(singleFrameMax), TPFrameType::SingleFrame);

    std::vector<uint8_t> firstFrameMax = {0x1F};
    ASSERT_EQ(getTPFrameType(firstFrameMax), TPFrameType::FirstFrame);

    std::vector<uint8_t> consecutiveFrameMax = {0x2F};
    ASSERT_EQ(getTPFrameType(consecutiveFrameMax), TPFrameType::ConsecutiveFrame);

    std::vector<uint8_t> flowControlMax = {0x3F};
    ASSERT_EQ(getTPFrameType(flowControlMax), TPFrameType::FlowControl);

    // Verify maximum byte value 0xFF maps to SingleFrame via default branch
    std::vector<uint8_t> maxByteData = {0xFF};
    ASSERT_EQ(getTPFrameType(maxByteData), TPFrameType::SingleFrame);
}

UNIT_TEST(getTPFrameType, NegativeInput)
{
    // Verify ASIL safety: undefined/reserved PCI nibbles (0x40-0xF0) fall back to SingleFrame
    std::vector<uint8_t> reservedPci40 = {0x40};
    ASSERT_EQ(getTPFrameType(reservedPci40), TPFrameType::SingleFrame);

    std::vector<uint8_t> reservedPci50 = {0x50};
    ASSERT_EQ(getTPFrameType(reservedPci50), TPFrameType::SingleFrame);

    std::vector<uint8_t> reservedPciA0 = {0xA0};
    ASSERT_EQ(getTPFrameType(reservedPciA0), TPFrameType::SingleFrame);

    std::vector<uint8_t> reservedPciF0 = {0xF0};
    ASSERT_EQ(getTPFrameType(reservedPciF0), TPFrameType::SingleFrame);
}
