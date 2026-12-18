#pragma once

// Shared singles-card coordinates at 480 x 240. The game anchors the
// left and right names at 216 and 264, with up to 150 units per name.
namespace plates {
struct VsStyle {
    unsigned color;
    int emblem;
    int band;
};
inline constexpr VsStyle vsStyles[] = {
    {0xfa8338,0,2}, // Nitro
    {0xd6b145,1,0}, // Souled Out
    {0xdf582d,0,-1}, // SuperBrawl
    {0x45ac96,0,-1}, // Bash at the Beach
    {0xad4245,0,-1}, // Havoc
    {0x7789c2,1,-1}, // Starrcade
};
}
