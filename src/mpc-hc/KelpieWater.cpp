/*
 * (C) 2026 see Authors.txt
 *
 * This file is part of MPC-Kelpie.
 *
 * MPC-Kelpie is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * MPC-Kelpie is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "stdafx.h"
#include "mplayerc.h"
#include "KelpieWater.h"
#include "CMPCTheme.h"

namespace {
    //brightness of the first and the last row, relative to ScrollProgressColor
    struct Depth {
        float top;
        float bottom;
    };

    //how much of the shine colour is mixed in: everywhere, and in addition next to the position mark
    struct Shine {
        float base;
        float atMark;
    };

    bool IsDark()
    {
        return CMPCTheme::EffectiveThemeMode() == CMPCTheme::ModernThemeMode::DARK;
    }

    BYTE Mix(float channel, BYTE shine, float amount)
    {
        return BYTE(std::clamp(channel + (shine - channel) * amount + 0.5f, 0.0f, 255.0f));
    }

    bool Draw(CDC& dc, CRect rect, int dpi, const Depth& depth, const Shine& shine)
    {
        rect.DeflateRect(1, 1, 0, 1);

        CRect clip, r;
        if (dc.GetClipBox(clip) == ERROR) {
            return false;
        }
        if (!r.IntersectRect(rect, clip)) {
            return true; //nothing played yet, or not in the part that is repainted
        }

        CImage water;
        if (!water.Create(r.Width(), r.Height(), 32)) {
            return false;
        }

        const COLORREF color = CMPCTheme::ScrollProgressColor;
        const COLORREF shineColor = IsDark() ? RGB(165, 213, 213) : RGB(235, 245, 245);
        const int shineHeight = std::max(1, MulDiv(1, dpi, 144));
        const int shineLength = KelpieWater::ShineLength(dpi);

        for (int y = r.top; y < r.bottom; y++) {
            const int row = y - rect.top;
            const float light = depth.top + (depth.bottom - depth.top) * row / std::max(1, rect.Height() - 1);
            const float red = GetRValue(color) * light, green = GetGValue(color) * light, blue = GetBValue(color) * light;
            const bool shining = row >= shineHeight && row < 2 * shineHeight;
            RGBQUAD* d = static_cast<RGBQUAD*>(water.GetPixelAddress(0, y - r.top));
            for (int x = r.left; x < r.right; x++, d++) {
                float amount = 0.0f;
                if (shining) {
                    const float nearMark = std::max(0.0f, 1.0f - float(rect.right - x) / shineLength);
                    amount = shine.base + shine.atMark * nearMark * nearMark;
                }
                d->rgbRed = Mix(red, GetRValue(shineColor), amount);
                d->rgbGreen = Mix(green, GetGValue(shineColor), amount);
                d->rgbBlue = Mix(blue, GetBValue(shineColor), amount);
                d->rgbReserved = 0;
            }
        }
        return !!water.BitBlt(dc.GetSafeHdc(), r.TopLeft());
    }
}

bool KelpieWater::IsUsed()
{
    return AppIsThemeLoaded() && CMPCTheme::EffectiveThemeStyle() == CMPCTheme::ModernThemeStyle::KELPIE;
}

int KelpieWater::ShineLength(int dpi)
{
    return MulDiv(140, dpi, 96);
}

//the position mark and the unplayed part keep a contrast of at least 3:1 to every row except the shine
bool KelpieWater::DrawSeekbar(CDC& dc, const CRect& rect, int dpi)
{
    return IsUsed() && Draw(dc, rect, dpi, IsDark() ? Depth{ 1.10f, 0.87f } : Depth{ 1.03f, 0.82f }, { 0.14f, 0.34f });
}

//less depth than in the seekbar, the percentage needs 4.5:1
bool KelpieWater::DrawVolume(CDC& dc, const CRect& rect, int dpi)
{
    return IsUsed() && Draw(dc, rect, dpi, IsDark() ? Depth{ 1.00f, 0.87f } : Depth{ 1.03f, 0.99f }, { 0.20f, 0.0f });
}
