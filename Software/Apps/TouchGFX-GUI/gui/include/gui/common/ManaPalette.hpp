#ifndef MANA_PALETTE_HPP
#define MANA_PALETTE_HPP

#include <touchgfx/Color.hpp>
#include <images/BitmapDatabase.hpp>

#include "Game.hpp"

namespace ManaLife {

/**
 * @brief How a colour looks on screen. Must match MANA in Tools/make_art.py,
 *        which draws the pips.
 *
 * Every value is in the panel's palette (each channel 0x00, 0x55, 0xAA or
 * 0xFF), so what the simulator shows is what the watch shows.
 */
struct ManaLook {
    const char        *name;
    uint16_t           pip;     ///< Bitmap of the pip
    uint16_t           pipLarge;///< Bitmap of the colour picker's pip
    touchgfx::colortype bg;     ///< The player's half of the screen
    touchgfx::colortype life;   ///< The total, and the newest log line
    touchgfx::colortype accent; ///< The change being keyed in (the pip's colour)
    touchgfx::colortype dim;    ///< Older log lines
};

inline const ManaLook &look(uint8_t mana)
{
    using touchgfx::Color;
    static const ManaLook looks[MANA_COUNT] = {
        { "White", BITMAP_PIP_WHITE_40X40_ID, BITMAP_PIPLARGE_WHITE_80X80_ID, Color::getColorFromRGB(0x55, 0x55, 0x55),
          Color::getColorFromRGB(0xFF, 0xFF, 0xAA), Color::getColorFromRGB(0xFF, 0xFF, 0xAA),
          Color::getColorFromRGB(0xAA, 0xAA, 0x55) },
        { "Blue", BITMAP_PIP_BLUE_40X40_ID, BITMAP_PIPLARGE_BLUE_80X80_ID, Color::getColorFromRGB(0x00, 0x00, 0x55),
          Color::getColorFromRGB(0xAA, 0xFF, 0xFF), Color::getColorFromRGB(0x55, 0xAA, 0xFF),
          Color::getColorFromRGB(0x55, 0x55, 0xAA) },
        { "Black", BITMAP_PIP_BLACK_40X40_ID, BITMAP_PIPLARGE_BLACK_80X80_ID, Color::getColorFromRGB(0x00, 0x00, 0x00),
          Color::getColorFromRGB(0xFF, 0xAA, 0xFF), Color::getColorFromRGB(0xAA, 0xAA, 0xAA),
          Color::getColorFromRGB(0x55, 0x55, 0x55) },
        { "Red", BITMAP_PIP_RED_40X40_ID, BITMAP_PIPLARGE_RED_80X80_ID, Color::getColorFromRGB(0x55, 0x00, 0x00),
          Color::getColorFromRGB(0xFF, 0xAA, 0x55), Color::getColorFromRGB(0xFF, 0x55, 0x00),
          Color::getColorFromRGB(0xAA, 0x55, 0x55) },
        { "Green", BITMAP_PIP_GREEN_40X40_ID, BITMAP_PIPLARGE_GREEN_80X80_ID, Color::getColorFromRGB(0x00, 0x55, 0x00),
          Color::getColorFromRGB(0xAA, 0xFF, 0x55), Color::getColorFromRGB(0x00, 0xAA, 0x55),
          Color::getColorFromRGB(0x55, 0xAA, 0x55) },
    };
    return looks[mana < MANA_COUNT ? mana : 0];
}

} // namespace ManaLife

#endif // MANA_PALETTE_HPP
