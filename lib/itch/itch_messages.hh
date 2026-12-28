#pragma once

#include "messages.hh"
#include "reflection.hh"


namespace messages {

std::unordered_map<MessageType, size_t> MessageLengths
{
    // {MessageType::SystemEvent, message_length<SystemMessages::SystemEventMessage>()},
    // {MessageType::StockDirectory, message_length<StockMessages::StockDirectory>()},
    // {MessageType::StockTradingAction, message_length<StockMessages::StockTradingAction>()},
};

struct ReadReturn
{
    uint16_t length{0};
    MessageType type{MessageType::INVALID};
    std::span<const std::byte> messageBytes{};
    std::span<const std::byte> remainingBuffer{};
};

ReadReturn sub_span_read(std::span<const std::byte> data)
{
    uint16_t messageLength{};
    read_block<uint16_t, true>(messageLength, data);
    MessageType type = static_cast<MessageType>(data[2]);
    if(!MessageLengths.contains(type))
    {
        return {};
    }
    if(static_cast<size_t>(messageLength == MessageLengths[type]))
    {
        return {messageLength, type, data.subspan(2, messageLength), data.subspan(2 + messageLength)};
    }
    return {};
}
// [<messagelength>, <message type>, <... rest of message>, <messageLength> ...]
}