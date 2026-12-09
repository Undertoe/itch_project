#pragma once
#include <format>
#include <meta>
#include <concepts>
#include <type_traits>
#include <utility>
#include "messages.hh"


consteval bool nested_in(std::meta::info r, std::meta::info nest)
{
    while(r != ^^::) 
    {
        r = std::meta::parent_of(r);
        if(r == nest)
        {
            return true;
        }
    }
    return false;
}


template<typename T>
concept ItchMessage = std::is_class_v<T> && nested_in(^^T, ^^messages);


struct itch_msg_formatter 
{
    constexpr auto parse(auto& ctx) { return ctx.begin(); }

    template<typename T>
    auto format(T const& t, auto& ctx) const 
    {
        using namespace std::meta;
        auto out = std::format_to(ctx.out(), "{}{{", has_identifier(^^T) ?  identifier_of(^^T) : "unknown-type");

        auto delim = [first=true, &out]() mutable {
            if (!first) 
            {
                *out++ = ',';
                *out++ = ' ';
            }
            first = false;
        };

        constexpr auto ctxT = std::meta::access_context::unchecked();

        template for (constexpr auto member : std::define_static_array(nonstatic_data_members_of(^^T, ctxT)))
        {
            delim();
            using M = [: type_of(member) :];
            std::string_view label = has_identifier(member) ? identifier_of(member) : "unknown_type";

            if constexpr (std::is_enum_v<M>)
            {
                out = std::format_to(out, ".{}={}", label, std::to_underlying(t.[:member:]));
            }
            else {
                out = std::format_to(out, ".{}={}", label, t.[:member:]);
            }
            
        }
        *out++ = '}';
        return out;
    }
};


// struct itch_enum_formatter
// {
//     constexpr auto parse(auto& ctx) { return ctx.begin(); }

//     template<typename T>
//     auto format(T const& t, auto& ctx) const 
//     {
//         using namespace std::meta;
//         auto out = std::format_to(ctx.out(), "{}{{", has_identifier(^^T) ?  identifier_of(^^T) : "unknown-type");


//     }
// };



template <ItchMessage T>
struct std::formatter<T> : itch_msg_formatter {};
