#include "nexora/ipc/ipc.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <vector>
using namespace nexora::ipc;
template <typename Function>
bool throwsProtocolError(Function&& function) {
    try { function(); } catch (const ProtocolError&) { return true; }
    return false;
}
int main() {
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
    const auto emptyFrame = FrameCodec::encode(empty);
    const auto emptyDecoded = FrameCodec::decode(emptyFrame);
    assert(emptyDecoded.type == MessageType::Event && emptyDecoded.payload.empty());

    for (const auto type : {MessageType::Request, MessageType::Response, MessageType::Event, MessageType::Error}) {
        Message message{type, 42, {1, 2, 3}};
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

    Message tooLarge{MessageType::Request, 1, {1, 2, 3, 4}};
    assert(throwsProtocolError([&] { (void)FrameCodec::encode(tooLarge, 3); }));
    Message invalidType{static_cast<MessageType>(99), 1, {}};
    assert(throwsProtocolError([&] { (void)FrameCodec::encode(invalidType); }));

    std::cout << "[PASS] IPC frame codec tests completed successfully.\n";
    return 0;
}
