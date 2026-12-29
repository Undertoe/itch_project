#include "itch/reflection.hh"
#include <bit>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <ranges>
#include <algorithm>
#include <print>
#include <format>
#include <itch/messages.hh>
#include <itch/itch_messages.hh>

#include <catch2/catch_test_macros.hpp>
#include <iterator>
#include <span>

#include <iomanip>
#include <iostream>

// auto normalize(std::span<const std::byte> buffer) {
//     if constexpr(std::endian::native == std::endian::little)
//     {
//         return buffer | std::views::reverse | std::ranges::to<std::vector>();
//     }
//     return buffer | std::ranges::to<std::vector>();
// }


TEST_CASE("reflection", "static_asserts")
{
    static_assert(message_length<messages::SystemMessages::SystemEventMessage>() == 12 );
    static_assert(message_length<messages::StockMessages::StockDirectory>() == 38+1 );
    
}


TEST_CASE("Message test", "Verifying message type")
{
    char c = 'S';
    messages::MessageType type = static_cast<messages::MessageType>(c);
    REQUIRE(type == messages::MessageType::SystemEvent);

    c = 'T';
    type = static_cast<messages::MessageType>(c);
    REQUIRE(type != messages::MessageType::SystemEvent);
    // REQUIRE(type == MessageType::INVALID);
    
    c = 'U';
    type = static_cast<messages::MessageType>(c);
    REQUIRE(type != messages::MessageType::SystemEvent);
    // REQUIRE(type == MessageType::INVALID); fails
    
    c = 'R';
    type = static_cast<messages::MessageType>(c);
    REQUIRE(type != messages::MessageType::SystemEvent);
    // REQUIRE(type == MessageType::INVALID); fails
}


TEST_CASE("READ_BLOCK", "Validate")
{
    uint16_t V16{16};
    uint32_t V32{0xA0B0C0D0};
    uint64_t V64{0x0102030405060708};

    uint16_t check16;
    uint16_t tmp16 = V16;
    
    if constexpr (std::endian::native == std::endian::little)
    {
        // set to big endian
        tmp16 = std::byteswap(tmp16);
    }    
    auto bytes = std::as_bytes(std::span(&tmp16, 1));
    messages::read_block<uint16_t, true>(check16, bytes);
    REQUIRE(check16 == V16);

    uint32_t check32;
    uint32_t tmp32 = V32;
    if constexpr (std::endian::native == std::endian::little)
    {
        // set to big endian
        tmp32 = std::byteswap(tmp32);
    }    
    bytes = std::as_bytes(std::span(&tmp32, 1));
    messages::read_block<uint32_t, true>(check32, bytes);
    REQUIRE(check32 == V32);

    uint64_t check64;
    uint64_t tmp64 = V64;
    if constexpr (std::endian::native == std::endian::little)
    {
        // set to big endian
        tmp64 = std::byteswap(tmp64);
    }    
    bytes = std::as_bytes(std::span(&tmp64, 1));
    messages::read_block<uint64_t, true>(check64, bytes);
    REQUIRE(check64 == V64);
}


TEST_CASE("SystemEventMessages", "Parse")
{
    using namespace messages;
    SystemMessages::SystemEventMessage msg;
    msg.trackingNumber = 0x1234;
    msg.timeStamp = std::chrono::nanoseconds{10000};
    msg.eventCode = EventCode::EndOfMarketHours;

    // going to build the type bit by bit
    std::vector<std::byte> bytes;
    auto bytesTmp = std::as_bytes(std::span(&msg.type, 1));
    bytes.append_range(bytesTmp);

    bytesTmp = std::as_bytes(std::span(&msg.stockLocate, 1));
    auto vec = messages::normalize(bytesTmp);
    bytes.append_range(vec);

    bytesTmp = std::as_bytes(std::span(&msg.trackingNumber, 1));
    vec = messages::normalize(bytesTmp);
    bytes.append_range(vec);

    auto val = msg.timeStamp.count();
    bytesTmp = std::as_bytes(std::span(&val, 1));
    vec = messages::normalize(bytesTmp);
    // drop front 2 bytes since these aren't actually part of the time.
    vec.erase(vec.begin(), vec.begin() + 2);
    bytes.append_range(vec);

    bytesTmp = std::as_bytes(std::span(&msg.eventCode, 1));
    bytes.append_range(bytesTmp);

    // should now have our bytes, we will construct a new system event message & compare

    SystemMessages::SystemEventMessage msg2 = decode<SystemMessages::SystemEventMessage>(bytes);

    REQUIRE(msg2 == msg);
}

TEST_CASE("StockMessages::StockDirectory", "Parse")
{
    messages::StockMessages::StockDirectory msg;
    msg.stockLocate = 1234;
    msg.trackingNumber = 4321;
    msg.timeStamp = std::chrono::nanoseconds{100000};
    msg.stock = {'I', 'B', 'M'};
    msg.marketCategory = messages::MarketCategory::NasdaqCapitalMarket;
    msg.statusIndicator = messages::FinancialStatusIndicator::Normal;
    msg.roundLotSize = 10000;
    msg.roundLotsOnly = messages::RoundLotsOnly::True;
    msg.issueClassification = messages::IssueClassification::Unavailable;
    msg.issueSubtype = 10;
    msg.authenticity = messages::Authenticity::Test;
    msg.shortSaleThreshold = messages::ShortSaleThreshold::NotRestricted;
    msg.ipoFlag = messages::IPOFlag::Flase;
    msg.luldReferencePriceTier = messages::LULDReferencePriceTier::TierOne;
    msg.etpFlag = messages::ETPFlag::False;
    msg.etpLeverageFactor = 1;
    msg.etpInverseIndicator = messages::ETPInverseIndicator::False;

    auto bytes = encode(msg);


    messages::StockMessages::StockDirectory newMessage = decode<messages::StockMessages::StockDirectory>(bytes);

    std::println("{}", newMessage);
    
    REQUIRE(msg == newMessage);
}


TEST_CASE("StockMessages::StockTradingAction", "Parse")
{
    using namespace messages;
    StockMessages::StockTradingAction msg;
    static_assert(message_length<StockMessages::StockTradingAction>() == 21+4 );
    msg.stockLocate = 1234;
    msg.trackingNumber = 4321;
    msg.timeStamp = std::chrono::nanoseconds{100000};
    msg.stock = {'I', 'B', 'M'};
    msg.tradingState = 'T';
    msg.reason = {'6', '7'};

    auto bytes = encode(msg);
    StockMessages::StockTradingAction builtAction = decode<StockMessages::StockTradingAction>(bytes);

    REQUIRE(msg == builtAction);
}


TEST_CASE("StockMessages::RegSHOShortSalePriceTestRestrictedIndicator", "Parse")
{
    using namespace messages;
    StockMessages::RegSHOShortSalePriceTestRestrictedIndicator msg;
    static_assert(message_length<StockMessages::RegSHOShortSalePriceTestRestrictedIndicator>() == 19+1 );
    msg.stockLocate = 1234;
    msg.trackingNumber = 4321;
    msg.timeStamp = std::chrono::nanoseconds{100000};
    msg.stock = {'I', 'B', 'M'};
    msg.regSHOAction = '1';

    auto bytes = encode(msg);
    auto builtIndicator = decode<StockMessages::RegSHOShortSalePriceTestRestrictedIndicator>(bytes);

    REQUIRE(msg == builtIndicator);
}

TEST_CASE("StockMessages::MarketParticipantPosition", "Parse")
{
    using namespace messages;
    StockMessages::MarketParticipantPosition msg;
    static_assert(message_length<StockMessages::MarketParticipantPosition>() == 25+1 );
    msg.stockLocate = 1234;
    msg.trackingNumber = 4321;
    msg.timeStamp = std::chrono::nanoseconds{100000};
    msg.mpid = {'G', 'S', 'C', 'O'};
    msg.stock = {'I', 'B', 'M'};
    msg.primaryMarketMaker = 'Y';
    msg.marketMakerMode = 'N';
    msg.marketParticipantState = 'A';

    auto bytes = encode(msg);
    auto builtPosition = decode<StockMessages::MarketParticipantPosition>(bytes);

    REQUIRE(msg == builtPosition);
}

TEST_CASE("CircuitBreakerMessages::MWCBDeclineLevelMessage", "Parse")
{
    using namespace messages;
    using MWCB = StockMessages::CircuitBreakerMessages::MWCBDeclineLevelMessage;
    MWCB msg;
    msg.stockLocate = 1234;
    msg.trackingNumber = 4321;
    msg.timeStamp = std::chrono::nanoseconds{100000};
    msg.mwcbOne = Price8{512'345'678'901};
    msg.mwcbTwo = Price8{478'120'933'457};
    msg.mwcbThree = Price8{409'876'543'210};

    auto bytes = encode(msg);
    auto builtLevels = decode<MWCB>(bytes);

    REQUIRE(msg == builtLevels);
}
