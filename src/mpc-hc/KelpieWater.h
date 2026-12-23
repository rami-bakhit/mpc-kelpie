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

//the played part of the seekbar and the filled part of the volume control as water, in the MPC-Kelpie style
namespace KelpieWater
{
    bool IsUsed();

    //the water changes this far to the left of the position mark when the mark moves
    int ShineLength(int dpi);

    //rect includes the frame, which is left free; false means that nothing was drawn
    bool DrawSeekbar(CDC& dc, const CRect& rect, int dpi, bool raised);
    bool DrawVolume(CDC& dc, const CRect& rect, int dpi);

    //the part of the raised water and position mark above the channel, draw it before the frame and the background
    void DrawRaised(CDC& dc, const CRect& channel, const CRect& mark, int dpi);
}
