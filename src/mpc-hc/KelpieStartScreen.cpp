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

    //the columns of the clapperboard in logo.kelpie.png
    constexpr int logoWidth = 960;
    constexpr int clapperLeft = 315;
    constexpr int clapperRight = 643;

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

bool CKelpieStartScreen::Compose(const CSize& size, const CImage& logo, const CRect& logoRect)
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
    GdiFlush(); //the corners are blended straight into the bits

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
    if (!LoadCorner(pWnd->m_hWnd) || !CornersFit(r.Size(), logoRect)) {
        m_screen.Destroy();
        return false;
    }

    if (m_screen.IsNull() || r.Width() != m_screen.GetWidth() || r.Height() != m_screen.GetHeight() || logoRect != m_logoRect) {
        if (!Compose(r.Size(), logo, logoRect)) {
            return false;
        }
    }
    return !!m_screen.BitBlt(*pDC, 0, 0);
}
