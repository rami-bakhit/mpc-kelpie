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

    BYTE Mix(float channel, BYTE other, float amount)
    {
        return BYTE(std::clamp(channel + (other - channel) * amount + 0.5f, 0.0f, 255.0f));
    }

    //rows are counted from the first one below the frame, the raised water has negative ones
    class Water
    {
    public:
        Water(const CRect& rect, int dpi, const Depth& depth, const Shine& shine, bool raised)
            : m_rect(rect)
            , m_depth(depth)
            , m_shine(shine)
            , m_shineColor(IsDark() ? RGB(165, 213, 213) : RGB(235, 245, 245))
            , m_shineHeight(std::max(1, MulDiv(1, dpi, 144)))
            , m_shineLength(KelpieWater::ShineLength(dpi))
            , m_raiseHeight(raised ? MulDiv(2, dpi, 96) : 0)
            , m_fadeLength(raised ? MulDiv(40, dpi, 96) : 0)
            , m_raiseLength(std::min(m_fadeLength, rect.Width()))
            , m_raiseShine(IsDark() ? 0.75f : 0.30f)
        {
        }

        int RaiseHeight() const { return m_raiseHeight; }
        int RaiseLength() const { return m_raiseLength; }

        //how far the surface is above its usual place
        float Lift(int x) const
        {
            return m_raiseHeight * std::pow(Rise(x), 2.2f);
        }

        void SetRow(int row)
        {
            const float light = m_depth.top + (m_depth.bottom - m_depth.top) * std::max(0, row) / std::max(1, m_rect.Height() - 1);
            m_row = row;
            m_red = GetRValue(CMPCTheme::ScrollProgressColor) * light;
            m_green = GetGValue(CMPCTheme::ScrollProgressColor) * light;
            m_blue = GetBValue(CMPCTheme::ScrollProgressColor) * light;
        }

        RGBQUAD Pixel(int x) const
        {
            const float shine = m_row < 2 * m_shineHeight ? ShineAt(x) : 0.0f;
            return { Mix(m_blue, GetBValue(m_shineColor), shine), Mix(m_green, GetGValue(m_shineColor), shine), Mix(m_red, GetRValue(m_shineColor), shine), 0 };
        }

    private:
        //0 where the water starts to rise, 1 next to the position mark
        float Rise(int x) const
        {
            return m_raiseLength > 0 ? std::max(0.0f, 1.0f - float(m_rect.right - 1 - x) / m_raiseLength) : 0.0f;
        }

        float ShineAt(int x) const
        {
            const float distance = float(m_rect.right - x);
            float amount = 0.0f;
            if (m_row >= m_shineHeight) {
                const float nearMark = std::max(0.0f, 1.0f - distance / m_shineLength);
                amount = m_shine.base + m_shine.atMark * nearMark * nearMark;
                if (m_fadeLength > 0) {
                    amount *= std::clamp((distance / m_fadeLength - 0.23f) / 0.77f, 0.0f, 1.0f);
                }
            }
            const float rise = Rise(x);
            if (rise > 0.0f) {
                //the shine goes up with the surface
                const float first = m_shineHeight - Lift(x);
                const float covered = std::min(m_row + 1.0f, first + m_shineHeight) - std::max(float(m_row), first);
                if (covered > 0.0f) {
                    amount += (1.0f - amount) * covered * m_raiseShine * std::pow(rise, 1.2f);
                }
            }
            return amount;
        }

        const CRect m_rect;
        const Depth m_depth;
        const Shine m_shine;
        const COLORREF m_shineColor;
        const int m_shineHeight;
        const int m_shineLength;
        const int m_raiseHeight;
        const int m_fadeLength;
        const int m_raiseLength;
        const float m_raiseShine;
        int m_row = 0;
        float m_red = 0.0f;
        float m_green = 0.0f;
        float m_blue = 0.0f;
    };

    //the part of the channel or of the volume control inside its frame
    CRect Inside(CRect rect)
    {
        rect.DeflateRect(1, 1, 0, 1);
        return rect;
    }

    bool Draw(CDC& dc, const CRect& rect, Water water)
    {
        CRect clip, r;
        if (dc.GetClipBox(clip) == ERROR) {
            return false;
        }
        if (!r.IntersectRect(rect, clip)) {
            return true; //nothing played yet, or not in the part that is repainted
        }

        CImage image;
        if (!image.Create(r.Width(), r.Height(), 32)) {
            return false;
        }
        for (int y = r.top; y < r.bottom; y++) {
            RGBQUAD* d = static_cast<RGBQUAD*>(image.GetPixelAddress(0, y - r.top));
            water.SetRow(y - rect.top);
            for (int x = r.left; x < r.right; x++) {
                *d++ = water.Pixel(x);
            }
        }
        return !!image.BitBlt(dc.GetSafeHdc(), r.TopLeft());
    }

    Water SeekbarWater(const CRect& rect, int dpi, bool raised)
    {
        return Water(rect, dpi, IsDark() ? Depth{ 1.10f, 0.87f } : Depth{ 1.03f, 0.82f }, { 0.14f, 0.34f }, raised);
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
bool KelpieWater::DrawSeekbar(CDC& dc, const CRect& rect, int dpi, bool raised)
{
    return IsUsed() && Draw(dc, Inside(rect), SeekbarWater(Inside(rect), dpi, raised));
}

//less depth than in the seekbar, the percentage needs 4.5:1
bool KelpieWater::DrawVolume(CDC& dc, const CRect& rect, int dpi)
{
    return IsUsed() && Draw(dc, Inside(rect), Water(Inside(rect), dpi, IsDark() ? Depth{ 1.00f, 0.87f } : Depth{ 1.03f, 0.99f }, { 0.20f, 0.0f }, false));
}

void KelpieWater::DrawRaised(CDC& dc, const CRect& channel, const CRect& mark, int dpi)
{
    if (!IsUsed()) {
        return;
    }
    CRect played(Inside(channel));
    played.right = mark.left;
    Water water = SeekbarWater(played, dpi, true);

    //from the highest row down to the upper line of the frame, never beside the channel
    CRect r(played.right - std::max(0, water.RaiseLength()), played.top - water.RaiseHeight(), mark.right, played.top);
    r.left = std::max(r.left, played.left);
    r.right = std::min(r.right, channel.right - 1);
    CImage image;
    if (r.IsRectEmpty() || !image.Create(r.Width(), r.Height(), 32)) {
        return;
    }
    const COLORREF markColor = CMPCTheme::SeekbarCurrentPositionColor;
    for (int y = r.top; y < r.bottom; y++) {
        const COLORREF behind = y == r.bottom - 1 ? CMPCTheme::NoBorderColor : CMPCTheme::ContentBGColor;
        RGBQUAD* d = static_cast<RGBQUAD*>(image.GetPixelAddress(0, y - r.top));
        water.SetRow(y - played.top);
        for (int x = r.left; x < r.right; x++, d++) {
            if (x >= mark.left) {
                *d = { GetBValue(markColor), GetGValue(markColor), GetRValue(markColor), 0 };
                continue;
            }
            const float empty = 1.0f - std::clamp(water.Lift(x) - (r.bottom - 1 - y), 0.0f, 1.0f);
            const RGBQUAD p = water.Pixel(x);
            *d = { Mix(p.rgbBlue, GetBValue(behind), empty), Mix(p.rgbGreen, GetGValue(behind), empty), Mix(p.rgbRed, GetRValue(behind), empty), 0 };
        }
    }
    if (image.BitBlt(dc.GetSafeHdc(), r.TopLeft())) {
        dc.ExcludeClipRect(&r);
    }
}
