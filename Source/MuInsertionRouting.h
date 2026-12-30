#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace hybrid {

// PSR-2100 Rotary SP5 (66/18) is outside the MU Celeste table. The MU
// rotary speaker uses the same first parameter for modulation speed.
inline std::optional<std::array<std::uint8_t, 10>> muRotaryForPsr(
    std::span<const std::uint8_t> sysex) noexcept
{
    constexpr std::uint8_t psrRotaryGroup = 0x42, psrRotarySp5 = 0x12;
    constexpr std::uint8_t muRotaryGroup = 0x45;
    if (sysex.size() != 10 || sysex.front() != 0xf0 || sysex.back() != 0xf7
        || sysex[1] != 0x43 || (sysex[2] & 0xf0) != 0x10 || sysex[3] != 0x4c
        || sysex[4] != 3 || sysex[5] > 3 || sysex[6] != 0
        || sysex[7] != psrRotaryGroup || sysex[8] != psrRotarySp5)
        return std::nullopt;
    return std::array<std::uint8_t, 10> {
        0xf0, 0x43, sysex[2], 0x4c, 3, sysex[5], 0, muRotaryGroup, 0, 0xf7
    };
}

class MuInsertionRouting {
public:
    void reset() noexcept
    {
        assignments = {};
    }

    void observe(std::span<const std::uint8_t> sysex) noexcept
    {
        if ((sysex.size() != 9 && sysex.size() != 10)
            || sysex.front() != 0xf0 || sysex.back() != 0xf7
            || sysex[1] != 0x43 || (sysex[2] & 0xf0) != 0x10
            || sysex[3] != 0x4c || sysex[4] != 0x03
            || sysex[5] < 0x01 || sysex[5] > 0x03)
            return;

        auto& assignment = assignments[sysex[5] - 1];
        if (sysex[6] == 0x00 && sysex.size() == 10)
            assignment.typeEnabled = sysex[7] != 0 || sysex[8] != 0;
        else if (sysex[6] == 0x0c && sysex.size() == 9)
            assignment.part = sysex[7] < 16
                ? std::optional<std::uint8_t>(sysex[7])
                : std::nullopt;
    }

    [[nodiscard]] std::optional<std::uint8_t> targetFor(
        std::uint8_t channel) const noexcept
    {
        for (std::size_t index = 0; index < assignments.size(); ++index)
            if (assignments[index].typeEnabled
                && assignments[index].part == channel)
                return static_cast<std::uint8_t>(index + 2);
        return std::nullopt;
    }

    [[nodiscard]] std::optional<std::uint8_t> targetForSoleRoute(
        std::uint32_t routeMask) const noexcept
    {
        for (std::size_t index = 0; index < assignments.size(); ++index)
            if (assignments[index].typeEnabled && assignments[index].part
                && routeMask == (std::uint32_t {1}
                    << *assignments[index].part))
                return static_cast<std::uint8_t>(index + 2);
        return std::nullopt;
    }

private:
    struct Assignment {
        bool typeEnabled {};
        std::optional<std::uint8_t> part;
    };
    std::array<Assignment, 3> assignments {};
};

} // namespace hybrid
