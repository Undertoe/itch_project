#pragma once

#include "itch/price.hh"
#include <iostream>
#include <bit>
#include <cstddef>
#include <ostream>
#include <span>
#include <concepts>
#include <cstdint>
#include <cstring>
#include <chrono>
#include <iomanip>
#include <ranges>
#include <iostream>
#include <tuple>
#include <unordered_map>

namespace messages {

struct wire_format{ int offset; int length; };

enum class MessageType : char
{
    StockTradingAction = 'H',
    MarketParticipantPosition = 'L',
    StockDirectory = 'R',
    SystemEvent = 'S',
    MWCBDeclineLevelMessage = 'V',
    RegSHOShortSalePriceTestRestrictedIndicator = 'Y',
    INVALID = '\0',
};

enum class EventCode : char
{
    StartOfDay = 'O',
    StartOfSystemHours = 'S',
    StartOfMarketHours = 'Q',
    EndOfMarketHours = 'M',
    EndOfSystemHours = 'E',
    EndOfMessages = 'C',
    
};

// shortcircuit to let us knowingly short circuit from the check by hand
template<typename T, bool short_circuit = false>
requires std::unsigned_integral<T>
void read_block(T& val, std::span<const std::byte> bytes)
{
    // 
    if constexpr (!short_circuit) 
    {
        if(sizeof(T) > bytes.size())
        {
            return;
        }
    }

    std::memcpy(&val, bytes.data(), sizeof(T));
    if constexpr(std::endian::native == std::endian::little)
    {
        val = std::byteswap(val);
    }
}


inline void track_timestamp(uint16_t & trackingNumber, std::chrono::nanoseconds& tp, std::span<const std::byte> bytes)
{

    uint64_t word{};
    read_block<uint64_t, true>(word, bytes);

    trackingNumber = static_cast<uint16_t>(word >> 48);
    constexpr uint64_t mask_6byte = 0x0000'FFFF'FFFF'FFFFULL;
    tp = std::chrono::nanoseconds(word & mask_6byte);
}

inline auto normalize(std::span<const std::byte> buffer) {
    if constexpr(std::endian::native == std::endian::little)
    {
        return buffer | std::views::reverse | std::ranges::to<std::vector>();
    }
    return buffer | std::ranges::to<std::vector>();
}

namespace SystemMessages {

struct SystemEventMessage
{
    static constexpr MessageType type {MessageType::SystemEvent};
    [[ =wire_format{1, 2} ]] uint16_t stockLocate{0};
    [[ =wire_format{3, 2} ]] uint16_t trackingNumber{};
    [[ =wire_format{5, 6} ]] std::chrono::nanoseconds timeStamp{};
    [[ =wire_format{11, 1} ]] EventCode eventCode{};

    SystemEventMessage() = default;

    bool operator==(const SystemEventMessage& other) const = default;
    
};

}

enum class MarketCategory : char
{
    NasdaqGlobalSelectMarket = 'Q',
    NasdaqGlobalMarket = 'G',
    NasdaqCapitalMarket = 'S',
    NewYorkStockExchange = 'N',
    NYSEAmerican = 'A',
    NYSEArca = 'P',
    BATSZExchange = 'Z',
    InvestorsExchange = 'V',
    Unavailable = ' '
};

enum class FinancialStatusIndicator : char
{
    Deficient = 'D',
    Delinquent = 'E',
    Bankrupt = 'Q',
    Suspended = 'S',
    DeficientAndBankrupt = 'G',
    DeficientAndDelinquent = 'H',
    DelinquentAndBankrupt = 'J',
    DeficientDelinquentAndBankrupt = 'K',
    CreationOrRemdemptionsSuspended = 'C',
    Normal = 'N',
    Unavailable = ' ', 
};

enum class RoundLotsOnly : char
{
    True = 'Y',
    False = 'N'
};

// TODO: hit appendix for this later.
enum class IssueClassification : char
{
    Unavailable = ' ',
};

enum class IssueSubType : uint16_t
{
    Unavailable = ' ',
};

enum class Authenticity : char 
{
    Production = 'P',
    Test = 'T',
};

enum class ShortSaleThreshold : char
{
    Restricted = 'Y',
    NotRestricted = 'N',
    NotAvailable = ' ',
};

enum class IPOFlag : char
{
    True = 'Y', 
    Flase = 'N',
};

enum class LULDReferencePriceTier : char
{
    TierOne = '1',
    TierTwo = '2',
    unavailable = ' ',
};

enum class ETPFlag : char 
{
    True = 'Y',
    False = 'N',
};

enum class ETPInverseIndicator : char
{
    True = 'Y',
    False = 'N',
};

namespace StockMessages {

struct StockDirectory
{
    static constexpr MessageType type = MessageType::StockDirectory;

    [[ =wire_format{1, 2} ]] uint16_t stockLocate{};
    [[ =wire_format{3, 2} ]] uint16_t trackingNumber{};
    [[ =wire_format{5, 6} ]] std::chrono::nanoseconds timeStamp{};
    [[ =wire_format{11, 8} ]] std::array<char, 8> stock{};
    [[ =wire_format{19, 1} ]] MarketCategory marketCategory{};
    [[ =wire_format{20, 1} ]] FinancialStatusIndicator statusIndicator{};
    [[ =wire_format{21, 4} ]] uint32_t roundLotSize{};
    [[ =wire_format{25, 1} ]] RoundLotsOnly roundLotsOnly{};
    [[ =wire_format{26, 1} ]] IssueClassification issueClassification{};
    [[ =wire_format{27, 2} ]] uint16_t issueSubtype{};
    // IssueSubType issueSubtype; // TODO: Need to fix this & make it work with the read bytes above.
    [[ =wire_format{29, 1} ]] Authenticity authenticity{};
    [[ =wire_format{30, 1} ]] ShortSaleThreshold shortSaleThreshold{};
    [[ =wire_format{31, 1} ]] IPOFlag ipoFlag{}; 
    [[ =wire_format{32, 1} ]] LULDReferencePriceTier luldReferencePriceTier{};
    [[ =wire_format{33, 1} ]] ETPFlag etpFlag{};
    [[ =wire_format{34, 4} ]] uint32_t etpLeverageFactor{};
    [[ =wire_format{38, 1} ]] ETPInverseIndicator etpInverseIndicator{};


    StockDirectory() = default;

    bool operator==(const StockDirectory& other) const = default;

};

struct StockTradingAction {
    static constexpr MessageType type {MessageType::StockTradingAction};
    [[ =wire_format{1, 2} ]] uint16_t stockLocate{};
    [[ =wire_format{3, 2} ]] uint16_t trackingNumber{};
    [[ =wire_format{5, 6} ]] std::chrono::nanoseconds timeStamp{};
    [[ =wire_format{11, 8} ]] std::array<char, 8> stock{};
    [[ =wire_format{19, 1} ]] char tradingState{};
    [[ =wire_format{20, 1} ]] char reserved{};
    [[ =wire_format{21, 4} ]] std::array<char, 4> reason{};

    StockTradingAction() = default;
    bool operator==(const StockTradingAction& other) const = default;
};


struct RegSHOShortSalePriceTestRestrictedIndicator {
    static constexpr MessageType type {MessageType::RegSHOShortSalePriceTestRestrictedIndicator};
    [[ =wire_format{1, 2} ]] uint16_t stockLocate{};
    [[ =wire_format{3, 2} ]] uint16_t trackingNumber{};
    [[ =wire_format{5, 6} ]] std::chrono::nanoseconds timeStamp{};
    [[ =wire_format{11, 8} ]] std::array<char, 8> stock{};
    [[ =wire_format{19, 1} ]] char regSHOAction{};

    RegSHOShortSalePriceTestRestrictedIndicator() = default;
    bool operator==(const RegSHOShortSalePriceTestRestrictedIndicator& other) const = default;
};

struct MarketParticipantPosition {
    static constexpr MessageType type {MessageType::MarketParticipantPosition};
    [[ =wire_format{1, 2} ]] uint16_t stockLocate{};
    [[ =wire_format{3, 2} ]] uint16_t trackingNumber{};
    [[ =wire_format{5, 6} ]] std::chrono::nanoseconds timeStamp{};
    [[ =wire_format{11, 4} ]] std::array<char, 4> mpid{};
    [[ =wire_format{15, 8} ]] std::array<char, 8> stock{};
    [[ =wire_format{23, 1} ]] char primaryMarketMaker{};
    [[ =wire_format{24, 1} ]] char marketMakerMode{};
    [[ =wire_format{25, 1} ]] char marketParticipantState{};

    MarketParticipantPosition() = default;
    bool operator==(const MarketParticipantPosition& other) const = default;
};

namespace CircuitBreakerMessages {


struct MWCBDeclineLevelMessage {
    static constexpr MessageType type {MessageType::MWCBDeclineLevelMessage};
    [[ =wire_format{1, 2} ]] uint16_t stockLocate{};
    [[ =wire_format{3, 2} ]] uint16_t trackingNumber{};
    [[ =wire_format{5, 6} ]] std::chrono::nanoseconds timeStamp{};
    [[ =wire_format{11, 8} ]] Price8 mwcbOne{};
    // [[ =wire_format{19, 8} ]] Price8 mwcbTwo{};
    // [[ =wire_format{27, 8} ]] Price8 mwcbThree{};

    MWCBDeclineLevelMessage() = default;
    bool operator==(const MWCBDeclineLevelMessage& other) const = default;
};

}

}






}