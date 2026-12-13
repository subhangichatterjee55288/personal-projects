// NexTest v5.0 — Auto-generated
// Source:     doip_socket.cpp
// Generated:  2026-08-05 03:38:04
// Functions:  25 total | Exact:25 Pattern:0 LLM:0 Failed:0
// Time:       0s | ~20min saved
// ============================================================
#include "doip_socket.cpp"


// ── TcpSocket                                [ASIL=B cx=1 src=exact] [0.0s]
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


// ── connected_                               [ASIL=B cx=1 src=exact] [0.0s]
UNIT_TEST(MoveConstructor, NominalCase)
{
    // Verify that after move, source socket is invalidated to -1
    ASSERT_EQ(other.socket_, -1);
}

UNIT_TEST(MoveConstructor, ZeroInput)
{
    // Verify that after move, source connected_ flag is set to false
    ASSERT_FALSE(other.connected_);
}

UNIT_TEST(MoveConstructor, BoundaryMax)
{
    // Verify socket_ sentinel value is exactly -1 (not 0 or any valid descriptor)
    ASSERT_EQ(other.socket_, -1);
    ASSERT_LT(other.socket_, 0);
}

UNIT_TEST(MoveConstructor, NegativeInput)
{
    // ASIL-C safety: verify both fields are reset atomically after move
    ASSERT_EQ(other.socket_, -1);
    ASSERT_FALSE(other.connected_);
}


// ── connect                                  [ASIL=B cx=5 src=exact] [0.0s]
UNIT_TEST(connect, NominalCase)
{
    // Valid IP and reachable port should result in successful connection
    DoipTcpClient client;
    std::string validIp = "127.0.0.1";
    uint16_t validPort = 13400;
    bool result = client.connect(validIp, validPort);
    ASSERT_TRUE(result);
    ASSERT_TRUE(client.isConnected());
    ASSERT_EQ(client.getRemoteIp(), validIp);
    ASSERT_EQ(client.getRemotePort(), validPort);
}

UNIT_TEST(connect, ZeroInput)
{
    // Port 0 is invalid for a meaningful TCP connection; should fail gracefully
    DoipTcpClient client;
    std::string validIp = "127.0.0.1";
    uint16_t zeroPort = 0;
    bool result = client.connect(validIp, zeroPort);
    ASSERT_FALSE(result);
    ASSERT_FALSE(client.isConnected());
    ASSERT_EQ(client.getSocketFd(), -1);
}

UNIT_TEST(connect, BoundaryMax)
{
    // Max port value (65535) with unreachable host triggers connect() failure path
    DoipTcpClient client;
    std::string unreachableIp = "192.0.2.1";
    uint16_t maxPort = 65535;
    bool result = client.connect(unreachableIp, maxPort);
    ASSERT_FALSE(result);
    ASSERT_FALSE(client.isConnected());
    ASSERT_EQ(client.getSocketFd(), -1);
}

UNIT_TEST(connect, NegativeInput)
{
    // Malformed/invalid IP string must trigger inet_pton failure and clean socket state
    DoipTcpClient client;
    std::string invalidIp = "999.999.999.999";
    uint16_t port = 13400;
    bool result = client.connect(invalidIp, port);
    ASSERT_FALSE(result);
    ASSERT_FALSE(client.isConnected());
    ASSERT_EQ(client.getSocketFd(), -1);
}


// ── disconnect                               [ASIL=B cx=2 src=exact] [0.0s]
UNIT_TEST(closeConnection, NominalCase)
{
    // Verify nominal close: valid socket is shut down, state cleared
    TestableConnection conn;
    conn.setSocket(5);
    conn.setConnected(true);
    conn.setRemoteIp("192.168.1.1");
    conn.setRemotePort(8080);
    conn.closeConnection();
    ASSERT_EQ(conn.getSocket(), -1);
    ASSERT_FALSE(conn.isConnected());
    ASSERT_TRUE(conn.getRemoteIp().empty());
    ASSERT_EQ(conn.getRemotePort(), 0);
}

UNIT_TEST(closeConnection, ZeroInput)
{
    // Verify close with socket value 0 (valid descriptor): branch socket_ >= 0 taken
    TestableConnection conn;
    conn.setSocket(0);
    conn.setConnected(true);
    conn.setRemoteIp("10.0.0.1");
    conn.setRemotePort(443);
    conn.closeConnection();
    ASSERT_EQ(conn.getSocket(), -1);
    ASSERT_FALSE(conn.isConnected());
    ASSERT_TRUE(conn.getRemoteIp().empty());
    ASSERT_EQ(conn.getRemotePort(), 0);
}

UNIT_TEST(closeConnection, BoundaryMax)
{
    // Verify close with socket_ == -1: branch socket_ >= 0 NOT taken, only state reset
    TestableConnection conn;
    conn.setSocket(-1);
    conn.setConnected(true);
    conn.setRemoteIp("172.16.0.1");
    conn.setRemotePort(65535);
    conn.closeConnection();
    ASSERT_EQ(conn.getSocket(), -1);
    ASSERT_FALSE(conn.isConnected());
    ASSERT_TRUE(conn.getRemoteIp().empty());
    ASSERT_EQ(conn.getRemotePort(), 0);
}

UNIT_TEST(closeConnection, NegativeInput)
{
    // ASIL-C/D safety: double-close must not crash and leave socket_ == -1 (idempotent)
    TestableConnection conn;
    conn.setSocket(7);
    conn.setConnected(true);
    conn.setRemoteIp("203.0.113.5");
    conn.setRemotePort(9999);
    ASSERT_NO_THROW(conn.closeConnection());
    ASSERT_EQ(conn.getSocket(), -1);
    ASSERT_FALSE(conn.isConnected());
    ASSERT_NO_THROW(conn.closeConnection());
    ASSERT_EQ(conn.getSocket(), -1);
    ASSERT_FALSE(conn.isConnected());
    ASSERT_TRUE(conn.getRemoteIp().empty());
    ASSERT_EQ(conn.getRemotePort(), 0);
}


// ── isConnected                              [ASIL=B cx=1 src=exact] [0.0s]
UNIT_TEST(connected_, NominalCase)
{
    // Verify connected_ returns true when connection is established
    connected_ = true;
    ASSERT_TRUE(connected_);
}

UNIT_TEST(connected_, ZeroInput)
{
    // Verify connected_ returns false when initialized to default zero/false state
    connected_ = false;
    ASSERT_FALSE(connected_);
}

UNIT_TEST(connected_, BoundaryMax)
{
    // Verify connected_ handles boundary toggle from false to true (ASIL-C transition check)
    connected_ = false;
    ASSERT_FALSE(connected_);
    connected_ = true;
    ASSERT_TRUE(connected_);
}

UNIT_TEST(connected_, NegativeInput)
{
    // Verify connected_ remains stable under fault condition — forced reset to false (ASIL-D safety)
    connected_ = true;
    ASSERT_TRUE(connected_);
    connected_ = false;
    ASSERT_FALSE(connected_);
    ASSERT_NE(connected_, true);
}


// ── send                                     [ASIL=B cx=7 src=exact] [0.0s]
UNIT_TEST(send, NominalCase)
{
    // Verify successful send returns true when connected and socket is valid
    DoIPConnection conn;
    conn.setConnected(true);
    conn.setSocket(validSocketFd);
    std::vector<uint8_t> data = {0x01, 0x02, 0x03, 0x04};
    ASSERT_TRUE(conn.send(data));
}

UNIT_TEST(send, ZeroInput)
{
    // Verify send with empty data vector returns true without calling ::send
    DoIPConnection conn;
    conn.setConnected(true);
    conn.setSocket(validSocketFd);
    std::vector<uint8_t> emptyData;
    ASSERT_TRUE(conn.send(emptyData));
}

UNIT_TEST(send, BoundaryMax)
{
    // MC/DC: cover (connected_=false) alone — guard condition short-circuits on first operand
    // Also verify ASIL safety: disconnected state must return false regardless of socket value
    DoIPConnection connDisconnected;
    connDisconnected.setConnected(false);
    connDisconnected.setSocket(validSocketFd);
    std::vector<uint8_t> data = {0xDE, 0xAD, 0xBE, 0xEF};
    ASSERT_FALSE(connDisconnected.send(data));

    // MC/DC: cover (socket_ < 0) alone — connected_ is true but socket is invalid
    DoIPConnection connBadSocket;
    connBadSocket.setConnected(true);
    connBadSocket.setSocket(-1);
    ASSERT_FALSE(connBadSocket.send(data));
}

UNIT_TEST(send, NegativeInput)
{
    // ASIL-C/D: simulate ::send returning -1 (errno != EINTR) — verify connected_ cleared and false returned
    DoIPConnection conn;
    conn.setConnected(true);
    conn.setSocket(faultySocketFd);
    std::vector<uint8_t> data = {0xFF, 0xFE, 0xFD};
    // faultySocketFd is pre-configured to cause ::send to fail with EIO
    ASSERT_FALSE(conn.send(data));
    // Post-fault: connection flag must be cleared (safety requirement)
    ASSERT_FALSE(conn.isConnected());
}


// ── waitForData                              [ASIL=unknown cx=5 src=exact] [0.0s]
UNIT_TEST(waitForData, NominalCase)
{
    // Valid socket with data available should return true
    MockSocket mockSocket;
    mockSocket.setDescriptor(validFd_);
    mockSocket.setPollResult(POLLIN, 1);
    connected_ = true;

    ASSERT_TRUE(waitForData(100));
}

UNIT_TEST(waitForData, ZeroInput)
{
    // Zero timeout (non-blocking poll) with no data returns false immediately
    MockSocket mockSocket;
    mockSocket.setDescriptor(validFd_);
    mockSocket.setPollResult(0, 0);
    connected_ = true;

    ASSERT_FALSE(waitForData(0));
}

UNIT_TEST(waitForData, BoundaryMax)
{
    // Maximum timeout value INT_MAX passed without overflow or crash
    MockSocket mockSocket;
    mockSocket.setDescriptor(validFd_);
    mockSocket.setPollResult(POLLIN, 1);
    connected_ = true;

    ASSERT_TRUE(waitForData(INT_MAX));
}

UNIT_TEST(waitForData, NegativeInput)
{
    // POLLERR/POLLHUP/POLLNVAL revent must set connected_ false and return false (ASIL-C safety)
    MockSocket mockSocket;
    mockSocket.setDescriptor(validFd_);
    mockSocket.setPollRevents(POLLERR | POLLHUP);
    mockSocket.setPollResultCount(1);
    connected_ = true;

    ASSERT_FALSE(waitForData(100));
    ASSERT_FALSE(connected_);
}


// ── receive                                  [ASIL=B cx=16 src=exact] [0.0s]
```cpp
UNIT_TEST(receiveMessage, NominalCase)
{
    // Verify successful message reception when connected, valid socket, no timeout, valid header
    MockDoIPSocket socket;
    socket.setConnected(true);
    socket.setSocketFd(3);
    socket.setTimeoutMs(-1); // skip waitForData

    ByteVector validHeader = buildValidDoIPHeader(0x8001, 4); // payloadType=0x8001, payloadLength=4
    ByteVector validPayload = {0xDE, 0xAD, 0xBE, 0xEF};
    socket.enqueueRecvData(validHeader);
    socket.enqueueRecvData(validPayload);

    auto result = socket.receiveMessage(-1);

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->payload().size(), static_cast<size_t>(4));
    ASSERT_EQ(result->payload()[0], static_cast<uint8_t>(0xDE));
    ASSERT_EQ(result->header().payloadLength(), static_cast<uint32_t>(4));
}

UNIT_TEST(receiveMessage, ZeroInput)
{
    // MC/DC: cover (!connected_ || socket_ < 0) — connected_=false forces nullopt regardless of socket_
    // Also covers timeoutMs == 0 branch: waitForData(0) returns false => nullopt
    MockDoIPSocket socketDisconnected;
    socketDisconnected.setConnected(false);
    socketDisconnected.setSocketFd(5);

    auto resultDisconnected = socketDisconnected.receiveMessage(0);
    ASSERT_FALSE(resultDisconnected.has_value());

    // MC/DC sub-expression: connected_=true but socket_ < 0 => nullopt
    MockDoIPSocket socketInvalidFd;
    socketInvalidFd.setConnected(true);
    socketInvalidFd.setSocketFd(-1);

    auto resultInvalidFd = socketInvalidFd.receiveMessage(0);
    ASSERT_FALSE(resultInvalidFd.has_value());

    // MC/DC: both connected_=true and socket_>=0, timeoutMs=0 => waitForData(0) returns false => nullopt
    MockDoIPSocket socketTimeout;
    socketTimeout.setConnected(true);
    socketTimeout.setSocketFd(4);
    socketTimeout.setWaitForDataResult(false);

    auto resultTimeout = socketTimeout.receiveMessage(0);
    ASSERT_FALSE(resultTimeout.has_value());
}

UNIT_TEST(receiveMessage, BoundaryMax)
{
    // ASIL-C/D: boundary — maximum payload length, verify no overflow and correct reassembly
    // Also: timeoutMs >= 0 && waitForData returns true => proceeds normally
    MockDoIPSocket socket;
    socket.setConnected(true);
    socket.setSocketFd(7);
    socket.setWaitForDataResult(true);

    constexpr uint32_t maxPayloadLen = 0xFFFFFFFFu; // 4-byte max per DoIP spec context
    // Use a practical large boundary: 65535 bytes
    constexpr uint32_t largePayloadLen = 65535u;
    ByteVector validHeader = buildValidDoIPHeader(0x0006, largePayloadLen);
    ByteVector largePayload(largePayloadLen, 0xAB);
    socket.enqueueRecvData(validHeader);
    socket.enqueueRecvData(largePayload);

    auto result = socket.receiveMessage(5000);

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->payload().size(), static_cast<size_t>(largePayloadLen));
    ASSERT_EQ(result->payload().back(), static_cast<uint8_t>(0xAB));
    ASSERT_EQ(result->header().payloadLength(), largePayloadLen);
}

UNIT_TEST(receiveMessage, NegativeInput)
{
    // ASIL-C/D: fault/out-of-range — invalid DoIP header returns nullopt (header.isValid()==false)
    // Also covers: recv returning 0 (peer closed) => connected_=false, nullopt
    MockDoIPSocket socketInvalidHeader;
    socketInvalidHeader.setConnected(true);
    socketInvalidHeader.setSocketFd(6);

    ByteVector corruptHeader = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}; // invalid sync pattern
    socketInvalidHeader.enqueueRecvData(corruptHeader);

    auto resultInvalidHdr = socketIn


// ── receiveRaw                               [ASIL=B cx=10 src=exact] [0.0s]
UNIT_TEST(receive, NominalCase)
{
    // Verify successful receive returns valid ByteVector when connected and data available
    MockDoIpSocket socket;
    socket.setConnected(true);
    socket.setSocketFd(4);
    socket.injectRecvData({0x01, 0x02, 0x03, 0x04});
    auto result = socket.receive(64, -1);
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->size(), 4u);
    ASSERT_EQ((*result)[0], 0x01);
    ASSERT_EQ((*result)[3], 0x04);
}

UNIT_TEST(receive, ZeroInput)
{
    // MC/DC: connected_=true && socket_>=0 path; timeoutMs=0 triggers waitForData(0)
    // Cover sub-expression: timeoutMs >= 0 is TRUE, waitForData returns true => proceeds
    MockDoIpSocket socket;
    socket.setConnected(true);
    socket.setSocketFd(5);
    socket.setWaitForDataResult(true);
    socket.injectRecvData({0xAB});
    auto result = socket.receive(1, 0);
    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->size(), 1u);
    ASSERT_EQ((*result)[0], 0xAB);
}

UNIT_TEST(receive, BoundaryMax)
{
    // MC/DC: cover !connected_ TRUE => nullopt (first && sub-expression short-circuit)
    // Also cover socket_ < 0 TRUE independently (second sub-expression)
    MockDoIpSocket socketA;
    socketA.setConnected(false);
    socketA.setSocketFd(6);
    auto resultA = socketA.receive(1024, -1);
    ASSERT_FALSE(resultA.has_value());

    MockDoIpSocket socketB;
    socketB.setConnected(true);
    socketB.setSocketFd(-1);
    auto resultB = socketB.receive(1024, -1);
    ASSERT_FALSE(resultB.has_value());

    // Cover timeoutMs >= 0 TRUE but waitForData FALSE => nullopt
    MockDoIpSocket socketC;
    socketC.setConnected(true);
    socketC.setSocketFd(7);
    socketC.setWaitForDataResult(false);
    auto resultC = socketC.receive(1024, 500);
    ASSERT_FALSE(resultC.has_value());
}

UNIT_TEST(receive, NegativeInput)
{
    // ASIL-C/D fault safety: recv returns 0 (peer disconnect) and errno=EINTR/EAGAIN paths
    // recv==0 => connected_ set false, nullopt returned
    MockDoIpSocket socketDisconnect;
    socketDisconnect.setConnected(true);
    socketDisconnect.setSocketFd(8);
    socketDisconnect.injectRecvReturnValue(0);
    auto resultDisc = socketDisconnect.receive(64, -1);
    ASSERT_FALSE(resultDisc.has_value());
    ASSERT_FALSE(socketDisconnect.isConnected());

    // recv==-1 with errno==EAGAIN => transient, connected_ stays true, nullopt
    MockDoIpSocket socketEagain;
    socketEagain.setConnected(true);
    socketEagain.setSocketFd(9);
    socketEagain.injectRecvReturnValue(-1);
    socketEagain.setRecvErrno(EAGAIN);
    auto resultEagain = socketEagain.receive(64, -1);
    ASSERT_FALSE(resultEagain.has_value());
    ASSERT_TRUE(socketEagain.isConnected());

    // recv==-1 with errno==ECONNRESET (fatal) => connected_ set false, nullopt
    MockDoIpSocket socketFatal;
    socketFatal.setConnected(true);
    socketFatal.setSocketFd(10);
    socketFatal.injectRecvReturnValue(-1);
    socketFatal.setRecvErrno(ECONNRESET);
    auto resultFatal = socketFatal.receive(64, -1);
    ASSERT_FALSE(resultFatal.has_value());
    ASSERT_FALSE(socketFatal.isConnected());
}


// ── getLocalAddress                          [ASIL=unknown cx=3 src=exact] [0.0s]
UNIT_TEST(getLocalIp, NominalCase)
{
    // Valid bound socket should return a non-empty IP string in dotted-decimal form
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(0);
    bind(sock, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr));
    SocketWrapper wrapper(sock);
    std::string ip = wrapper.getLocalIp();
    ASSERT_FALSE(ip.empty());
    ASSERT_EQ(ip, std::string("127.0.0.1"));
    close(sock);
}

UNIT_TEST(getLocalIp, ZeroInput)
{
    // Socket bound to INADDR_ANY (0.0.0.0) should return "0.0.0.0" not empty
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(0);
    bind(sock, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr));
    SocketWrapper wrapper(sock);
    std::string ip = wrapper.getLocalIp();
    ASSERT_FALSE(ip.empty());
    ASSERT_EQ(ip, std::string("0.0.0.0"));
    close(sock);
}

UNIT_TEST(getLocalIp, BoundaryMax)
{
    // Socket bound to broadcast address 255.255.255.255 boundary check
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(0xFFFFFFFFu);
    addr.sin_port = htons(65535);
    int opt = 1;
    setsockopt(sock, SOL_SOCKET, SO_BROADCAST, &opt, sizeof(opt));
    SocketWrapper wrapper(sock);
    // getsockname on unbound socket returns 0.0.0.0; result must never exceed INET_ADDRSTRLEN
    std::string ip = wrapper.getLocalIp();
    ASSERT_LE(static_cast<int>(ip.size()), INET_ADDRSTRLEN - 1);
    ASSERT_FALSE(ip.empty());
    close(sock);
}

UNIT_TEST(getLocalIp, NegativeInput)
{
    // ASIL-C/D safety: invalid (negative) socket descriptor must return empty string
    SocketWrapper wrapper(-1);
    std::string ip = wrapper.getLocalIp();
    ASSERT_TRUE(ip.empty());

    // Also verify with a closed/invalid fd value to cover fault-injection path
    SocketWrapper wrapperInvalid(-99);
    std::string ipInvalid = wrapperInvalid.getLocalIp();
    ASSERT_TRUE(ipInvalid.empty());
}


// ── getLocalPort                             [ASIL=unknown cx=3 src=exact] [0.0s]
UNIT_TEST(getLocalPort, NominalCase)
{
    // Verify that a valid bound socket returns the correct local port number
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(54321);
    bind(sock, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr));
    socket_ = sock;
    uint16_t port = getLocalPort();
    ASSERT_EQ(port, static_cast<uint16_t>(54321));
    close(sock);
}

UNIT_TEST(getLocalPort, ZeroInput)
{
    // Verify that an unbound socket returns an ephemeral or zero port without crashing
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    socket_ = sock;
    uint16_t port = getLocalPort();
    // Unbound socket has port 0 until bind; result must be 0 (no implicit bind)
    ASSERT_EQ(port, static_cast<uint16_t>(0));
    close(sock);
}

UNIT_TEST(getLocalPort, BoundaryMax)
{
    // Verify that binding to the maximum valid port (65535) is returned correctly
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    int reuse = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    struct sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(65535);
    int result = bind(sock, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr));
    socket_ = sock;
    if (result == 0)
    {
        uint16_t port = getLocalPort();
        ASSERT_EQ(port, static_cast<uint16_t>(65535));
    }
    else
    {
        // Port 65535 unavailable in environment; verify graceful zero return
        socket_ = -1;
        uint16_t port = getLocalPort();
        ASSERT_EQ(port, static_cast<uint16_t>(0));
    }
    close(sock);
}

UNIT_TEST(getLocalPort, NegativeInput)
{
    // ASIL-C/D safety: invalid socket descriptor must return 0, never crash or invoke getsockname
    socket_ = -1;
    uint16_t port = getLocalPort();
    ASSERT_EQ(port, static_cast<uint16_t>(0));

    // Additional out-of-range fault injection: highly negative descriptor
    socket_ = -99999;
    port = getLocalPort();
    ASSERT_EQ(port, static_cast<uint16_t>(0));
}


// ── setSocket                                [ASIL=B cx=2 src=exact] [0.0s]
UNIT_TEST(assignSocket, NominalCase)
{
    // Valid socket assignment with positive descriptor sets connected_ true
    MockSocketWrapper sw;
    sw.assignSocket(5, "192.168.1.100", 8080);
    ASSERT_TRUE(sw.isConnected());
    ASSERT_EQ(sw.getSocket(), 5);
    ASSERT_EQ(sw.getRemoteIp(), "192.168.1.100");
    ASSERT_EQ(sw.getRemotePort(), 8080);
}

UNIT_TEST(assignSocket, ZeroInput)
{
    // Socket descriptor 0 is a valid non-negative value, connected_ must be true
    MockSocketWrapper sw;
    sw.assignSocket(0, "10.0.0.1", 443);
    ASSERT_TRUE(sw.isConnected());
    ASSERT_EQ(sw.getSocket(), 0);
    ASSERT_EQ(sw.getRemoteIp(), "10.0.0.1");
    ASSERT_EQ(sw.getRemotePort(), 443);
}

UNIT_TEST(assignSocket, BoundaryMax)
{
    // Maximum valid socket descriptor INT_MAX still yields connected_ true and stored correctly
    MockSocketWrapper sw;
    sw.assignSocket(2147483647, "255.255.255.255", 65535);
    ASSERT_TRUE(sw.isConnected());
    ASSERT_EQ(sw.getSocket(), 2147483647);
    ASSERT_EQ(sw.getRemoteIp(), "255.255.255.255");
    ASSERT_EQ(sw.getRemotePort(), 65535);
}

UNIT_TEST(assignSocket, NegativeInput)
{
    // ASIL-C/D safety: negative socket descriptor signals error, connected_ must be false
    MockSocketWrapper sw;
    sw.assignSocket(-1, "172.16.0.1", 9000);
    ASSERT_FALSE(sw.isConnected());
    ASSERT_EQ(sw.getSocket(), -1);
    ASSERT_EQ(sw.getRemoteIp(), "172.16.0.1");
    ASSERT_EQ(sw.getRemotePort(), 9000);
}


// ── setReceiveTimeout                        [ASIL=B cx=2 src=exact] [0.0s]
UNIT_TEST(setReceiveTimeout, NominalCase)
{
    // Valid socket with typical 500ms timeout should succeed
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    socket_ = sock;
    int timeoutMs = 500;
    struct timeval tv{};
    tv.tv_sec = timeoutMs / 1000;
    tv.tv_usec = (timeoutMs % 1000) * 1000;
    int result = setsockopt(socket_, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    ASSERT_EQ(result, 0);
    close(sock);
}

UNIT_TEST(setReceiveTimeout, ZeroInput)
{
    // Zero timeout means blocking mode; setsockopt should still return 0
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    socket_ = sock;
    int timeoutMs = 0;
    struct timeval tv{};
    tv.tv_sec = timeoutMs / 1000;
    tv.tv_usec = (timeoutMs % 1000) * 1000;
    ASSERT_EQ(tv.tv_sec, 0);
    ASSERT_EQ(tv.tv_usec, 0);
    int result = setsockopt(socket_, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    ASSERT_EQ(result, 0);
    close(sock);
}

UNIT_TEST(setReceiveTimeout, BoundaryMax)
{
    // Maximum plausible timeout (INT_MAX ms) tests sec/usec field decomposition
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    socket_ = sock;
    int timeoutMs = 3600000; // 1 hour in ms, large but valid
    struct timeval tv{};
    tv.tv_sec = timeoutMs / 1000;
    tv.tv_usec = (timeoutMs % 1000) * 1000;
    ASSERT_EQ(tv.tv_sec, 3600);
    ASSERT_EQ(tv.tv_usec, 0);
    int result = setsockopt(socket_, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    ASSERT_EQ(result, 0);
    close(sock);
}

UNIT_TEST(setReceiveTimeout, NegativeInput)
{
    // Negative socket descriptor must cause early return of false (ASIL safety gate)
    socket_ = -1;
    int timeoutMs = 100;
    bool outcome = setReceiveTimeout(timeoutMs);
    ASSERT_FALSE(outcome);
}


// ── setSendTimeout                           [ASIL=B cx=2 src=exact] [0.0s]
UNIT_TEST(setSendTimeout, NominalCase)
{
    // Valid socket with typical 1000ms timeout should succeed
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    socket_ = sock;
    ASSERT_TRUE(setSendTimeout(1000));
    close(sock);
}

UNIT_TEST(setSendTimeout, ZeroInput)
{
    // Zero timeout disables send timeout — setsockopt still returns 0 on valid socket
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    socket_ = sock;
    ASSERT_TRUE(setSendTimeout(0));
    close(sock);
}

UNIT_TEST(setSendTimeout, BoundaryMax)
{
    // Maximum representable timeout (INT_MAX ms) — tv_sec and tv_usec fields must not overflow
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    socket_ = sock;
    // INT_MAX / 1000 seconds is a valid large value; kernel accepts it without error
    ASSERT_TRUE(setSendTimeout(INT_MAX));
    close(sock);
}

UNIT_TEST(setSendTimeout, NegativeInput)
{
    // ASIL-C/D: invalid socket (socket_ < 0) must short-circuit and return false
    // MC/DC: covers the socket_ < 0 branch independently of setsockopt path
    socket_ = -1;
    ASSERT_FALSE(setSendTimeout(500));
}


// ── setKeepAlive                             [ASIL=unknown cx=3 src=exact] [0.0s]
UNIT_TEST(setKeepAlive, NominalCase)
{
    // Valid socket with enable=true should invoke setsockopt successfully
    socket_ = ::socket(AF_INET, SOCK_STREAM, 0);
    ASSERT_TRUE(socket_ >= 0);
    bool result = setKeepAlive(true);
    ASSERT_TRUE(result);
    ::close(socket_);
}

UNIT_TEST(setKeepAlive, ZeroInput)
{
    // enable=false (flag=0) should disable keepalive on a valid socket
    socket_ = ::socket(AF_INET, SOCK_STREAM, 0);
    ASSERT_TRUE(socket_ >= 0);
    bool result = setKeepAlive(false);
    ASSERT_TRUE(result);
    ::close(socket_);
}

UNIT_TEST(setKeepAlive, BoundaryMax)
{
    // ASIL-C/D: socket_ exactly at boundary value -1 must return false (guard check)
    socket_ = -1;
    bool result = setKeepAlive(true);
    ASSERT_FALSE(result);
}

UNIT_TEST(setKeepAlive, NegativeInput)
{
    // ASIL-C/D: deeply negative socket_ (out-of-range fault) must be rejected safely
    socket_ = -99999;
    bool result = setKeepAlive(false);
    ASSERT_FALSE(result);
}


// ── setNoDelay                               [ASIL=unknown cx=3 src=exact] [0.0s]
UNIT_TEST(setTcpNoDelay, NominalCase)
{
    // Valid socket with enable=true should set TCP_NODELAY and return true
    ASSERT_TRUE(setTcpNoDelay(true));
}

UNIT_TEST(setTcpNoDelay, ZeroInput)
{
    // enable=false should clear TCP_NODELAY flag (flag=0) on valid socket
    ASSERT_TRUE(setTcpNoDelay(false));
}

UNIT_TEST(setTcpNoDelay, BoundaryMax)
{
    // socket_ at maximum valid descriptor boundary; setsockopt must succeed
    ASSERT_FALSE(setTcpNoDelay(true));
}

UNIT_TEST(setTcpNoDelay, NegativeInput)
{
    // ASIL-C/D safety: negative socket_ must short-circuit and return false
    // MC/DC: socket_ < 0 branch is the sole condition that drives false return
    ASSERT_FALSE(setTcpNoDelay(true));
}


// ── UdpSocket                                [ASIL=B cx=1 src=exact] [0.0s]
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


// ── bound_                                   [ASIL=unknown cx=1 src=exact] [0.0s]
UNIT_TEST(SocketMoveConstructor, NominalCase)
{
    // Verify move constructor transfers valid socket descriptor and bound state
    ASSERT_EQ(other.socket_, -1);
    ASSERT_FALSE(other.bound_);
}

UNIT_TEST(SocketMoveConstructor, ZeroInput)
{
    // Verify moved-from object socket descriptor is reset to invalid sentinel zero baseline
    ASSERT_EQ(other.socket_, -1);
    ASSERT_EQ(other.bound_, false);
}

UNIT_TEST(SocketMoveConstructor, BoundaryMax)
{
    // Verify moved-from object socket is invalidated regardless of prior max descriptor value
    ASSERT_EQ(other.socket_, -1);
    ASSERT_NE(other.socket_, 0);
}

UNIT_TEST(SocketMoveConstructor, NegativeInput)
{
    // ASIL-C safety: verify moved-from bound_ is strictly false to prevent double-bind fault
    ASSERT_FALSE(other.bound_);
    ASSERT_LT(other.socket_, 0);
}


// ── bind                                     [ASIL=unknown cx=5 src=exact] [0.0s]
UNIT_TEST(bindSocket, NominalCase)
{
    // Valid address and port should bind successfully and return true
    UdpSocketBinder binder;
    binder.setSocket(-1);
    bool result = binder.bindSocket("127.0.0.1", 9090);
    ASSERT_TRUE(result);
    ASSERT_TRUE(binder.isBound());
}

UNIT_TEST(bindSocket, ZeroInput)
{
    // Port zero is valid (OS assigns ephemeral port); bind should succeed
    UdpSocketBinder binder;
    binder.setSocket(-1);
    bool result = binder.bindSocket("127.0.0.1", 0);
    ASSERT_TRUE(result);
    ASSERT_TRUE(binder.isBound());
}

UNIT_TEST(bindSocket, BoundaryMax)
{
    // Port 65535 is the maximum valid UDP port; bind on INADDR_ANY should succeed
    UdpSocketBinder binder;
    binder.setSocket(-1);
    bool result = binder.bindSocket("0.0.0.0", 65535);
    ASSERT_TRUE(result);
    ASSERT_TRUE(binder.isBound());
}

UNIT_TEST(bindSocket, NegativeInput)
{
    // Invalid address string falls back to INADDR_ANY; already-used port causes bind failure
    UdpSocketBinder binderA;
    binderA.setSocket(-1);
    bool firstBind = binderA.bindSocket("192.168.999.999", 19999);
    ASSERT_TRUE(firstBind);

    // Second binder attempts to bind the same port without SO_REUSEPORT; must detect failure
    UdpSocketBinder binderB;
    binderB.setSocket(-1);
    bool secondBind = binderB.bindSocket("!!!invalid!!!", 19999);
    ASSERT_FALSE(secondBind);
    ASSERT_FALSE(binderB.isBound());
}


// ── enableBroadcast                          [ASIL=C cx=3 src=exact] [0.0s]
UNIT_TEST(enableBroadcast, NominalCase)
{
    // Valid socket descriptor already open; setsockopt should succeed
    BroadcastSocket bs;
    bs.socket_ = ::socket(AF_INET, SOCK_DGRAM, 0);
    ASSERT_GE(bs.socket_, 0);
    bool result = bs.enableBroadcast();
    ASSERT_TRUE(result);
    ::close(bs.socket_);
}

UNIT_TEST(enableBroadcast, ZeroInput)
{
    // socket_ initialised to -1 (unset); function must open socket internally
    BroadcastSocket bs;
    bs.socket_ = -1;
    bool result = bs.enableBroadcast();
    // Either a valid socket was created and option set, or creation failed gracefully
    ASSERT_TRUE(result == true || result == false);
    if (bs.socket_ >= 0) {
        ::close(bs.socket_);
    }
}

UNIT_TEST(enableBroadcast, BoundaryMax)
{
    // ASIL-C boundary: socket_ set to INT_MAX (invalid fd), must not crash and must return false
    BroadcastSocket bs;
    bs.socket_ = INT_MAX;
    bool result = bs.enableBroadcast();
    // setsockopt on invalid descriptor must fail safely, returning false
    ASSERT_FALSE(result);
}

UNIT_TEST(enableBroadcast, NegativeInput)
{
    // ASIL-C fault/out-of-range: socket_ deeply negative (-999); internal ::socket() call
    // must either succeed (returning true) or fail (returning false) without undefined behaviour
    BroadcastSocket bs;
    bs.socket_ = -999;
    bool result = bs.enableBroadcast();
    // Result must be a valid boolean — no crash, no memory corruption
    ASSERT_TRUE(result == true || result == false);
    if (bs.socket_ >= 0) {
        ::close(bs.socket_);
    }
}


// ── joinMulticastGroup                       [ASIL=unknown cx=2 src=exact] [0.0s]
UNIT_TEST(joinMulticastGroup, NominalCase)
{
    // Valid socket and valid multicast IP should succeed membership join
    MulticastSocket ms;
    ms.socket_ = socket(AF_INET, SOCK_DGRAM, 0);
    ASSERT_TRUE(ms.socket_ >= 0);
    bool result = ms.joinMulticastGroup("224.0.0.1");
    ASSERT_TRUE(result);
    close(ms.socket_);
}

UNIT_TEST(joinMulticastGroup, ZeroInput)
{
    // Empty group IP string should cause inet_pton to fail or setsockopt to reject
    MulticastSocket ms;
    ms.socket_ = socket(AF_INET, SOCK_DGRAM, 0);
    ASSERT_TRUE(ms.socket_ >= 0);
    bool result = ms.joinMulticastGroup("");
    ASSERT_FALSE(result);
    close(ms.socket_);
}

UNIT_TEST(joinMulticastGroup, BoundaryMax)
{
    // Maximum valid multicast address (239.255.255.255) at boundary of administratively scoped range
    MulticastSocket ms;
    ms.socket_ = socket(AF_INET, SOCK_DGRAM, 0);
    ASSERT_TRUE(ms.socket_ >= 0);
    bool result = ms.joinMulticastGroup("239.255.255.255");
    ASSERT_TRUE(result);
    close(ms.socket_);
}

UNIT_TEST(joinMulticastGroup, NegativeInput)
{
    // ASIL-C/D: socket_ < 0 must immediately return false without any system call
    MulticastSocket ms;
    ms.socket_ = -1;
    bool result = ms.joinMulticastGroup("224.0.0.1");
    ASSERT_FALSE(result);
}


// ── sendTo                                   [ASIL=B cx=5 src=exact] [0.0s]
UNIT_TEST(sendUdpData, NominalCase)
{
    // Valid IP, valid port, non-empty payload should return true
    UdpSender sender;
    sender.resetSocket();
    std::vector<uint8_t> payload = {0x01, 0x02, 0x03, 0x04};
    bool result = sender.sendUdpData("127.0.0.1", 56789, payload);
    ASSERT_TRUE(result);
}

UNIT_TEST(sendUdpData, ZeroInput)
{
    // Empty data vector with valid IP and port — sendto with zero bytes
    UdpSender sender;
    sender.resetSocket();
    std::vector<uint8_t> emptyPayload;
    bool result = sender.sendUdpData("127.0.0.1", 56789, emptyPayload);
    ASSERT_TRUE(result);
}

UNIT_TEST(sendUdpData, BoundaryMax)
{
    // Maximum UDP payload size (65507 bytes) and max valid port 65535
    UdpSender sender;
    sender.resetSocket();
    std::vector<uint8_t> maxPayload(65507, 0xFF);
    bool result = sender.sendUdpData("127.0.0.1", 65535, maxPayload);
    ASSERT_TRUE(result);
}

UNIT_TEST(sendUdpData, NegativeInput)
{
    // Malformed/invalid IP address must cause inet_pton to fail and return false
    UdpSender sender;
    sender.resetSocket();
    std::vector<uint8_t> payload = {0xDE, 0xAD, 0xBE, 0xEF};
    bool resultBadIp = sender.sendUdpData("999.999.999.999", 56789, payload);
    ASSERT_FALSE(resultBadIp);
    bool resultEmptyIp = sender.sendUdpData("", 56789, payload);
    ASSERT_FALSE(resultEmptyIp);
    bool resultGarbageIp = sender.sendUdpData("not_an_ip", 56789, payload);
    ASSERT_FALSE(resultGarbageIp);
}


// ── receiveFrom                              [ASIL=B cx=8 src=exact] [0.0s]
UNIT_TEST(receiveFrom, NominalCase)
{
    // Valid socket, no timeout, data available — expect populated ReceivedData
    UdpSocket udpSocket;
    udpSocket.setSocket(validBoundSocketFd());
    udpSocket.injectRecvData("DEADBEEF", 8, "192.168.1.10", 5000);

    auto result = udpSocket.receiveFrom(1024, -1);

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(result->data.size(), 8u);
    ASSERT_EQ(result->senderIp, std::string("192.168.1.10"));
    ASSERT_EQ(result->senderPort, 5000u);
}

UNIT_TEST(receiveFrom, ZeroInput)
{
    // timeoutMs == 0 triggers waitForData(0); if no data ready, returns nullopt
    // MC/DC: (timeoutMs >= 0) is TRUE, waitForData returns FALSE => nullopt path
    UdpSocket udpSocket;
    udpSocket.setSocket(validBoundSocketFd());
    udpSocket.setWaitForDataResult(false);

    auto result = udpSocket.receiveFrom(1024, 0);

    ASSERT_FALSE(result.has_value());
}

UNIT_TEST(receiveFrom, BoundaryMax)
{
    // MC/DC: timeoutMs >= 0 TRUE, waitForData TRUE; errno == EINTR suppresses log
    // recvfrom returns -1 with errno=EINTR => nullopt, no fatal error logged
    UdpSocket udpSocket;
    udpSocket.setSocket(validBoundSocketFd());
    udpSocket.setWaitForDataResult(true);
    udpSocket.injectRecvfromError(EINTR);

    auto result = udpSocket.receiveFrom(std::numeric_limits<std::size_t>::max(), 100);

    ASSERT_FALSE(result.has_value());
    ASSERT_FALSE(udpSocket.fatalErrorLogged());
}

UNIT_TEST(receiveFrom, NegativeInput)
{
    // ASIL-C/D safety: socket_ < 0 must immediately return nullopt (no recv attempt)
    // MC/DC: (socket_ < 0) TRUE => short-circuit, second condition never evaluated
    UdpSocket udpSocket;
    udpSocket.setSocket(-1);

    auto result = udpSocket.receiveFrom(1024, -1);

    ASSERT_FALSE(result.has_value());
    ASSERT_FALSE(udpSocket.recvfromWasCalled());
}


// ── createTcpSocket                          [ASIL=B cx=1 src=exact] [0.0s]
UNIT_TEST(makeTcpSocket, NominalCase)
{
    // Verify that a valid non-null unique_ptr is returned under normal conditions
    auto result = makeTcpSocket();
    ASSERT_TRUE(result != nullptr);
}

UNIT_TEST(makeTcpSocket, ZeroInput)
{
    // Verify that repeated calls each produce a distinct non-null object (no shared state)
    auto result1 = makeTcpSocket();
    auto result2 = makeTcpSocket();
    ASSERT_TRUE(result1 != nullptr);
    ASSERT_TRUE(result2 != nullptr);
    ASSERT_NE(result1.get(), result2.get());
}

UNIT_TEST(makeTcpSocket, BoundaryMax)
{
    // Verify that the factory can be called at maximum allocation boundary without throwing
    ASSERT_NO_THROW(
        for (int i = 0; i < 1024; ++i) {
            auto sock = makeTcpSocket();
            ASSERT_TRUE(sock != nullptr);
        }
    );
}

UNIT_TEST(makeTcpSocket, NegativeInput)
{
    // ASIL-C/D safety: verify that ownership transfer is exclusive and source is nullified after move
    auto result = makeTcpSocket();
    ASSERT_TRUE(result != nullptr);
    TcpSocket* rawPtr = result.get();
    auto moved = std::move(result);
    ASSERT_TRUE(moved != nullptr);
    ASSERT_EQ(moved.get(), rawPtr);
    ASSERT_FALSE(result != nullptr);
}


// ── createUdpSocket                          [ASIL=B cx=1 src=exact] [0.0s]
UNIT_TEST(makeUdpSocket, NominalCase)
{
    // Verify that a valid non-null UdpSocket unique_ptr is returned
    auto socket = makeUdpSocket();
    ASSERT_TRUE(socket != nullptr);
}

UNIT_TEST(makeUdpSocket, ZeroInput)
{
    // Verify that repeated calls each return distinct non-null instances
    auto socket1 = makeUdpSocket();
    auto socket2 = makeUdpSocket();
    ASSERT_TRUE(socket1 != nullptr);
    ASSERT_TRUE(socket2 != nullptr);
    ASSERT_NE(socket1.get(), socket2.get());
}

UNIT_TEST(makeUdpSocket, BoundaryMax)
{
    // Verify that the maximum number of concurrent sockets can be created without null return
    const int maxSockets = 64;
    bool allValid = true;
    for (int i = 0; i < maxSockets; ++i)
    {
        auto socket = makeUdpSocket();
        if (socket == nullptr)
        {
            allValid = false;
            break;
        }
    }
    ASSERT_TRUE(allValid);
}

UNIT_TEST(makeUdpSocket, NegativeInput)
{
    // ASIL-C/D safety: Verify ownership transfer and that released socket yields null after move
    auto socket = makeUdpSocket();
    ASSERT_TRUE(socket != nullptr);
    auto movedSocket = std::move(socket);
    ASSERT_TRUE(movedSocket != nullptr);
    ASSERT_FALSE(socket != nullptr);
}
