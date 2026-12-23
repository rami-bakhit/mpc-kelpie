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

#pragma once

//MPC-Kelpie: the start screen (the built-in logo) of the MPC-Kelpie theme style, with a knot in every corner
//and a reflection of the logo in water
class CKelpieStartScreen
{
    CImage m_screen;
    CImage m_corner;
    CRect m_logoRect;
    HMONITOR m_hMonitor = nullptr;
    UINT m_dpi = 0;
    bool m_kelpieLogo = false;

    bool IsUsed() const;
    void Release();
    bool LoadCorner(HWND hWnd);
    bool CornersFit(const CSize& size, const CRect& logoRect) const;
    bool Compose(const CSize& size, const CImage& logo, const CRect& logoRect, bool corners);

public:
    //after every change of the logo, builtIn is false for cover art and external files
    void LogoLoaded(bool builtIn);
    //true when the logo still has the colour profile of the monitor the window was on before
    bool MonitorChanged(HWND hWnd);
    //returns false when it draws nothing, because the logo or the theme style is another one
    bool Draw(CWnd* pWnd, CDC* pDC, const CImage& logo, const CRect& logoRect);
    void VideoShown() { Release(); }
};
