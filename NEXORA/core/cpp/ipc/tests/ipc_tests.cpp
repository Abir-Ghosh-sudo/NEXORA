#include "nexora/ipc/ipc.hpp"

#include <cassert>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

using namespace nexora::ipc;

template <typename Function>
bool throwsProtocolError(Function&& function) {
    try { function(); } catch (const ProtocolError&) { return true; }
    return false;
}

template <typename Function>
bool throwsTransportError(Function&& function) {
    try { function(); } catch (const TransportError&) { return true; }
    return false;
}

std::string makeEndpoint() {
#ifdef _WIN32
    const auto pid = static_cast<unsigned long long>(_getpid());
    return "\\\\.\\pipe\\nexora-ipc-test-" + std::to_string(pid) + "-" +
           std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
#else
    return "/tmp/nexora-ipc-test-" +
           std::to_string(static_cast<unsigned long long>(getpid())) + "-" +
           std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".sock";
#endif
}

void testFrameCodec() {
    const Message original{MessageType::Request, 0x0102030405060708ULL, {0x00, 0x7F, 0x80, 0xFF}};
    const auto frame = FrameCodec::encode(original);
    assert(frame.size() == FrameCodec::HeaderSize + original.payload.size());
    assert(frame[0] == 'N' && frame[1] == 'X' && frame[2] == 'I' && frame[3] == 'P');
    assert(frame[4] == 0 && frame[5] == FrameCodec::ProtocolVersion);
    assert(frame[8] == 1 && frame[15] == 8);
    const auto decoded = FrameCodec::decode(frame);
    assert(decoded.type == original.type && decoded.requestId == original.requestId);
    assert(decoded.payload == original.payload);

    const Message empty{MessageType::Event, 0, {}};
    const auto emptyDecoded = FrameCodec::decode(FrameCodec::encode(empty));
    assert(emptyDecoded.type == MessageType::Event && emptyDecoded.payload.empty());

    for (const auto type : {MessageType::Request, MessageType::Response, MessageType::Event, MessageType::Error}) {
        const Message message{type, 42, {1, 2, 3}};
        const auto roundTrip = FrameCodec::decode(FrameCodec::encode(message));
        assert(roundTrip.type == type && roundTrip.requestId == 42 && roundTrip.payload == message.payload);
    }

    assert(throwsProtocolError([] { (void)FrameCodec::decode({}); }));
    auto badMagic = frame;
    badMagic[0] = 0;
    assert(throwsProtocolError([&] { (void)FrameCodec::decode(badMagic); }));
    auto badVersion = frame;
    badVersion[5] = 2;
    assert(throwsProtocolError([&] { (void)FrameCodec::decode(badVersion); }));
    auto badType = frame;
    badType[7] = 99;
    assert(throwsProtocolError([&] { (void)FrameCodec::decode(badType); }));

    auto truncated = frame;
    truncated.pop_back();
    assert(throwsProtocolError([&] { (void)FrameCodec::decode(truncated); }));
    auto trailing = frame;
    trailing.push_back(0);
    assert(throwsProtocolError([&] { (void)FrameCodec::decode(trailing); }));
    assert(throwsProtocolError([&] { (void)FrameCodec::decode(frame, 3); }));

    const Message tooLarge{MessageType::Request, 1, {1, 2, 3, 4}};
    assert(throwsProtocolError([&] { (void)FrameCodec::encode(tooLarge, 3); }));
    const Message invalidType{static_cast<MessageType>(99), 1, {}};
    assert(throwsProtocolError([&] { (void)FrameCodec::encode(invalidType); }));
}

void testLocalTransportRoundTrip() {
    const std::string endpoint = makeEndpoint();
    LocalIpcServer server(endpoint, 4096);
    server.start();
    assert(server.isRunning());

    bool serverReceivedExpected = false;
    std::thread serverThread([&] {
        auto connection = server.accept();
        const Message request = connection.receive();
        serverReceivedExpected =
            request.type == MessageType::Request &&
            request.requestId == 77 &&
            request.payload == std::vector<std::uint8_t>({0x10, 0x20, 0x30, 0xFF});
        connection.send(Message{MessageType::Response, request.requestId, {0xAA, 0xBB}});
    });

    auto client = LocalIpcClient::connect(endpoint, 4096);
    client.send(Message{MessageType::Request, 77, {0x10, 0x20, 0x30, 0xFF}});
    const Message response = client.receive();
    assert(response.type == MessageType::Response);
    assert(response.requestId == 77);
    assert(response.payload == std::vector<std::uint8_t>({0xAA, 0xBB}));

    serverThread.join();
    assert(serverReceivedExpected);
    client.close();
    assert(!client.isOpen());
    server.close();
    assert(!server.isRunning());
}

void testTransportPayloadLimitAndState() {
    const std::string endpoint = makeEndpoint();
    LocalIpcServer server(endpoint, 2);
    server.start();

    std::thread serverThread([&] {
        auto connection = server.accept();
        const Message message = connection.receive();
        assert(message.payload.size() == 2);
    });

    auto client = LocalIpcClient::connect(endpoint, 2);
    const Message tooLarge{MessageType::Event, 1, {1, 2, 3}};
    assert(throwsProtocolError([&] { client.send(tooLarge); }));
    client.send(Message{MessageType::Event, 2, {1, 2}});
    serverThread.join();
    client.close();
    server.close();

    LocalIpcConnection closed;
    assert(!closed.isOpen());
    assert(throwsTransportError([&] { (void)closed.receive(); }));
    assert(throwsTransportError([&] { closed.send(Message{MessageType::Event, 3, {}}); }));
}

void testServerRejectsExistingEndpoint() {
#ifndef _WIN32
    const std::string endpoint = makeEndpoint();
    LocalIpcServer first(endpoint);
    first.start();
    LocalIpcServer second(endpoint);
    assert(throwsTransportError([&] { second.start(); }));
    first.close();
#endif
}

int main() {
    std::cerr << "[RUN] IPC frame codec\n";
    testFrameCodec();
    std::cerr << "[RUN] IPC local transport round trip\n";
    testLocalTransportRoundTrip();
    std::cerr << "[RUN] IPC payload limit and connection state\n";
    testTransportPayloadLimitAndState();
    std::cerr << "[RUN] IPC existing endpoint protection\n";
    testServerRejectsExistingEndpoint();
    std::cout << "[PASS] NEXORA IPC codec and local transport tests completed.\n";
    return 0;
}
