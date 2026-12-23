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
#include "KelpieStartScreen.h"
#include "CMPCTheme.h"
#include "CMPCThemeUtil.h"
#include "ColorProfileUtil.h"
#include "DpiHelper.h"
#include "SVGImage.h"

namespace {
    //sizes at 100% scaling
    constexpr int cornerMargin = 8;
    constexpr int cornerKnotSize = 80; //the part of kelpie-corner.svg before its bands start to fade

    //logo.kelpie.png: the clapperboard, the line under it and the caption
    constexpr int logoWidth = 960;
    constexpr int clapperLeft = 315;
    constexpr int clapperRight = 643;
    constexpr int clapperTop = 23;
    constexpr int clapperBottom = 424;
    constexpr int lineTop = 464;
    constexpr int lineBottom = 468;
    constexpr int lineHalfWidth = 169;
    constexpr int captionTop = 487;
    constexpr int captionBottom = 520;
    constexpr int captionLeft = 310;
    constexpr int captionRight = 649;

    //the water, in pixels of logo.kelpie.png
    constexpr int waterDepth = 294;
    constexpr int waterHalfWidth = 600;
    constexpr int reflectionGap = 14;
    constexpr float reflectionHeight = 0.62f; //of the height of the clapperboard

    //0 outside of the range, 1 inside, with a soft edge that ends at first and last
    float SoftRange(float value, float first, float last, float edge)
    {
        return std::clamp(std::min(value - first, last - value) / edge, 0.0f, 1.0f);
    }

    void Lighten(BYTE& channel, float value)
    {
        channel = std::max(channel, BYTE(std::min(value, 255.0f)));
    }

    //the clapperboard with pad columns on both sides, slightly blurred, as rows of blue, green and red
    std::vector<float> CopyClapper(const CImage& logo, int left, int top, int width, int height, int pad)
    {
        static const float kernel[] = { 1 / 16.0f, 4 / 16.0f, 6 / 16.0f, 4 / 16.0f, 1 / 16.0f };
        const int bytes = logo.GetBPP() / 8, stride = (width + 2 * pad) * 3;
        std::vector<float> rows(size_t(stride) * height), copy(rows.size());
        for (int y = 0; y < height; y++) {
            const BYTE* s = static_cast<const BYTE*>(logo.GetPixelAddress(left, top + y));
            for (int x = 0; x < width; x++) {
                for (int k = 0; k < 5; k++) {
                    const BYTE* p = s + std::clamp(x + k - 2, 0, width - 1) * bytes;
                    for (int c = 0; c < 3; c++) {
                        rows[size_t(stride) * y + (pad + x) * 3 + c] += p[c] * kernel[k];
                    }
                }
            }
        }
        for (int y = 0; y < height; y++) {
            for (int k = 0; k < 5; k++) {
                const float* s = &rows[size_t(stride) * std::clamp(y + k - 2, 0, height - 1)];
                float* d = &copy[size_t(stride) * y];
                for (int x = 0; x < stride; x++) {
                    d[x] += s[x] * kernel[k];
                }
            }
        }
        return copy;
    }

    //the line of the logo is the surface: it fades out to both sides, and a faint wavy reflection fades out below it
    void DrawWater(CImage& screen, const CImage& logo, const CRect& logoRect)
    {
        const float scale = float(logoRect.Width()) / logoWidth;
        const int left = int(clapperLeft * scale), top = int(clapperTop * scale);
        const int width = int((clapperRight - clapperLeft) * scale), height = int((clapperBottom - clapperTop) * scale);
        const int line = logoRect.top + std::lround((lineTop + 1.5f) * scale - 0.5f); //the first of its two bright rows
        const int surface = logoRect.top + int(std::ceil(lineBottom * scale));
        const int depth = std::min<int>(screen.GetHeight() - surface - 2, std::lround(waterDepth * scale));
        if (logo.GetBPP() < 24 || width < 32 || depth < 2) {
            return; //too small to be seen
        }

        const BYTE* lineColor = static_cast<const BYTE*>(logo.GetPixelAddress(logo.GetWidth() / 2, line - logoRect.top));
        for (int y = 0; y < 2; y++) {
            RGBQUAD* d = static_cast<RGBQUAD*>(screen.GetPixelAddress(0, line + y));
            for (int x = 0; x < screen.GetWidth(); x++) {
                const float distance = std::abs(x + 0.5f - logoRect.left - logoRect.Width() / 2.0f) / scale;
                if (distance > lineHalfWidth && distance < waterHalfWidth) {
                    const float light = 0.62f * std::pow(1.0f - distance / waterHalfWidth, 1.8f) / (y + 1);
                    Lighten(d[x].rgbBlue, lineColor[0] * light);
                    Lighten(d[x].rgbGreen, lineColor[1] * light);
                    Lighten(d[x].rgbRed, lineColor[2] * light);
                }
            }
        }

        const int pad = int(8 * scale) + 2; //more than the waves move a pixel
        const int columns = width + 2 * pad;
        const std::vector<float> clapper = CopyClapper(logo, left, top, width, height, pad);
        for (int y = 0; y < depth; y++) {
            const float row = height - 1 - (y - reflectionGap * scale) / reflectionHeight;
            const int row0 = int(std::floor(row));
            if (row0 < 0 || row0 + 1 >= height) {
                continue;
            }
            const float* s0 = &clapper[size_t(columns) * 3 * row0];
            const float* s1 = s0 + columns * 3;
            const float down = float(y) / depth, logoY = y / scale;
            const float wave = (1.0f + 5.5f * down) * scale;
            const float phase = logoY * 0.3f * (1.0f - 0.45f * down);
            const float fade = 0.46f * std::pow(1.0f - down, 1.5f);
            const float behindCaption = SoftRange(logoY + lineBottom, captionTop - 22.0f, captionBottom + 22.0f, 14.0f);
            RGBQUAD* d = static_cast<RGBQUAD*>(screen.GetPixelAddress(0, surface + y)) + logoRect.left + left - pad;
            for (int x = 0; x < columns; x++) {
                const float logoX = (left - pad + x) / scale;
                const float column = x + wave * std::sin(phase + 0.9f * std::sin(logoX * 0.011f + 1.0f));
                const int column0 = int(std::floor(column));
                if (column0 < 0 || column0 + 1 >= columns) {
                    continue;
                }
                float color[3];
                for (int c = 0; c < 3; c++) {
                    const int i = column0 * 3 + c;
                    const float upper = s0[i] + (s0[i + 3] - s0[i]) * (column - column0);
                    const float lower = s1[i] + (s1[i + 3] - s1[i]) * (column - column0);
                    color[c] = upper + (lower - upper) * (row - row0);
                }
                //mostly turquoise, with a bit of the colours of the logo, and darker behind the caption
                const float gray = 0.11f * color[0] + 0.59f * color[1] + 0.3f * color[2];
                const float light = fade * (1.0f - 0.62f * behindCaption * SoftRange(logoX, captionLeft - 10.0f, captionRight + 16.0f, 14.0f));
                Lighten(d[x].rgbBlue, (0.64f * gray + 0.2f * color[0]) * light);
                Lighten(d[x].rgbGreen, (0.64f * gray + 0.2f * color[1]) * light);
                Lighten(d[x].rgbRed, (0.32f * gray + 0.2f * color[2]) * light);
            }
        }
    }

    void BlendMirrored(CImage& dest, const CImage& src, int left, int top, bool mirrorX, bool mirrorY)
    {
        const int width = src.GetWidth(), height = src.GetHeight();
        for (int y = 0; y < height; y++) {
            const RGBQUAD* s = static_cast<const RGBQUAD*>(src.GetPixelAddress(0, y));
            RGBQUAD* d = static_cast<RGBQUAD*>(dest.GetPixelAddress(left, top + (mirrorY ? height - 1 - y : y)));
            for (int x = 0; x < width; x++) {
                const int alpha = s[x].rgbReserved;
                if (alpha) {
                    RGBQUAD& p = d[mirrorX ? width - 1 - x : x];
                    p.rgbRed = BYTE((s[x].rgbRed * alpha + p.rgbRed * (255 - alpha) + 127) / 255);
                    p.rgbGreen = BYTE((s[x].rgbGreen * alpha + p.rgbGreen * (255 - alpha) + 127) / 255);
                    p.rgbBlue = BYTE((s[x].rgbBlue * alpha + p.rgbBlue * (255 - alpha) + 127) / 255);
                }
            }
        }
    }
}

bool CKelpieStartScreen::IsUsed() const
{
    return m_kelpieLogo && AppIsThemeLoaded() && CMPCTheme::EffectiveThemeStyle() == CMPCTheme::ModernThemeStyle::KELPIE;
}

void CKelpieStartScreen::Release()
{
    m_screen.Destroy();
    m_corner.Destroy();
}

void CKelpieStartScreen::LogoLoaded(bool builtIn)
{
    const CAppSettings& s = AfxGetAppSettings();
    const UINT logoId = s.nLogoId == -1 ? CMPCThemeUtil::defaultLogo() : s.nLogoId;
    m_kelpieLogo = builtIn && logoId == IDF_LOGO_KELPIE;
    Release();
}

bool CKelpieStartScreen::MonitorChanged(HWND hWnd)
{
    if (!IsUsed() || !AfxGetAppSettings().fLogoColorProfileEnabled) {
        return false;
    }
    HMONITOR hMonitor = MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST);
    if (hMonitor == m_hMonitor) {
        return false;
    }
    m_hMonitor = hMonitor;
    Release();
    return true;
}

bool CKelpieStartScreen::LoadCorner(HWND hWnd)
{
    const UINT dpi = DpiHelper::GetDPIForWindow(hWnd);
    if (m_corner.IsNull() || dpi != m_dpi) {
        Release();
        if (FAILED(SVGImage::Load(IDF_SVG_KELPIE_CORNER, m_corner, dpi / 96.0f))) {
            return false;
        }
        m_dpi = dpi;
        if (AfxGetAppSettings().fLogoColorProfileEnabled) {
            ColorProfileUtil::applyColorProfile(hWnd, m_corner); //like the logo, or their colours would differ
        }
    }
    return true;
}

bool CKelpieStartScreen::CornersFit(const CSize& size, const CRect& logoRect) const
{
    const int margin = MulDiv(cornerMargin, m_dpi, 96);
    const int left = logoRect.left + MulDiv(logoRect.Width(), clapperLeft, logoWidth);
    const int right = logoRect.left + MulDiv(logoRect.Width(), clapperRight, logoWidth);

    //the bands may meet between two corners, but not reach the clapperboard or the knot of the next corner
    return margin + m_corner.GetWidth() <= std::min<int>(left, size.cx - right)
           && 2 * margin + m_corner.GetHeight() + MulDiv(cornerKnotSize, m_dpi, 96) <= size.cy;
}

bool CKelpieStartScreen::Compose(const CSize& size, const CImage& logo, const CRect& logoRect, bool corners)
{
    m_screen.Destroy();
    if (!m_screen.Create(size.cx, size.cy, 32)) {
        return false;
    }
    m_logoRect = logoRect;

    HDC hDC = m_screen.GetDC();
    const bool drawn = PatBlt(hDC, 0, 0, size.cx, size.cy, BLACKNESS) && logo.BitBlt(hDC, logoRect.TopLeft());
    m_screen.ReleaseDC();
    if (!drawn) {
        m_screen.Destroy();
        return false;
    }
    GdiFlush(); //the rest is drawn straight into the bits

    DrawWater(m_screen, logo, logoRect);
    if (!corners) {
        return true;
    }

    const int margin = MulDiv(cornerMargin, m_dpi, 96);
    const int right = size.cx - margin - m_corner.GetWidth();
    const int bottom = size.cy - margin - m_corner.GetHeight();
    BlendMirrored(m_screen, m_corner, margin, margin, false, false);
    BlendMirrored(m_screen, m_corner, right, margin, true, false);
    BlendMirrored(m_screen, m_corner, margin, bottom, false, true);
    BlendMirrored(m_screen, m_corner, right, bottom, true, true);
    return true;
}

bool CKelpieStartScreen::Draw(CWnd* pWnd, CDC* pDC, const CImage& logo, const CRect& logoRect)
{
    if (!IsUsed()) {
        Release();
        return false;
    }

    CRect r;
    pWnd->GetClientRect(r);
    const bool corners = LoadCorner(pWnd->m_hWnd) && CornersFit(r.Size(), logoRect);
    if (m_screen.IsNull() || r.Width() != m_screen.GetWidth() || r.Height() != m_screen.GetHeight() || logoRect != m_logoRect) {
        if (!Compose(r.Size(), logo, logoRect, corners)) {
            return false;
        }
    }
    return !!m_screen.BitBlt(*pDC, 0, 0);
}
