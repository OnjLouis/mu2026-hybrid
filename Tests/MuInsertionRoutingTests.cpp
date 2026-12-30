#include "../Source/MuInsertionRouting.h"

#include <array>
#include <cassert>
#include <cstdint>

int main()
{
    hybrid::MuInsertionRouting insertions;
    constexpr std::array<std::uint8_t, 10> distortion {
        0xf0, 0x43, 0x10, 0x4c, 0x03, 0x01, 0x00, 0x49, 0x00, 0xf7,
    };
    constexpr std::array<std::uint8_t, 9> assignedPart {
        0xf0, 0x43, 0x10, 0x4c, 0x03, 0x01, 0x0c, 0x00, 0xf7,
    };
    insertions.observe(distortion);
    insertions.observe(assignedPart);
    assert(insertions.targetFor(0) == 2);
    assert(insertions.targetForSoleRoute(1) == 2);
    assert(!insertions.targetForSoleRoute(3));
    assert(!insertions.targetForSoleRoute(2));
    assert(!insertions.targetFor(1));
    for (std::uint8_t block = 2; block <= 3; ++block) {
        auto nextType = distortion;
        auto nextPart = assignedPart;
        nextType[5] = block;
        nextPart[5] = block;
        nextPart[7] = block;
        insertions.observe(nextType);
        insertions.observe(nextPart);
        assert(insertions.targetFor(block) == block + 1);
        assert(insertions.targetForSoleRoute(1u << block) == block + 1);
    }
    constexpr std::array<std::uint8_t, 10> bypass {
        0xf0, 0x43, 0x10, 0x4c, 0x03, 0x01, 0x00, 0x00, 0x00, 0xf7,
    };
    insertions.observe(bypass);
    assert(!insertions.targetFor(0));
    assert(!insertions.targetForSoleRoute(1));
    assert(insertions.targetFor(2) == 3);
    insertions.reset();
    assert(!insertions.targetFor(2));
    return 0;
}
