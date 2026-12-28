#pragma once


#include "itch/messages.hh"
#include <stdint.h>

#include <concepts>

namespace messages
{

template<std::unsigned_integral InternalT>
class Price {
private:
    InternalT _internal{};

public:
    Price() = default;
    Price(InternalT t) : _internal(t) {}


    InternalT val() { return _internal; }

};


using Price4 = Price<uint32_t>;
using Price8 = Price<uint64_t>;

}