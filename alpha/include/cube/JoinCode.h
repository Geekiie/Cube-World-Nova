#pragma once
// A join code is a host's IPv4 address written as eight letters and digits in two groups, e.g.
// "K7QM-2XWD": forty bits, the address and a CRC-8 that turns a mistyped code into "not a code"
// instead of a stranger's address. A host whose router gave it another outside port than Nova's
// own gets the long form, twelve characters in three groups, which carries the port as well.
// The alphabet has no I, O, 0 or 1, so a code read aloud or retyped has no look-alikes.
#include <cstdint>
#include <string>

namespace cube::join_code {
inline constexpr char Alphabet[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
enum { Short = 8, Long = 12, Version = 1, UsualPort = 12345 }; // UsualPort: Server.h's ServerPort

inline unsigned crc8(std::uint64_t value, int bytes)
{
    unsigned crc = 0x5a;
    for (int i = bytes - 1; i >= 0; --i) {
        crc ^= unsigned(value >> (8 * i)) & 255u;
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc & 0x80u) ? ((crc << 1) ^ 0x07u) & 255u : (crc << 1) & 255u;
    }
    return crc;
}
inline std::string letters(std::uint64_t bits, int count)
{
    std::string code;
    for (int i = count - 1; i >= 0; --i) {
        code += Alphabet[(bits >> (5 * i)) & 31u];
        if (i && i % 4 == 0)
            code += '-';
    }
    return code;
}

// address in host byte order (a.b.c.d is a<<24 | b<<16 | c<<8 | d).
inline std::string make(std::uint32_t address, std::uint16_t port)
{
    if (port == UsualPort)
        return letters((std::uint64_t(address) << 8) | crc8(address, 4), Short);
    const std::uint64_t body = (std::uint64_t(Version) << 48) | (std::uint64_t(address) << 16) | port;
    return letters((body << 8) | crc8(body, 7), Long);
}

// Accepts any letter case, and spaces or dashes anywhere. False for anything that is not a code.
inline bool read(const std::string &text, std::uint32_t &address, std::uint16_t &port, std::string *tidy = nullptr)
{
    std::uint64_t bits = 0;
    int count = 0;
    for (char raw : text) {
        if (raw == '-' || raw == ' ' || raw == '\t' || raw == '\r' || raw == '\n')
            continue;
        const char ch = raw >= 'a' && raw <= 'z' ? char(raw - 'a' + 'A') : raw;
        int value = -1;
        for (int i = 0; i < 32; ++i)
            if (Alphabet[i] == ch)
                value = i;
        if (value < 0 || ++count > Long)
            return false;
        bits = (bits << 5) | unsigned(value);
    }
    const std::uint64_t body = bits >> 8;
    if (count == Short) {
        if (crc8(body, 4) != (bits & 255u))
            return false;
        address = std::uint32_t(body);
        port = UsualPort;
    } else if (count == Long) {
        if ((body >> 48) != Version || crc8(body, 7) != (bits & 255u))
            return false;
        address = std::uint32_t(body >> 16);
        port = std::uint16_t(body);
    } else {
        return false;
    }
    if (!address || !port)
        return false;
    if (tidy)
        *tidy = make(address, port);
    return true;
}
}
