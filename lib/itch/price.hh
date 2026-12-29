#pragma once


#include <stdint.h>

#include <format>

#include <type_traits>
#include <concepts>

namespace messages
{

template<std::unsigned_integral InternalT>
class Price {
private:
    InternalT _internal{};

public:
    Price() {static_assert(std::is_same_v<InternalT, uint32_t> || std::is_same_v<InternalT, uint64_t>, "Only 32 or 64 bit integrals are allowed"); };
    Price(InternalT t) : _internal(t) {}


    InternalT val() const { return _internal; }

    double floatval() const {
        if constexpr(std::is_same_v<InternalT, uint32_t>)
        {
            return static_cast<double>(_internal) / 10'000;
        }
        else if constexpr(std::is_same_v<InternalT, uint64_t>)
        {
            return static_cast<double>(_internal) / 100'000'000;
        }
        else
        {
            static_assert(false, "Invalid type found");
        }
    }


    bool operator==(const Price& other) const = default;

};

using Price4 = Price<uint32_t>;
using Price8 = Price<uint64_t>;



}

template<>
struct std::formatter<messages::Price4> {
    constexpr auto parse(auto& ctx) { return ctx.begin(); }

    auto format(const ::messages::Price4& t, auto& ctx) const {
        return std::format_to(ctx.out(), "{:.4f}", t.floatval());
    }
};


template<>
struct std::formatter<messages::Price8> {
    constexpr auto parse(auto& ctx) { return ctx.begin(); }

    auto format(const ::messages::Price8& t, auto& ctx) const {
        return std::format_to(ctx.out(), "{:.8f}", t.floatval());
    }
};