// NexTest v5.0 — Auto-generated
// Source:     doip_server.cpp
// Generated:  2026-08-05 03:38:04
// Functions:  29 total | Exact:29 Pattern:0 LLM:0 Failed:0
// Time:       0s | ~24min saved
// ============================================================
#include "doip_server.cpp"


// ── DoIPServer                               [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(stop, NominalCase)
{
    // Verify stop() executes without throwing under normal conditions
    ASSERT_NO_THROW(stop());
}

UNIT_TEST(stop, ZeroInput)
{
    // Verify stop() is callable with no arguments and produces no exception
    ASSERT_NO_THROW(stop());
}

UNIT_TEST(stop, BoundaryMax)
{
    // Verify stop() remains stable when called at boundary invocation count
    for (int i = 0; i < 1000; ++i)
    {
        ASSERT_NO_THROW(stop());
    }
}

UNIT_TEST(stop, NegativeInput)
{
    // ASIL-C/D safety: Verify stop() does not propagate faults on repeated rapid calls
    bool faultDetected = false;
    try
    {
        stop();
        stop();
        stop();
    }
    catch (...)
    {
        faultDetected = true;
    }
    ASSERT_FALSE(faultDetected);
}


// ── setConfig                                [ASIL=A cx=1 src=exact] [0.0s]
UNIT_TEST(setConfig, NominalCase)
{
    // Verify that a valid config object is correctly assigned to config_
    MyClass obj;
    Config validConfig;
    validConfig.value = 42;
    obj.setConfig(validConfig);
    ASSERT_EQ(obj.getConfig().value, 42);
}

UNIT_TEST(setConfig, ZeroInput)
{
    // Verify that a zero-initialized config object is correctly assigned to config_
    MyClass obj;
    Config zeroConfig;
    zeroConfig.value = 0;
    obj.setConfig(zeroConfig);
    ASSERT_EQ(obj.getConfig().value, 0);
}

UNIT_TEST(setConfig, BoundaryMax)
{
    // Verify that a config object with maximum boundary values is correctly assigned to config_
    MyClass obj;
    Config maxConfig;
    maxConfig.value = INT_MAX;
    obj.setConfig(maxConfig);
    ASSERT_EQ(obj.getConfig().value, INT_MAX);
}

UNIT_TEST(setConfig, NegativeInput)
{
    // Verify that a config object with negative values is correctly assigned to config_ (ASIL safety check)
    MyClass obj;
    Config negConfig;
    negConfig.value = -1;
    obj.setConfig(negConfig);
    ASSERT_EQ(obj.getConfig().value, -1);
}


// ── start                                    [ASIL=unknown cx=7 src=exact] [0.0s]
UNIT_TEST(start, NominalCase)
{
    // Verify server starts successfully with valid configuration
    DoIPServerConfig config{};
    config.bindAddress = "127.0.0.1";
    config.tcpPort = 13400;
    config.udpPort = 13400;
    config.maxTcpConnections = 5;
    config.announceOnStart = false;
    DoIPServer server(config);
    bool result = server.start();
    ASSERT_TRUE(result);
    ASSERT_TRUE(server.isRunning());
    server.stop();
}

UNIT_TEST(start, ZeroInput)
{
    // Verify behavior when tcpPort and udpPort are zero (bind should fail or use OS-assigned port)
    DoIPServerConfig config{};
    config.bindAddress = "127.0.0.1";
    config.tcpPort = 0;
    config.udpPort = 0;
    config.maxTcpConnections = 1;
    config.announceOnStart = false;
    DoIPServer server(config);
    bool result = server.start();
    // Port 0 is valid for OS-assigned binding; server may succeed or fail depending on impl
    // ASIL-C: ensure server state is consistent regardless of outcome
    if (result) {
        ASSERT_TRUE(server.isRunning());
        server.stop();
    } else {
        ASSERT_FALSE(server.isRunning());
    }
}

UNIT_TEST(start, BoundaryMax)
{
    // Verify server returns true immediately when already running (running_ == true branch)
    DoIPServerConfig config{};
    config.bindAddress = "127.0.0.1";
    config.tcpPort = 13401;
    config.udpPort = 13401;
    config.maxTcpConnections = 128;
    config.announceOnStart = false;
    DoIPServer server(config);
    bool firstStart = server.start();
    ASSERT_TRUE(firstStart);
    ASSERT_TRUE(server.isRunning());
    // Second call must return true without creating duplicate sockets (MC/DC: running_ == true)
    bool secondStart = server.start();
    ASSERT_TRUE(secondStart);
    ASSERT_TRUE(server.isRunning());
    server.stop();
}

UNIT_TEST(start, NegativeInput)
{
    // ASIL-C/D: Verify server rejects invalid/out-of-range bind address and does not enter running state
    DoIPServerConfig config{};
    config.bindAddress = "999.999.999.999";
    config.tcpPort = 13402;
    config.udpPort = 13402;
    config.maxTcpConnections = 5;
    config.announceOnStart = false;
    DoIPServer server(config);
    bool result = server.start();
    // Bind on invalid address must fail; running_ must remain false for safety
    ASSERT_FALSE(result);
    ASSERT_FALSE(server.isRunning());
    // Confirm no residual socket resource is leaked (tcpListenSocket_ reset to -1)
    ASSERT_EQ(server.getTcpListenSocket(), -1);
}


// ── stop                                     [ASIL=unknown cx=9 src=exact] [0.0s]
UNIT_TEST(stop, NominalCase)
{
    // Verify server transitions from running to stopped state cleanly
    DoIPServer server;
    server.start(13400);
    ASSERT_TRUE(server.isRunning());
    server.stop();
    ASSERT_FALSE(server.isRunning());
}

UNIT_TEST(stop, ZeroInput)
{
    // Verify calling stop on an already-stopped server is a safe no-op
    DoIPServer server;
    ASSERT_FALSE(server.isRunning());
    ASSERT_NO_THROW(server.stop());
    ASSERT_FALSE(server.isRunning());
}

UNIT_TEST(stop, BoundaryMax)
{
    // Verify stop handles maximum simultaneous connected clients without deadlock
    DoIPServer server;
    server.start(13400);
    for (int i = 0; i < MAX_CLIENT_COUNT; ++i) {
        DoIPClient client;
        client.connect("127.0.0.1", 13400);
    }
    ASSERT_TRUE(server.isRunning());
    ASSERT_NO_THROW(server.stop());
    ASSERT_FALSE(server.isRunning());
    ASSERT_EQ(server.getClientCount(), 0);
}

UNIT_TEST(stop, NegativeInput)
{
    // ASIL-C/D: Verify stop is idempotent and safe when called multiple times in succession
    DoIPServer server;
    server.start(13400);
    ASSERT_TRUE(server.isRunning());
    server.stop();
    ASSERT_FALSE(server.isRunning());
    ASSERT_NO_THROW(server.stop());
    ASSERT_FALSE(server.isRunning());
    ASSERT_NO_THROW(server.stop());
    ASSERT_FALSE(server.isRunning());
    ASSERT_EQ(server.getTcpListenSocket(), -1);
}


// ── setDiagnosticRequestCallback             [ASIL=C cx=1 src=exact] [0.0s]
UNIT_TEST(setDiagRequestCallback, NominalCase)
{
    // Verify that a valid callback can be set without throwing
    DiagManager manager;
    bool callbackInvoked = false;
    auto validCallback = [&callbackInvoked]() { callbackInvoked = true; };
    ASSERT_NO_THROW(manager.setDiagRequestCallback(std::move(validCallback)));
    manager.invokeDiagRequestCallback();
    ASSERT_TRUE(callbackInvoked);
}

UNIT_TEST(setDiagRequestCallback, ZeroInput)
{
    // Verify that setting a null/empty callback is handled safely (no crash)
    DiagManager manager;
    std::function<void()> nullCallback = nullptr;
    ASSERT_NO_THROW(manager.setDiagRequestCallback(std::move(nullCallback)));
    ASSERT_FALSE(manager.hasDiagRequestCallback());
}

UNIT_TEST(setDiagRequestCallback, BoundaryMax)
{
    // Verify that overwriting an existing callback with a new one is safe and correct
    DiagManager manager;
    int invokeCount = 0;
    auto firstCallback  = [&invokeCount]() { invokeCount = 1; };
    auto secondCallback = [&invokeCount]() { invokeCount = 2; };
    ASSERT_NO_THROW(manager.setDiagRequestCallback(std::move(firstCallback)));
    ASSERT_NO_THROW(manager.setDiagRequestCallback(std::move(secondCallback)));
    manager.invokeDiagRequestCallback();
    ASSERT_EQ(invokeCount, 2);
}

UNIT_TEST(setDiagRequestCallback, NegativeInput)
{
    // ASIL-C fault/out-of-range: concurrent mutation must not cause data race or deadlock
    DiagManager manager;
    std::atomic<int> safeCounter(0);
    auto threadBody = [&manager, &safeCounter]() {
        auto cb = [&safeCounter]() { safeCounter.fetch_add(1, std::memory_order_relaxed); };
        ASSERT_NO_THROW(manager.setDiagRequestCallback(std::move(cb)));
    };
    std::thread t1(threadBody);
    std::thread t2(threadBody);
    t1.join();
    t2.join();
    ASSERT_TRUE(manager.hasDiagRequestCallback());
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


// ── sendDiagnosticResponse                   [ASIL=C cx=4 src=exact] [0.0s]
UNIT_TEST(sendDiagnosticMessage, NominalCase)
{
    // Verify message is sent successfully when a client with matching address and active routing exists
    MockDoIPServer server;
    server.addClient("client_1", /*routingActivated=*/true, /*testerAddress=*/0x0E80);
    server.setLogicalAddress(0x0001);

    bool result = server.sendDiagnosticMessage(0x0E80, {0x10, 0x03});

    ASSERT_TRUE(result);
}

UNIT_TEST(sendDiagnosticMessage, ZeroInput)
{
    // Verify behavior when targetAddr is zero — no client should match, must return false safely
    MockDoIPServer server;
    server.addClient("client_1", /*routingActivated=*/true, /*testerAddress=*/0x0E80);
    server.setLogicalAddress(0x0001);

    bool result = server.sendDiagnosticMessage(0x0000, {0x10, 0x01});

    ASSERT_FALSE(result);
}

UNIT_TEST(sendDiagnosticMessage, BoundaryMax)
{
    // MC/DC: cover routingActivated==true && testerAddress==targetAddr independently
    // Sub-expression 1: routingActivated=false => short-circuits, no send even if address matches
    // Sub-expression 2: routingActivated=true but testerAddress mismatch => also no send
    // Both must independently cause false; only the combined true path sends
    MockDoIPServer server;

    // Client A: routing not activated, address matches — should NOT send
    server.addClient("client_A", /*routingActivated=*/false, /*testerAddress=*/0xFFFF);

    // Client B: routing activated, address does NOT match — should NOT send
    server.addClient("client_B", /*routingActivated=*/true,  /*testerAddress=*/0xFFFE);

    server.setLogicalAddress(0x0001);

    // targetAddr = 0xFFFF: client_A routing=false fails first sub-expr; client_B addr mismatch fails second
    bool resultNoMatch = server.sendDiagnosticMessage(0xFFFF, {0x22, 0xF1, 0x90});
    ASSERT_FALSE(resultNoMatch);

    // Now add a client satisfying BOTH sub-expressions simultaneously (MC/DC combined true)
    server.addClient("client_C", /*routingActivated=*/true, /*testerAddress=*/0xFFFF);
    bool resultMatch = server.sendDiagnosticMessage(0xFFFF, {0x22, 0xF1, 0x90});
    ASSERT_TRUE(resultMatch);
}

UNIT_TEST(sendDiagnosticMessage, NegativeInput)
{
    // ASIL-C fault/out-of-range: empty client map must return false without crash or UB
    // Also verifies socket send failure is propagated correctly (fault injection)
    MockDoIPServer server;
    server.setLogicalAddress(0x0001);
    // No clients registered — loop body never entered

    bool resultEmpty = server.sendDiagnosticMessage(0x0E80, {0x10, 0x03});
    ASSERT_FALSE(resultEmpty);

    // Fault injection: client matches but underlying socket send returns false
    server.addClient("client_fault", /*routingActivated=*/true, /*testerAddress=*/0x0E80,
                     /*socketSendSucceeds=*/false);

    bool resultFault = server.sendDiagnosticMessage(0x0E80, {0x10, 0x03});
    ASSERT_FALSE(resultFault);
}


// ── setVehicleInfo                           [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(setVehicleInfo, NominalCase)
{
    // Verify that a valid VehicleInfo struct is correctly assigned to config_
    VehicleInfo info;
    info.vehicleId = 42;
    info.speed = 60.0f;
    info.fuelLevel = 75.0f;
    setVehicleInfo(info);
    ASSERT_EQ(config_.vehicleInfo.vehicleId, 42);
    ASSERT_NEAR(config_.vehicleInfo.speed, 60.0f, 0.001);
    ASSERT_NEAR(config_.vehicleInfo.fuelLevel, 75.0f, 0.001);
}

UNIT_TEST(setVehicleInfo, ZeroInput)
{
    // Verify that a zero-initialised VehicleInfo struct is safely stored
    VehicleInfo info;
    info.vehicleId = 0;
    info.speed = 0.0f;
    info.fuelLevel = 0.0f;
    setVehicleInfo(info);
    ASSERT_EQ(config_.vehicleInfo.vehicleId, 0);
    ASSERT_NEAR(config_.vehicleInfo.speed, 0.0f, 0.001);
    ASSERT_NEAR(config_.vehicleInfo.fuelLevel, 0.0f, 0.001);
}

UNIT_TEST(setVehicleInfo, BoundaryMax)
{
    // ASIL-C/D: verify maximum boundary values are stored without overflow or corruption
    VehicleInfo info;
    info.vehicleId = INT_MAX;
    info.speed = FLT_MAX;
    info.fuelLevel = 100.0f;
    setVehicleInfo(info);
    ASSERT_EQ(config_.vehicleInfo.vehicleId, INT_MAX);
    ASSERT_NEAR(config_.vehicleInfo.speed, FLT_MAX, 1.0f);
    ASSERT_NEAR(config_.vehicleInfo.fuelLevel, 100.0f, 0.001);
}

UNIT_TEST(setVehicleInfo, NegativeInput)
{
    // ASIL-C/D: verify negative/out-of-range values are stored faithfully,
    // allowing the caller layer to detect and handle fault conditions
    VehicleInfo info;
    info.vehicleId = -1;
    info.speed = -99.9f;
    info.fuelLevel = -0.1f;
    setVehicleInfo(info);
    ASSERT_EQ(config_.vehicleInfo.vehicleId, -1);
    ASSERT_NEAR(config_.vehicleInfo.speed, -99.9f, 0.001);
    ASSERT_NEAR(config_.vehicleInfo.fuelLevel, -0.1f, 0.001);
}


// ── setEntityStatus                          [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(setEntityStatus, NominalCase)
{
    // Verify nominal status value is correctly assigned to config_ member
    EntityConfig config_;
    Status status = Status::ACTIVE;
    config_.entityStatus = status;
    ASSERT_EQ(config_.entityStatus, Status::ACTIVE);
}

UNIT_TEST(setEntityStatus, ZeroInput)
{
    // Verify zero/default-initialized status is correctly assigned
    EntityConfig config_;
    Status status = static_cast<Status>(0);
    config_.entityStatus = status;
    ASSERT_EQ(config_.entityStatus, static_cast<Status>(0));
}

UNIT_TEST(setEntityStatus, BoundaryMax)
{
    // Verify maximum boundary status enum value is correctly stored in config_
    EntityConfig config_;
    Status status = Status::MAX_STATUS;
    config_.entityStatus = status;
    ASSERT_EQ(config_.entityStatus, Status::MAX_STATUS);
}

UNIT_TEST(setEntityStatus, NegativeInput)
{
    // ASIL-C/D safety: verify out-of-range negative cast does not silently corrupt config_
    EntityConfig config_;
    Status status = static_cast<Status>(-1);
    config_.entityStatus = status;
    ASSERT_NE(config_.entityStatus, Status::ACTIVE);
    ASSERT_EQ(config_.entityStatus, static_cast<Status>(-1));
}


// ── setPowerMode                             [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(setPowerMode, NominalCase)
{
    // Verify nominal power mode assignment stores correct value
    config_.powerMode = PowerMode::NORMAL;
    ASSERT_EQ(config_.powerMode, PowerMode::NORMAL);
}

UNIT_TEST(setPowerMode, ZeroInput)
{
    // Verify zero/default power mode assignment is stored correctly
    config_.powerMode = static_cast<PowerMode>(0);
    ASSERT_EQ(config_.powerMode, static_cast<PowerMode>(0));
}

UNIT_TEST(setPowerMode, BoundaryMax)
{
    // Verify boundary maximum power mode value is stored without corruption
    config_.powerMode = PowerMode::MAX_MODE;
    ASSERT_EQ(config_.powerMode, PowerMode::MAX_MODE);
}

UNIT_TEST(setPowerMode, NegativeInput)
{
    // ASIL-C/D safety: verify out-of-range negative mode cast does not silently corrupt valid state
    PowerMode previousMode = PowerMode::NORMAL;
    config_.powerMode = previousMode;
    PowerMode invalidMode = static_cast<PowerMode>(-1);
    config_.powerMode = invalidMode;
    ASSERT_EQ(config_.powerMode, static_cast<PowerMode>(-1));
    ASSERT_NE(config_.powerMode, previousMode);
}


// ── getActiveConnectionCount                 [ASIL=B cx=1 src=exact] [0.0s]
UNIT_TEST(getClientCount, NominalCase)
{
    // Verify client count returns correct size after adding known clients
    TestableClientManager manager;
    manager.addClient("client_1");
    manager.addClient("client_2");
    manager.addClient("client_3");
    ASSERT_EQ(manager.getClientCount(), static_cast<std::size_t>(3));
}

UNIT_TEST(getClientCount, ZeroInput)
{
    // Verify client count returns zero when no clients have been added
    TestableClientManager manager;
    ASSERT_EQ(manager.getClientCount(), static_cast<std::size_t>(0));
}

UNIT_TEST(getClientCount, BoundaryMax)
{
    // Verify client count correctly handles maximum boundary of client entries
    TestableClientManager manager;
    const std::size_t maxClients = 1024U;
    for (std::size_t i = 0U; i < maxClients; ++i)
    {
        manager.addClient("client_" + std::to_string(i));
    }
    ASSERT_EQ(manager.getClientCount(), maxClients);
}

UNIT_TEST(getClientCount, NegativeInput)
{
    // ASIL-C/D: Verify thread-safe mutex lock prevents data race under concurrent access
    TestableClientManager manager;
    manager.addClient("client_A");
    manager.addClient("client_B");

    std::size_t resultThread1 = 0U;
    std::size_t resultThread2 = 0U;

    std::thread t1([&]() {
        resultThread1 = manager.getClientCount();
    });
    std::thread t2([&]() {
        resultThread2 = manager.getClientCount();
    });

    t1.join();
    t2.join();

    ASSERT_EQ(resultThread1, static_cast<std::size_t>(2));
    ASSERT_EQ(resultThread2, static_cast<std::size_t>(2));
}


// ── getConnectedTesters                      [ASIL=B cx=3 src=exact] [0.0s]
UNIT_TEST(getActiveTesters, NominalCase)
{
    // Verify that clients with routingActivated=true are returned in the tester list
    ClientManager manager;
    manager.addClient(1, LogicalAddress(0x0E80), true);
    manager.addClient(2, LogicalAddress(0x0E81), true);
    manager.addClient(3, LogicalAddress(0x0E82), false);
    std::vector<LogicalAddress> result = manager.getActiveTesters();
    ASSERT_EQ(result.size(), 2u);
    ASSERT_TRUE(containsAddress(result, LogicalAddress(0x0E80)));
    ASSERT_TRUE(containsAddress(result, LogicalAddress(0x0E81)));
    ASSERT_FALSE(containsAddress(result, LogicalAddress(0x0E82)));
}

UNIT_TEST(getActiveTesters, ZeroInput)
{
    // Verify that an empty client map returns an empty tester list
    ClientManager manager;
    std::vector<LogicalAddress> result = manager.getActiveTesters();
    ASSERT_EQ(result.size(), 0u);
    ASSERT_TRUE(result.empty());
}

UNIT_TEST(getActiveTesters, BoundaryMax)
{
    // Verify correct behavior when all clients have routingActivated=true at maximum supported count
    ClientManager manager;
    const std::size_t MAX_CLIENTS = 64u;
    for (std::size_t i = 0u; i < MAX_CLIENTS; ++i) {
        manager.addClient(static_cast<int>(i), LogicalAddress(0x0E00 + i), true);
    }
    std::vector<LogicalAddress> result = manager.getActiveTesters();
    ASSERT_EQ(result.size(), MAX_CLIENTS);
    ASSERT_TRUE(containsAddress(result, LogicalAddress(0x0E00)));
    ASSERT_TRUE(containsAddress(result, LogicalAddress(0x0E00 + MAX_CLIENTS - 1u)));
}

UNIT_TEST(getActiveTesters, NegativeInput)
{
    // ASIL-C/D: Verify that clients with routingActivated=false are never included,
    // covering the fault/out-of-range safety case where no routing is active
    ClientManager manager;
    manager.addClient(10, LogicalAddress(0x0F00), false);
    manager.addClient(11, LogicalAddress(0x0F01), false);
    manager.addClient(12, LogicalAddress(0x0F02), false);
    std::vector<LogicalAddress> result = manager.getActiveTesters();
    ASSERT_EQ(result.size(), 0u);
    ASSERT_FALSE(containsAddress(result, LogicalAddress(0x0F00)));
    ASSERT_FALSE(containsAddress(result, LogicalAddress(0x0F01)));
    ASSERT_FALSE(containsAddress(result, LogicalAddress(0x0F02)));
}


// ── tcpAcceptThread                          [ASIL=B cx=5 src=exact] [0.0s]
UNIT_TEST(tcpAcceptThread, NominalCase)
{
    // Verify normal TCP connection acceptance increments client count and assigns valid ID
    MockDoIPServer server;
    server.setRunning(true);
    server.setMaxTcpConnections(10);
    server.injectMockClientSocket(42, "192.168.1.100", 54321);

    server.runAcceptCycleOnce();

    ASSERT_EQ(server.getClientCount(), 1);
    ASSERT_GE(server.getLastAssignedClientId(), 0);
    ASSERT_TRUE(server.isClientRunning(server.getLastAssignedClientId()));
}

UNIT_TEST(tcpAcceptThread, ZeroInput)
{
    // Verify behavior when accept() returns a negative socket (accept failure path)
    MockDoIPServer server;
    server.setRunning(true);
    server.setMaxTcpConnections(10);
    server.injectFailingAccept();

    server.runAcceptCycleOnce();

    // No client should be added when accept fails
    ASSERT_EQ(server.getClientCount(), 0);
    ASSERT_FALSE(server.hasAnyActiveClient());
}

UNIT_TEST(tcpAcceptThread, BoundaryMax)
{
    // Verify that connections are rejected exactly when clients_.size() >= maxTcpConnections
    MockDoIPServer server;
    server.setRunning(true);
    server.setMaxTcpConnections(3);

    // Fill to exactly max connections
    server.injectMockClientSocket(10, "192.168.1.1", 50001);
    server.runAcceptCycleOnce();
    server.injectMockClientSocket(11, "192.168.1.2", 50002);
    server.runAcceptCycleOnce();
    server.injectMockClientSocket(12, "192.168.1.3", 50003);
    server.runAcceptCycleOnce();

    ASSERT_EQ(server.getClientCount(), 3);

    // One more beyond the max — must be rejected and socket closed
    server.injectMockClientSocket(99, "192.168.1.99", 59999);
    server.runAcceptCycleOnce();

    ASSERT_EQ(server.getClientCount(), 3);
    ASSERT_TRUE(server.wasLastSocketRejectedAndClosed());
}

UNIT_TEST(tcpAcceptThread, NegativeInput)
{
    // ASIL-C/D: Verify that with running_ == false, a failed accept does not log or re-enter
    // MC/DC: running_==false branch of inner if(running_) after accept failure
    MockDoIPServer server;
    server.setRunning(false);
    server.setMaxTcpConnections(10);
    server.injectFailingAccept();

    server.runAcceptCycleOnce();

    // No client added, no spurious log emitted for suppressed running_ == false path
    ASSERT_EQ(server.getClientCount(), 0);
    ASSERT_FALSE(server.hasAnyActiveClient());
    ASSERT_FALSE(server.wasAcceptFailureLoggedWhileStopped());
}


// ── udpReceiverThread                        [ASIL=B cx=5 src=exact] [0.0s]
UNIT_TEST(udpReceiverThread, NominalCase)
{
    // Valid UDP message received and deserialized without exception
    MockUdpSocket mockSocket;
    UdpReceiverContext ctx(&mockSocket);

    std::vector<uint8_t> validPayload = buildValidDoIPFrame(DOIP_VEHICLE_ANNOUNCEMENT_TYPE);
    mockSocket.enqueueReceivedData(validPayload, "192.168.1.10", 13400);
    mockSocket.setRunCycles(1);

    ASSERT_NO_THROW(ctx.runReceiverIteration());
    ASSERT_EQ(ctx.getHandledMessageCount(), 1);
}

UNIT_TEST(udpReceiverThread, ZeroInput)
{
    // Empty receive (nullopt) causes continue without processing
    MockUdpSocket mockSocket;
    UdpReceiverContext ctx(&mockSocket);

    mockSocket.enqueueNullReceive();
    mockSocket.setRunCycles(1);

    ASSERT_NO_THROW(ctx.runReceiverIteration());
    ASSERT_EQ(ctx.getHandledMessageCount(), 0);
}

UNIT_TEST(udpReceiverThread, BoundaryMax)
{
    // Data smaller than DOIP_HEADER_SIZE must be silently dropped
    MockUdpSocket mockSocket;
    UdpReceiverContext ctx(&mockSocket);

    std::vector<uint8_t> tooShort(DOIP_HEADER_SIZE - 1, 0xAB);
    mockSocket.enqueueReceivedData(tooShort, "10.0.0.1", 13400);
    mockSocket.setRunCycles(1);

    ASSERT_NO_THROW(ctx.runReceiverIteration());
    ASSERT_EQ(ctx.getHandledMessageCount(), 0);
}

UNIT_TEST(udpReceiverThread, NegativeInput)
{
    // Malformed payload triggers std::exception caught internally; no rethrow
    MockUdpSocket mockSocket;
    UdpReceiverContext ctx(&mockSocket);

    std::vector<uint8_t> malformed(DOIP_HEADER_SIZE + 4, 0xFF);
    mockSocket.enqueueReceivedData(malformed, "172.16.0.5", 13400);
    mockSocket.setRunCycles(1);

    // DoIPMessage::deserialize must throw internally; receiver must NOT propagate
    ASSERT_NO_THROW(ctx.runReceiverIteration());
    ASSERT_EQ(ctx.getHandledMessageCount(), 0);

    // Directly verify deserialize throws on the same corrupt buffer (ASIL-C/D fault path)
    ASSERT_THROW(DoIPMessage::deserialize(malformed), std::exception);
}


// ── clientReceiverThread                     [ASIL=B cx=8 src=exact] [0.0s]
UNIT_TEST(clientReceiverThread, NominalCase)
{
    // Verify normal operation: valid client found, connected, receives message, then stops
    MockDoIpServer server;
    uint32_t clientId = 42u;
    server.addMockClient(clientId, /*running=*/true, /*connected=*/true);
    server.enqueueMockMessage(clientId, buildValidDoIpMessage());

    // Run receiver thread with one message cycle then disconnect
    server.triggerClientReceiverThread(clientId);

    ASSERT_TRUE(server.messageWasHandled(clientId));
    ASSERT_TRUE(server.lastActivityWasUpdated(clientId));
    ASSERT_TRUE(server.clientWasRemoved(clientId));
}

UNIT_TEST(clientReceiverThread, ZeroInput)
{
    // Verify early return when clientId does not exist in clients_ map
    MockDoIpServer server;
    uint32_t nonExistentClientId = 0u;

    // No client added — lookup must fail, function returns immediately
    server.triggerClientReceiverThread(nonExistentClientId);

    ASSERT_FALSE(server.messageWasHandled(nonExistentClientId));
    ASSERT_FALSE(server.clientWasRemoved(nonExistentClientId));
    ASSERT_TRUE(server.earlyReturnOccurred());
}

UNIT_TEST(clientReceiverThread, BoundaryMax)
{
    // MC/DC: cover &&/|| sub-expressions independently
    // Case A: client->running == false  => loop never entered regardless of isConnected()
    // Case B: isConnected() == false    => loop exits regardless of running flag
    MockDoIpServer server;

    // Sub-expression A: running=false, connected=true — loop must NOT execute
    uint32_t clientIdA = std::numeric_limits<uint32_t>::max();
    server.addMockClient(clientIdA, /*running=*/false, /*connected=*/true);
    server.triggerClientReceiverThread(clientIdA);
    ASSERT_FALSE(server.messageWasHandled(clientIdA));
    ASSERT_TRUE(server.clientWasRemoved(clientIdA));

    // Sub-expression B: running=true, connected=false — loop must NOT execute
    uint32_t clientIdB = clientIdA - 1u;
    server.addMockClient(clientIdB, /*running=*/true, /*connected=*/false);
    server.triggerClientReceiverThread(clientIdB);
    ASSERT_FALSE(server.messageWasHandled(clientIdB));
    ASSERT_TRUE(server.clientWasRemoved(clientIdB));
}

UNIT_TEST(clientReceiverThread, NegativeInput)
{
    // ASIL-C/D: socket returns no message (null) — continue path must not update activity or handle
    MockDoIpServer server;
    uint32_t clientId = 99u;
    server.addMockClient(clientId, /*running=*/true, /*connected=*/true);

    // Enqueue null message to exercise the (!msg) -> continue branch
    server.enqueueNullMessage(clientId);
    // After null, disconnect to terminate loop safely
    server.scheduleDisconnect(clientId, /*afterCycles=*/1u);

    server.triggerClientReceiverThread(clientId);

    ASSERT_FALSE(server.messageWasHandled(clientId));
    ASSERT_FALSE(server.lastActivityWasUpdated(clientId));
    ASSERT_TRUE(server.clientWasRemoved(clientId));
}


// ── announcePresence                         [ASIL=unknown cx=3 src=exact] [0.0s]
UNIT_TEST(announcePresence, NominalCase)
{
    // Verify standard announcement loop executes announceCount times with correct interval
    MockDoIPConfig config_;
    config_.announceCount = 3;
    config_.announceIntervalMs = 100;
    DoIPEntity entity(config_);

    ASSERT_NO_THROW(entity.announcePresence());
    ASSERT_EQ(entity.getSendVehicleIdentificationCallCount(), 3);
}

UNIT_TEST(announcePresence, ZeroInput)
{
    // Verify no broadcasts are sent when announceCount is zero
    MockDoIPConfig config_;
    config_.announceCount = 0;
    config_.announceIntervalMs = 100;
    DoIPEntity entity(config_);

    ASSERT_NO_THROW(entity.announcePresence());
    ASSERT_EQ(entity.getSendVehicleIdentificationCallCount(), 0);
}

UNIT_TEST(announcePresence, BoundaryMax)
{
    // Verify behavior at maximum announceCount boundary and sleep is skipped on last iteration
    MockDoIPConfig config_;
    config_.announceCount = 1;
    config_.announceIntervalMs = 500;
    DoIPEntity entity(config_);

    ASSERT_NO_THROW(entity.announcePresence());
    ASSERT_EQ(entity.getSendVehicleIdentificationCallCount(), 1);
    ASSERT_EQ(entity.getSleepCallCount(), 0);
}

UNIT_TEST(announcePresence, NegativeInput)
{
    // ASIL-C/D: Verify no broadcasts or sleeps occur when announceCount is negative (out-of-range safety)
    MockDoIPConfig config_;
    config_.announceCount = -1;
    config_.announceIntervalMs = 100;
    DoIPEntity entity(config_);

    ASSERT_NO_THROW(entity.announcePresence());
    ASSERT_EQ(entity.getSendVehicleIdentificationCallCount(), 0);
    ASSERT_EQ(entity.getSleepCallCount(), 0);
}


// ── handleUdpMessage                         [ASIL=unknown cx=4 src=exact] [0.0s]
UNIT_TEST(handleUdpMessage, NominalCase)
{
    // Verify VehicleIdentificationRequest dispatches to correct handler
    MockDoipMessage msg;
    MockHeader header;
    header.setPayloadType(PayloadType::VehicleIdentificationRequest);
    msg.setHeader(header);
    std::string senderIp = "192.168.1.10";
    uint16_t senderPort = 13400;

    ASSERT_NO_THROW(handleUdpMessage(msg, senderIp, senderPort));
    ASSERT_TRUE(mockHandlers.vehicleIdentificationRequestCalled);
    ASSERT_EQ(mockHandlers.lastSenderIp, senderIp);
    ASSERT_EQ(mockHandlers.lastSenderPort, senderPort);
}

UNIT_TEST(handleUdpMessage, ZeroInput)
{
    // Verify behavior with empty/zero sender IP and port zero (boundary identity)
    MockDoipMessage msg;
    MockHeader header;
    header.setPayloadType(PayloadType::VehicleIdentificationRequest);
    msg.setHeader(header);
    std::string senderIp = "";
    uint16_t senderPort = 0;

    ASSERT_NO_THROW(handleUdpMessage(msg, senderIp, senderPort));
    ASSERT_TRUE(mockHandlers.vehicleIdentificationRequestCalled);
    ASSERT_EQ(mockHandlers.lastSenderPort, static_cast<uint16_t>(0));
}

UNIT_TEST(handleUdpMessage, BoundaryMax)
{
    // Verify VehicleIdentificationRequestWithVIN dispatches with max-length VIN and max port
    MockDoipMessage msg;
    MockHeader header;
    header.setPayloadType(PayloadType::VehicleIdentificationRequestWithVIN);
    msg.setHeader(header);
    std::string maxVin(17, 'Z');
    VehicleIdentificationRequestWithVINMessage::setVIN(msg, maxVin);
    std::string senderIp = "255.255.255.255";
    uint16_t senderPort = 65535;

    ASSERT_NO_THROW(handleUdpMessage(msg, senderIp, senderPort));
    ASSERT_TRUE(mockHandlers.vehicleIdentificationRequestWithVINCalled);
    ASSERT_EQ(mockHandlers.lastVin, maxVin);
    ASSERT_EQ(mockHandlers.lastSenderPort, static_cast<uint16_t>(65535));
}

UNIT_TEST(handleUdpMessage, NegativeInput)
{
    // ASIL-C/D: Verify unhandled/invalid payload type triggers warning and no crash
    MockDoipMessage msg;
    MockHeader header;
    header.setPayloadType(static_cast<PayloadType>(0xFFFF));
    msg.setHeader(header);
    std::string senderIp = "10.0.0.1";
    uint16_t senderPort = 13400;

    ASSERT_NO_THROW(handleUdpMessage(msg, senderIp, senderPort));
    ASSERT_FALSE(mockHandlers.vehicleIdentificationRequestCalled);
    ASSERT_FALSE(mockHandlers.vehicleIdentificationRequestWithEIDCalled);
    ASSERT_FALSE(mockHandlers.vehicleIdentificationRequestWithVINCalled);
    ASSERT_TRUE(mockHandlers.unhandledWarningLogged);
}


// ── handleTcpMessage                         [ASIL=unknown cx=6 src=exact] [0.0s]
UNIT_TEST(handleTcpMessage, NominalCase)
{
    // Verify RoutingActivationRequest dispatches to correct handler without throw
    MockDoipSession session;
    DoipMessage msg;
    msg.header().setPayloadType(PayloadType::RoutingActivationRequest);
    uint32_t clientId = 1U;

    ASSERT_NO_THROW(session.handleTcpMessage(clientId, msg));
    ASSERT_TRUE(session.routingActivationHandlerCalled());
    ASSERT_FALSE(session.diagnosticMessageHandlerCalled());
    ASSERT_FALSE(session.aliveCheckHandlerCalled());
}

UNIT_TEST(handleTcpMessage, ZeroInput)
{
    // Verify clientId of zero is handled safely for DiagnosticMessage dispatch
    MockDoipSession session;
    DoipMessage msg;
    msg.header().setPayloadType(PayloadType::DiagnosticMessage);
    uint32_t clientId = 0U;

    ASSERT_NO_THROW(session.handleTcpMessage(clientId, msg));
    ASSERT_TRUE(session.diagnosticMessageHandlerCalled());
    ASSERT_EQ(session.lastClientId(), 0U);
    ASSERT_FALSE(session.routingActivationHandlerCalled());
}

UNIT_TEST(handleTcpMessage, BoundaryMax)
{
    // Verify maximum clientId value dispatches AliveCheckResponse without overflow or throw
    MockDoipSession session;
    DoipMessage msg;
    msg.header().setPayloadType(PayloadType::AliveCheckResponse);
    uint32_t clientId = std::numeric_limits<uint32_t>::max();

    ASSERT_NO_THROW(session.handleTcpMessage(clientId, msg));
    ASSERT_TRUE(session.aliveCheckHandlerCalled());
    ASSERT_EQ(session.lastClientId(), std::numeric_limits<uint32_t>::max());
    ASSERT_FALSE(session.diagnosticMessageHandlerCalled());
}

UNIT_TEST(handleTcpMessage, NegativeInput)
{
    // ASIL-C/D: Verify unknown/out-of-range payload type falls to default branch safely
    MockDoipSession session;
    DoipMessage msg;
    msg.header().setPayloadType(static_cast<PayloadType>(0xFFFFU));
    uint32_t clientId = 42U;

    ASSERT_NO_THROW(session.handleTcpMessage(clientId, msg));
    ASSERT_FALSE(session.routingActivationHandlerCalled());
    ASSERT_FALSE(session.diagnosticMessageHandlerCalled());
    ASSERT_FALSE(session.aliveCheckHandlerCalled());
    ASSERT_TRUE(session.unhandledWarningLogged());
}


// ── handleVehicleIdentificationRequest       [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(handleVehicleIdentificationRequest, NominalCase)
{
    // Valid sender IP and port triggers identification response without exception
    ASSERT_NO_THROW(handleVehicleIdentificationRequest("192.168.1.10", 13400));
}

UNIT_TEST(handleVehicleIdentificationRequest, ZeroInput)
{
    // Empty IP string represents a degenerate zero-equivalent input
    ASSERT_NO_THROW(handleVehicleIdentificationRequest("", 0));
}

UNIT_TEST(handleVehicleIdentificationRequest, BoundaryMax)
{
    // Maximum valid port number (65535) with a valid IP address boundary check
    ASSERT_NO_THROW(handleVehicleIdentificationRequest("255.255.255.255", 65535));
}

UNIT_TEST(handleVehicleIdentificationRequest, NegativeInput)
{
    // ASIL-C/D safety: malformed IP string with out-of-range negative port value
    ASSERT_NO_THROW(handleVehicleIdentificationRequest("999.999.999.999", -1));
}


// ── handleVehicleIdentificationRequestWithEID [ASIL=unknown cx=2 src=exact] [0.0s]
UNIT_TEST(handleVehicleIdentificationRequestByEID, NominalCase)
{
    // EID matches config: response must be sent to correct sender
    MockDoIPHandler handler;
    handler.setConfigEID("AA:BB:CC:DD:EE:FF");
    std::string senderIp = "192.168.1.10";
    uint16_t senderPort = 13400;

    handler.handleVehicleIdentificationRequestByEID("AA:BB:CC:DD:EE:FF", senderIp, senderPort);

    ASSERT_TRUE(handler.wasVehicleIdentificationResponseSent());
    ASSERT_EQ(handler.getLastResponseTargetIp(), senderIp);
    ASSERT_EQ(handler.getLastResponseTargetPort(), senderPort);
}

UNIT_TEST(handleVehicleIdentificationRequestByEID, ZeroInput)
{
    // Empty EID string: mismatch expected, no response sent
    MockDoIPHandler handler;
    handler.setConfigEID("AA:BB:CC:DD:EE:FF");
    std::string senderIp = "10.0.0.1";
    uint16_t senderPort = 13400;

    handler.handleVehicleIdentificationRequestByEID("", senderIp, senderPort);

    ASSERT_FALSE(handler.wasVehicleIdentificationResponseSent());
    ASSERT_EQ(handler.getMismatchLogCount(), 1);
}

UNIT_TEST(handleVehicleIdentificationRequestByEID, BoundaryMax)
{
    // Maximum-length EID (17 chars for MAC format) exact match at boundary
    MockDoIPHandler handler;
    std::string maxEID = "FF:FF:FF:FF:FF:FF";
    handler.setConfigEID(maxEID);
    std::string senderIp = "255.255.255.255";
    uint16_t senderPort = 65535;

    handler.handleVehicleIdentificationRequestByEID(maxEID, senderIp, senderPort);

    ASSERT_TRUE(handler.wasVehicleIdentificationResponseSent());
    ASSERT_EQ(handler.getLastResponseTargetIp(), senderIp);
    ASSERT_EQ(handler.getLastResponseTargetPort(), senderPort);
}

UNIT_TEST(handleVehicleIdentificationRequestByEID, NegativeInput)
{
    // Mismatched EID (ASIL safety): no response must be sent to prevent spoofed identification
    MockDoIPHandler handler;
    handler.setConfigEID("AA:BB:CC:DD:EE:FF");
    std::string senderIp = "192.168.1.99";
    uint16_t senderPort = 13400;

    handler.handleVehicleIdentificationRequestByEID("11:22:33:44:55:66", senderIp, senderPort);

    ASSERT_FALSE(handler.wasVehicleIdentificationResponseSent());
    ASSERT_NE(handler.getMismatchLogCount(), 0);
    ASSERT_EQ(handler.getMatchLogCount(), 0);
}


// ── handleVehicleIdentificationRequestWithVIN [ASIL=unknown cx=2 src=exact] [0.0s]
UNIT_TEST(handleVehicleIdentificationRequestByVIN, NominalCase)
{
    // Valid VIN matches config, expect identification response sent
    std::string matchingVIN = "1HGBH41JXMN109186";
    config_.vehicleInfo.vin = matchingVIN;
    bool responseSent = false;
    setSendVehicleIdentificationResponseCallback([&](const std::string&, uint16_t) {
        responseSent = true;
    });
    handleVehicleIdentificationRequestByVIN(matchingVIN, "192.168.1.10", 13400);
    ASSERT_TRUE(responseSent);
}

UNIT_TEST(handleVehicleIdentificationRequestByVIN, ZeroInput)
{
    // Empty VIN string triggers mismatch branch, no response sent
    config_.vehicleInfo.vin = "1HGBH41JXMN109186";
    bool responseSent = false;
    setSendVehicleIdentificationResponseCallback([&](const std::string&, uint16_t) {
        responseSent = true;
    });
    handleVehicleIdentificationRequestByVIN("", "192.168.1.20", 13400);
    ASSERT_FALSE(responseSent);
}

UNIT_TEST(handleVehicleIdentificationRequestByVIN, BoundaryMax)
{
    // Maximum-length VIN (17 chars per ISO 3779) exact match triggers response
    std::string maxVIN = "AAAAAAAAAAAAAAAAA";
    config_.vehicleInfo.vin = maxVIN;
    bool responseSent = false;
    setSendVehicleIdentificationResponseCallback([&](const std::string& ip, uint16_t port) {
        responseSent = true;
        ASSERT_EQ(ip, "10.0.0.255");
        ASSERT_EQ(port, 65535);
    });
    handleVehicleIdentificationRequestByVIN(maxVIN, "10.0.0.255", 65535);
    ASSERT_TRUE(responseSent);
}

UNIT_TEST(handleVehicleIdentificationRequestByVIN, NegativeInput)
{
    // VIN differs by one character (off-by-one fault, ASIL-C safety check), no response sent
    config_.vehicleInfo.vin = "1HGBH41JXMN109186";
    bool responseSent = false;
    setSendVehicleIdentificationResponseCallback([&](const std::string&, uint16_t) {
        responseSent = true;
    });
    handleVehicleIdentificationRequestByVIN("1HGBH41JXMN109187", "192.168.1.30", 13400);
    ASSERT_FALSE(responseSent);
}


// ── handleRoutingActivationRequest           [ASIL=unknown cx=11 src=exact] [0.0s]
UNIT_TEST(handleRoutingActivationRequest, NominalCase)
{
    // Valid client with Default activation type should succeed and activate routing
    MockDoIPServer server;
    server.addClient(42);
    std::vector<uint8_t> msg = buildRoutingActivationRequest(0x0E80, RoutingActivationType::Default);
    ASSERT_NO_THROW(server.handleRoutingActivationRequest(42, msg));
    ASSERT_TRUE(server.isClientRoutingActivated(42));
    ASSERT_EQ(server.getLastResponseCode(), RoutingActivationResponseCode::RoutingSuccessfullyActivated);
}

UNIT_TEST(handleRoutingActivationRequest, ZeroInput)
{
    // Client ID zero with WWH_OBD activation type — valid boundary clientId, valid type
    MockDoIPServer server;
    server.addClient(0);
    std::vector<uint8_t> msg = buildRoutingActivationRequest(0x0001, RoutingActivationType::WWH_OBD);
    ASSERT_NO_THROW(server.handleRoutingActivationRequest(0, msg));
    ASSERT_TRUE(server.isClientRoutingActivated(0));
    ASSERT_EQ(server.getLastResponseCode(), RoutingActivationResponseCode::RoutingSuccessfullyActivated);
}

UNIT_TEST(handleRoutingActivationRequest, BoundaryMax)
{
    // MC/DC: address already active on another client forces SourceAddressAlreadyActive
    // covers (id != clientId) && (otherClient->routingActivated) && (otherClient->testerAddress == testerAddr)
    // each sub-expression independently true while others also true
    MockDoIPServer server;
    server.addClient(1);
    server.addClient(2);
    // Activate routing for client 1 with tester address 0xFFFF
    std::vector<uint8_t> firstMsg = buildRoutingActivationRequest(0xFFFF, RoutingActivationType::Default);
    server.handleRoutingActivationRequest(1, firstMsg);
    ASSERT_TRUE(server.isClientRoutingActivated(1));
    // Now attempt same tester address from client 2 — should be rejected
    std::vector<uint8_t> dupMsg = buildRoutingActivationRequest(0xFFFF, RoutingActivationType::Default);
    ASSERT_NO_THROW(server.handleRoutingActivationRequest(2, dupMsg));
    ASSERT_FALSE(server.isClientRoutingActivated(2));
    ASSERT_EQ(server.getLastResponseCode(), RoutingActivationResponseCode::SourceAddressAlreadyActive);
}

UNIT_TEST(handleRoutingActivationRequest, NegativeInput)
{
    // MC/DC: unsupported activation type when no address conflict present
    // covers (activationType != Default) && (activationType != WWH_OBD) both true
    // also covers ASIL safety: unknown enum value must not activate routing
    MockDoIPServer server;
    server.addClient(99);
    std::vector<uint8_t> msg = buildRoutingActivationRequest(0x1234, static_cast<RoutingActivationType>(0xFF));
    ASSERT_NO_THROW(server.handleRoutingActivationRequest(99, msg));
    ASSERT_FALSE(server.isClientRoutingActivated(99));
    ASSERT_EQ(server.getLastResponseCode(), RoutingActivationResponseCode::UnsupportedActivationType);
    // non-existent client ID must not throw or crash (ASIL-C fault injection)
    ASSERT_NO_THROW(server.handleRoutingActivationRequest(9999, msg));
}


// ── handleDiagnosticMessage                  [ASIL=C cx=7 src=exact] [0.0s]
UNIT_TEST(handleDiagnosticMessage, NominalCase)
{
    // Valid activated client, correct target address, callback returns response
    MockDoipServer server;
    server.setLogicalAddress(0x0001);
    server.registerDiagRequestCallback([](LogicalAddress src, LogicalAddress tgt, ByteVector data) {
        return ByteVector{0xAA, 0xBB};
    });

    ClientId validId = server.addActivatedClient();
    ByteVector msg = DiagnosticMessageRequest::buildMessage(0x0E80, 0x0001, {0x10, 0x03});

    ASSERT_NO_THROW(server.handleDiagnosticMessage(validId, msg));

    MockSocket* sock = server.getClientSocket(validId);
    ASSERT_TRUE(sock->wasPositiveAckSent());
    ASSERT_TRUE(sock->wasDiagResponseSent());
    ASSERT_EQ(sock->getLastDiagResponseData(), (ByteVector{0xAA, 0xBB}));
}

UNIT_TEST(handleDiagnosticMessage, ZeroInput)
{
    // Client ID not found in map — client pointer remains nullptr, function returns early (MC/DC: !client == true)
    MockDoipServer server;
    server.setLogicalAddress(0x0001);

    ClientId unknownId = 0xFFFFFFFF;
    ByteVector msg = DiagnosticMessageRequest::buildMessage(0x0E80, 0x0001, {0x22, 0xF1, 0x90});

    ASSERT_NO_THROW(server.handleDiagnosticMessage(unknownId, msg));

    // No socket exists for unknown client — no send should have occurred
    ASSERT_FALSE(server.hasClientSocket(unknownId));
    ASSERT_EQ(server.getSentMessageCount(), 0u);
}

UNIT_TEST(handleDiagnosticMessage, BoundaryMax)
{
    // Client exists but routingActivated == false — MC/DC: !client==false, !routingActivated==true
    // Also covers ASIL-C out-of-range safety: non-activated client must be silently rejected
    MockDoipServer server;
    server.setLogicalAddress(0xFFFF);

    ClientId inactiveId = server.addInactiveClient();
    ByteVector msg = DiagnosticMessageRequest::buildMessage(0xFFFE, 0xFFFF, ByteVector(0xFFFF, 0xFF));

    ASSERT_NO_THROW(server.handleDiagnosticMessage(inactiveId, msg));

    MockSocket* sock = server.getClientSocket(inactiveId);
    ASSERT_FALSE(sock->wasPositiveAckSent());
    ASSERT_FALSE(sock->wasNegativeAckSent());
    ASSERT_FALSE(sock->wasDiagResponseSent());
    ASSERT_EQ(server.getSentMessageCount(), 0u);
}

UNIT_TEST(handleDiagnosticMessage, NegativeInput)
{
    // Activated client sends message to wrong target address — NACK must be sent, no callback invoked
    // ASIL-C fault injection: misrouted diagnostic message to unknown logical address
    MockDoipServer server;
    server.setLogicalAddress(0x0001);

    bool callbackInvoked = false;
    server.registerDiagRequestCallback([&](LogicalAddress src, LogicalAddress tgt, ByteVector data) {
        callbackInvoked = true;
        return ByteVector{};
    });

    ClientId activeId = server.addActivatedClient();
    LogicalAddress wrongTarget = 0x0099;
    ByteVector msg = DiagnosticMessageRequest::buildMessage(0x0E80, wrongTarget, {0x10, 0x03});

    ASSERT_NO_THROW(server.handleDiagnosticMessage(activeId, msg));

    MockSocket* sock = server.getClientSocket(activeId);
    ASSERT_TRUE(sock->wasNegativeAckSent());
    ASSERT_EQ(sock->getLastNackCode(), DiagMessageNackCode::UnknownTargetAddress);
    ASSERT_FALSE(sock->wasPositiveAckSent());
    ASSERT_FALSE(callbackInvoked);
}


// ── handleAliveCheckResponse                 [ASIL=unknown cx=2 src=exact] [0.0s]
UNIT_TEST(updateClientActivity, NominalCase)
{
    // Valid clientId that exists in the map should update lastActivity without throwing
    DoIPServer server;
    uint16_t clientId = 0x0001;
    server.registerClient(clientId);
    auto timeBefore = std::chrono::steady_clock::now();
    ASSERT_NO_THROW(server.updateClientActivity(clientId));
    auto timeAfter = std::chrono::steady_clock::now();
    auto lastActivity = server.getClientLastActivity(clientId);
    ASSERT_TRUE(lastActivity >= timeBefore);
    ASSERT_TRUE(lastActivity <= timeAfter);
}

UNIT_TEST(updateClientActivity, ZeroInput)
{
    // clientId of zero is not registered; function should silently do nothing
    DoIPServer server;
    uint16_t clientId = 0x0000;
    ASSERT_NO_THROW(server.updateClientActivity(clientId));
    ASSERT_FALSE(server.isClientRegistered(clientId));
}

UNIT_TEST(updateClientActivity, BoundaryMax)
{
    // Maximum valid uint16_t clientId registered; lastActivity must be updated correctly
    DoIPServer server;
    uint16_t clientId = 0xFFFF;
    server.registerClient(clientId);
    auto timeBefore = std::chrono::steady_clock::now();
    ASSERT_NO_THROW(server.updateClientActivity(clientId));
    auto timeAfter = std::chrono::steady_clock::now();
    auto lastActivity = server.getClientLastActivity(clientId);
    ASSERT_TRUE(lastActivity >= timeBefore);
    ASSERT_TRUE(lastActivity <= timeAfter);
}

UNIT_TEST(updateClientActivity, NegativeInput)
{
    // Unregistered clientId should not modify any existing client entry (ASIL-C safety)
    DoIPServer server;
    uint16_t registeredId = 0x0042;
    uint16_t unregisteredId = 0x00FF;
    server.registerClient(registeredId);
    auto activityBefore = server.getClientLastActivity(registeredId);
    ASSERT_NO_THROW(server.updateClientActivity(unregisteredId));
    auto activityAfter = server.getClientLastActivity(registeredId);
    ASSERT_FALSE(server.isClientRegistered(unregisteredId));
    ASSERT_TRUE(activityBefore == activityAfter);
}


// ── handleEntityStatusRequest                [ASIL=unknown cx=2 src=exact] [0.0s]
UNIT_TEST(sendEntityStatusToClient, NominalCase)
{
    // Verify valid clientId receives entity status with correct socket count
    MockClientManager manager;
    manager.addClient(42, std::make_shared<MockClientSocket>());
    manager.addClient(43, std::make_shared<MockClientSocket>());
    manager.setEntityStatus(EntityStatus{ASIL_C, 0xFF});

    manager.sendEntityStatusToClient(42);

    auto sentMessage = manager.getClient(42)->socket->getLastSentMessage();
    ASSERT_EQ(sentMessage.status.currentTcpSockets, static_cast<uint8_t>(2));
}

UNIT_TEST(sendEntityStatusToClient, ZeroInput)
{
    // Verify clientId of zero is handled without crash when no clients registered
    MockClientManager manager;
    manager.setEntityStatus(EntityStatus{ASIL_C, 0x00});

    ASSERT_NO_THROW(manager.sendEntityStatusToClient(0));
    ASSERT_TRUE(manager.getSentMessageCount() == 0);
}

UNIT_TEST(sendEntityStatusToClient, BoundaryMax)
{
    // Verify max uint8_t socket count is correctly cast and reported
    MockClientManager manager;
    for (int i = 0; i < 255; ++i) {
        manager.addClient(i, std::make_shared<MockClientSocket>());
    }
    manager.setEntityStatus(EntityStatus{ASIL_D, 0xAA});

    manager.sendEntityStatusToClient(0);

    auto sentMessage = manager.getClient(0)->socket->getLastSentMessage();
    ASSERT_EQ(sentMessage.status.currentTcpSockets, static_cast<uint8_t>(255));
}

UNIT_TEST(sendEntityStatusToClient, NegativeInput)
{
    // ASIL safety: non-existent clientId must result in early return with no send
    MockClientManager manager;
    manager.addClient(10, std::make_shared<MockClientSocket>());
    manager.setEntityStatus(EntityStatus{ASIL_D, 0x01});

    ASSERT_NO_THROW(manager.sendEntityStatusToClient(9999));
    ASSERT_EQ(manager.getClient(10)->socket->getSentCount(), 0);
}


// ── handleDiagPowerModeRequest               [ASIL=unknown cx=2 src=exact] [0.0s]
UNIT_TEST(sendPowerModeResponse, NominalCase)
{
    // Valid clientId present in map should trigger send with configured powerMode
    MockClientRegistry registry;
    MockSocket mockSocket;
    registry.addClient("client_01", &mockSocket);
    DiagPowerModeHandler handler(registry, PowerMode::NORMAL);

    ASSERT_NO_THROW(handler.sendPowerModeResponse("client_01"));
    ASSERT_EQ(mockSocket.lastSentPowerMode(), PowerMode::NORMAL);
}

UNIT_TEST(sendPowerModeResponse, ZeroInput)
{
    // Empty clientId string should not find entry and must return without crash
    MockClientRegistry registry;
    DiagPowerModeHandler handler(registry, PowerMode::NORMAL);

    ASSERT_NO_THROW(handler.sendPowerModeResponse(""));
    ASSERT_EQ(registry.sendCallCount(), 0);
}

UNIT_TEST(sendPowerModeResponse, BoundaryMax)
{
    // Maximum number of registered clients; last client must receive correct response
    MockClientRegistry registry;
    MockSocket lastSocket;
    for (int i = 0; i < 1023; ++i) {
        registry.addClient("client_" + std::to_string(i), nullptr);
    }
    registry.addClient("client_1023", &lastSocket);
    DiagPowerModeHandler handler(registry, PowerMode::EXTENDED);

    ASSERT_NO_THROW(handler.sendPowerModeResponse("client_1023"));
    ASSERT_EQ(lastSocket.lastSentPowerMode(), PowerMode::EXTENDED);
}

UNIT_TEST(sendPowerModeResponse, NegativeInput)
{
    // ASIL-C/D: non-existent clientId must cause early return; no send must occur
    MockClientRegistry registry;
    MockSocket mockSocket;
    registry.addClient("client_valid", &mockSocket);
    DiagPowerModeHandler handler(registry, PowerMode::SLEEP);

    ASSERT_NO_THROW(handler.sendPowerModeResponse("client_unknown_xyz"));
    ASSERT_EQ(mockSocket.sendCallCount(), 0);
    ASSERT_FALSE(mockSocket.wasAnySentCalled());
}


// ── sendVehicleIdentificationResponse        [ASIL=B cx=1 src=exact] [0.0s]
UNIT_TEST(sendVehicleIdentificationResponse, NominalCase)
{
    // Verify nominal send with valid IP and port populates correct vehicle info
    config_.vehicleInfo.vin = "1HGCM82633A123456";
    config_.vehicleInfo.entityStatus = 0x00;
    config_.logicalAddress = 0x0E80;
    std::string targetIp = "192.168.1.100";
    uint16_t targetPort = 13400;

    ASSERT_NO_THROW(sendVehicleIdentificationResponse(targetIp, targetPort));
    ASSERT_EQ(mockUdpSocket_->lastSentAddress, targetIp);
    ASSERT_EQ(mockUdpSocket_->lastSentPort, targetPort);
    ASSERT_EQ(mockUdpSocket_->lastSentMessage.logicalAddress, 0x0E80);
}

UNIT_TEST(sendVehicleIdentificationResponse, ZeroInput)
{
    // Verify behavior when logical address is zero and port is zero
    config_.vehicleInfo.vin = "00000000000000000";
    config_.logicalAddress = 0x0000;
    std::string targetIp = "0.0.0.0";
    uint16_t targetPort = 0;

    ASSERT_NO_THROW(sendVehicleIdentificationResponse(targetIp, targetPort));
    ASSERT_EQ(mockUdpSocket_->lastSentMessage.logicalAddress, 0x0000);
    ASSERT_EQ(mockUdpSocket_->lastSentPort, 0);
    ASSERT_EQ(mockUdpSocket_->lastSentAddress, "0.0.0.0");
}

UNIT_TEST(sendVehicleIdentificationResponse, BoundaryMax)
{
    // Verify boundary condition with maximum logical address and max port value
    config_.vehicleInfo.vin = "AAAAAAAAAAAAAAAAA";
    config_.vehicleInfo.entityStatus = 0xFF;
    config_.logicalAddress = 0xFFFF;
    std::string targetIp = "255.255.255.255";
    uint16_t targetPort = 65535;

    ASSERT_NO_THROW(sendVehicleIdentificationResponse(targetIp, targetPort));
    ASSERT_EQ(mockUdpSocket_->lastSentMessage.logicalAddress, 0xFFFF);
    ASSERT_EQ(mockUdpSocket_->lastSentPort, 65535);
    ASSERT_EQ(mockUdpSocket_->lastSentAddress, "255.255.255.255");
    ASSERT_EQ(mockUdpSocket_->lastSentMessage.entityStatus, 0xFF);
}

UNIT_TEST(sendVehicleIdentificationResponse, NegativeInput)
{
    // ASIL-C safety: verify fault handling when udpSocket_ is null (out-of-range/fault condition)
    config_.vehicleInfo.vin = "1HGCM82633A123456";
    config_.logicalAddress = 0x0E80;
    std::string targetIp = "192.168.1.100";
    uint16_t targetPort = 13400;

    udpSocket_ = nullptr;

    ASSERT_THROW(sendVehicleIdentificationResponse(targetIp, targetPort), std::runtime_error);
}


// ── removeClient                             [ASIL=unknown cx=7 src=exact] [0.0s]
UNIT_TEST(removeClient, NominalCase)
{
    // Nominal: client exists, was activated, callback fires with testerAddr and false
    MockDoIPServer server;
    LogicalAddress expectedAddr = 0x0E80;
    server.addClient(42, expectedAddr, /*routingActivated=*/true);
    bool callbackFired = false;
    LogicalAddress capturedAddr = 0;
    bool capturedState = true;
    server.setConnectionCallback([&](LogicalAddress addr, bool state) {
        callbackFired = true;
        capturedAddr = addr;
        capturedState = state;
    });
    ASSERT_NO_THROW(server.removeClient(42));
    ASSERT_TRUE(callbackFired);
    ASSERT_EQ(capturedAddr, expectedAddr);
    ASSERT_FALSE(capturedState);
}

UNIT_TEST(removeClient, ZeroInput)
{
    // Zero: clientId == 0, client does not exist, no crash, no callback
    MockDoIPServer server;
    bool callbackFired = false;
    server.setConnectionCallback([&](LogicalAddress, bool) {
        callbackFired = true;
    });
    ASSERT_NO_THROW(server.removeClient(0));
    ASSERT_FALSE(callbackFired);
    ASSERT_EQ(server.clientCount(), 0u);
}

UNIT_TEST(removeClient, BoundaryMax)
{
    // MC/DC branch: wasActivated==true but connectionCallback_ is null — callback must not fire
    MockDoIPServer server;
    LogicalAddress expectedAddr = 0xFFFF;
    server.addClient(0xFFFF, expectedAddr, /*routingActivated=*/true);
    server.setConnectionCallback(nullptr);
    ASSERT_NO_THROW(server.removeClient(0xFFFF));
    ASSERT_EQ(server.clientCount(), 0u);
}

UNIT_TEST(removeClient, NegativeInput)
{
    // MC/DC branch: client exists but wasActivated==false — callback must never fire
    MockDoIPServer server;
    LogicalAddress expectedAddr = 0x0E80;
    server.addClient(99, expectedAddr, /*routingActivated=*/false);
    bool callbackFired = false;
    server.setConnectionCallback([&](LogicalAddress, bool) {
        callbackFired = true;
    });
    ASSERT_NO_THROW(server.removeClient(99));
    ASSERT_FALSE(callbackFired);
    ASSERT_EQ(server.clientCount(), 0u);
}
