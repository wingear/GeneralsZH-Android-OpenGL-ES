/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

// FILE: ControlBarMobileLayout.h /////////////////////////////////////////////
// Touch-screen layout of the in-game control bar.
//
// ControlBar.wnd is authored for 800x600 and the window manager scales X and Y
// independently, so on a 20:9 phone the whole bar is stretched ~1.7x sideways.
// This layout re-places the bar's windows with one uniform scale (screen
// height / 600) and anchors each block to its own screen edge:
//   * radar (LeftHUD)                  - bottom-left corner, money above it and
//                                        the power bar standing up to its right
//   * unit info / build queue / exp    - bottom-right corner
//   * command buttons                  - 2x7 column on the right edge above it,
//                                        the small buttons on top
//   * general's power shortcuts        - left of the command column
//   * general's promotions window      - same shape, uniform scale, top centre
// The faction background art (one 800x191 image) cannot follow such a layout,
// so it is replaced by plain panels behind each block.
//
// The same switch also turns on touch-specific command tweaks: a tap on empty
// ground deselects a selected building instead of setting its rally point (the
// rally point is set with the flag button), and the stock "lower the bar" button
// becomes a cancel button (a red cross) doing what a right click does on PC:
// cancel the pending action (special power target, building placement, ...) or,
// with none pending, deselect. A selection box button next to the radar turns
// one-finger drags into selection boxes (see the touch layer in SDL3GameEngine).
//
// Enabled on Android; GX_UI_LAYOUT=classic (uilayout.txt) restores the
// original bar.
///////////////////////////////////////////////////////////////////////////////

#pragma once

class GameWindow;

namespace ControlBarMobileLayout
{
	/// true when the mobile layout replaces the stock control bar layout
	Bool isEnabled();

	/// remember the stock geometry of a freshly created control bar window tree;
	/// call while ControlBar.wnd is still at its WND positions
	void capture( GameWindow *master );

	/// re-place the control bar windows under 'master' (ControlBar.wnd:ControlBarParent);
	/// safe to call repeatedly, e.g. after every control bar scheme change
	void apply( GameWindow *master );

	/// hang the general's power shortcut bar (its own layout) next to the command column
	void applySpecialPowerShortcut( GameWindow *parent );
	/// Reset per-match entry state and arm it only when the HUD is shown.
	void resetCommandEntry();
	void prepareCommandEntry( Bool animated );
	/// Synchronize the one-time command entry with the shortcut animation.
	void beginCommandEntry( GameWindow *shortcut, Bool animated );
	void beginCommandEntryWithoutShortcut( Int restY, Bool animated );

	/// put the build tooltip (ControlBarPopupDescription.wnd) next to the button it describes
	void placeBuildTooltip( GameWindow *tooltip, GameWindow *anchor );

	/// true while there is a pending action a right click would cancel on PC
	Bool hasPendingAction();

	/// cancel the pending action (GUI command, building placement, attack-move mode),
	/// or deselect everything when there is none
	void cancelPendingAction();

	/// per frame: show the cancel button only while there is something to cancel or deselect
	void update();

	// --- selection box button (above the cancel button). The touch layer
	//     owns its gestures: a tap latches the box mode for the next one-finger drag,
	//     holding it keeps the mode on while another finger draws boxes.
	Bool boxButtonContains( Int x, Int y );   ///< x, y in game pixels
	void setBoxSelectLatched( Bool latched );
	Bool isBoxSelectLatched();
	void setBoxSelectHeld( Bool held );
	void setBoxSelectActive( Bool active );   ///< a box is being drawn (lights the button)
	Bool isBoxSelectArmed();                  ///< latched or held

	/// draw the panels behind the blocks (replaces the scheme background art)
	void drawPanels();
}
