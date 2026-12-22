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

//MPC-Kelpie: colours of the minimize, maximize and close buttons. Windows draws them and only the Windows App SDK can
//colour them, so this uses the Windows App Runtime when it is installed. Without it the buttons keep the system colours.
struct KelpieCaptionColors {
    COLORREF captionBG;
    COLORREF captionFG;
    COLORREF buttonInactiveFG;
    COLORREF buttonHoverBG;
    COLORREF buttonPressedBG;
};

//colors is nullptr to go back to the system colours
void SetKelpieCaptionButtonColors(HWND hWnd, const KelpieCaptionColors* colors);
