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
    uint16_t count{0};
    MessageType type{MessageType::INVALID};
    std::span<const std::byte> messageBytes{};
    std::span<const std::byte> remainingBuffer{};
};

ReadReturn sub_span_read(std::span<const std::byte> data)
{
    uint16_t messageCount{};
    read_block<uint16_t, true>(messageCount, data);
    MessageType type = static_cast<MessageType>(data[2]);
    if(!MessageLengths.contains(type))
    {
        return {};
    }
    if(static_cast<size_t>(messageCount == MessageLengths[type]))
    {
        return {messageCount, type, data.subspan(2, messageCount), data.subspan(2 + messageCount)};
    }
    return {};
}

}