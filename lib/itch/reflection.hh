#pragma once
#include <bit>
#include <chrono>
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
concept ItchMessage = std::is_class_v<T> 
                   && nested_in(^^T, ^^messages)
                   && requires {typename std::integral_constant<messages::MessageType, T::type>; };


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


template <ItchMessage T>
struct std::formatter<T> : itch_msg_formatter {};


template<typename Annotation>
consteval std::optional<Annotation> try_annotation(std::meta::info member)
{
    using namespace std::meta;
    auto wf = annotations_of_with_type(member, ^^Annotation);
    if (wf.empty()) return std::nullopt;
    return extract<Annotation>(wf[0]);
}


template<ItchMessage T>
consteval size_t message_length()
{
    size_t retval{1}; // start with the message header
    using namespace std::meta;
    constexpr auto ctxT = std::meta::access_context::unchecked();
    template for (constexpr auto member : std::define_static_array(nonstatic_data_members_of(^^T, ctxT)))
    {
        constexpr auto wf = try_annotation<messages::wire_format>(member);
        if constexpr (wf)
        {
            constexpr auto [offset, length] = *wf;
            retval += length;
        }
    }
    return retval;
}


template<std::integral T>
void write_to_buff(std::span<std::byte> buffer, std::size_t offset, std::size_t length, T val)
{
    if constexpr (std::endian::native == std::endian::little) 
    {
        val = std::byteswap(val);
    }
    std::memcpy(buffer.data() + offset, reinterpret_cast<const std::byte*>(&val) + (sizeof(T) - length), length);
}


template<ItchMessage T>
std::array<std::byte, message_length<T>()> encode(const T& msg)
{
    std::array<std::byte, message_length<T>()> retval;

    retval[0] = static_cast<std::byte>(T::type);

    using namespace std::meta;
    constexpr auto ctxT = std::meta::access_context::unchecked();
    template for (constexpr auto member : std::define_static_array(nonstatic_data_members_of(^^T, ctxT)))
    {
        using M = [: type_of(member) :];

        constexpr auto wf = try_annotation<messages::wire_format>(member);
        if constexpr(wf)
        {
            constexpr auto [offset, length] = *wf;

            // handle time type which is annoying
            if constexpr( std::same_as<M, std::chrono::nanoseconds> )
            {
                auto time = msg.[:member:].count();
                write_to_buff(retval, offset, length, time);
            }
            // handle our single byte enums, this is easy as its just a strait copy
            else if constexpr (length == 1) 
            {
                retval[offset] = static_cast<std::byte> (msg.[:member:]);
            }
            // handle our array<char, N> specially with a simple memcpy
            else if constexpr ( std::same_as<M, std::array<char, length>> ) 
            {
                std::memcpy(retval.data() + offset, msg.[:member:].data(), length);
            }
            else if constexpr( std::same_as<M, messages::Price4> )
            {
                write_to_buff(retval, offset, length, msg.[:member:].val());
            }
            else if constexpr( std::same_as<M, messages::Price8> )
            {
                write_to_buff(retval, offset, length, msg.[:member:].val());
            }
            // similar as time but just generic
            else 
            {
                write_to_buff(retval, offset, length, msg.[:member:]);
            }
        }
    }
    return retval;
}


template<ItchMessage T>
// T decode(std::span<const std::byte, message_length<T>()> bytes)
T decode(std::span<const std::byte> bytes)
{
    T data;
    using namespace std::meta;
    constexpr auto ctxT = std::meta::access_context::unchecked();
    template for (constexpr auto member : std::define_static_array(nonstatic_data_members_of(^^T, ctxT)))
    {
        using M = [: type_of(member) :];
        constexpr auto wf = try_annotation<messages::wire_format>(member);
        if constexpr(wf)
        {
            constexpr auto [offset, length] = *wf;

            // timestamps we do something different with it
            if constexpr( std::same_as<M, std::chrono::nanoseconds> )
            {
                uint64_t word{};
                for(auto byte : bytes.subspan(offset, length))
                {
                    word = (word << 8) | std::to_integer<uint64_t>(byte);
                }

                constexpr uint64_t mask_6byte = 0x0000'FFFF'FFFF'FFFFULL;
                data.[:member:] = std::chrono::nanoseconds(word & mask_6byte);
            }
            else if constexpr (length == 1) 
            {
                data.[:member:] = static_cast<M>(bytes[offset]);
            }
            else if constexpr( std::same_as<M, std::array<char, length>> )
            {
                std::memcpy(data.[:member:].data(), bytes.data() + offset, length);
            }
            else if constexpr( std::same_as<M, messages::Price4> )
            {
                uint32_t v{};
                messages::read_block<uint32_t, true>(v, bytes.subspan(offset, length));
                data.[:member:] = messages::Price4{v};
            }
            else if constexpr( std::same_as<M, messages::Price8> )
            {
                uint64_t v{};
                messages::read_block<uint64_t, true>(v, bytes.subspan(offset, length));
                data.[:member:] = messages::Price8{v};
            }
            else
            {
                messages::read_block<M, true>(data.[:member:], bytes.subspan(offset, length));
            }
            
        }
    }
    return data;
}


