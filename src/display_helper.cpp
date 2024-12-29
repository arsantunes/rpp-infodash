/* Display helper for rpp-homedash-eink.
 *
 * Current work:
 * Copyright (C) 2024-2025 Arthur Antunes
 *
 * Based on original work:
 * Copyright (C) 2022-2024  Luke Marzen
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "display_helper.h"

// CustomGFX class implementation hidden from the user
class CustomGFX : public Adafruit_GFX
{
public:
    CustomGFX(uint16_t w, uint16_t h) : Adafruit_GFX(w, h) {}

    void drawPixel(int16_t x, int16_t y, uint16_t color) override
    {
        if (x >= 0 && x < width() && y >= 0 && y < height())
        {
            myScreen.point(x, y, color); // Use your screen's method to draw a pixel
        }
    }
};

CustomGFX gfx(SCREEN_WIDTH, SCREEN_HEIGTH);
Adafruit_GFX &getDisplay()
{
    return gfx;
}

void initDisplay()
{
    myScreen.begin();
    myScreen.clear();
    myScreen.setOrientation(7);
}

void drawInvertedBitmap(uint16_t x, uint16_t y, const unsigned char *bitmap, uint16_t width, uint16_t height, uint16_t color)
{
    uint16_t byteWidth = (width + 7) / 8; // Calculate the byte width of the bitmap (rounded up)

    for (uint16_t row = 0; row < height; row++)
    {
        for (uint16_t col = 0; col < width; col++)
        {
            // Check if the bit corresponding to (row, col) is set
            if (!(bitmap[row * byteWidth + col / 8] & (128 >> (col % 8))))
            {
                myScreen.point(x + col, y + row, color); // Draw the pixel
            }
        }
    }
}

void setFont(const GFXfont *f, uint8_t s)
{
    gfx.setTextSize(s);
    gfx.setFont(f);
}

void drawText(uint16_t x, uint16_t y, const String &text, uint16_t color)
{
    gfx.setTextColor(color);
    gfx.setCursor(x, y);
    gfx.print(text);
}

void drawLine(uint16_t x0, uint16_t y0, uint16_t dx, uint16_t dy, uint16_t colour)
{
    myScreen.dLine(x0, y0, dx, dy, colour);
}
