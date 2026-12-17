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

// FILE: ControlBarMobileLayout.cpp ///////////////////////////////////////////
// Touch-screen layout of the in-game control bar, see ControlBarMobileLayout.h
///////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "GameClient/ControlBarMobileLayout.h"
#include "GameClient/MobileSafeArea.h"

#include "Common/FileSystem.h"
#include "Common/NameKeyGenerator.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "GameClient/ControlBar.h"
#include "GameClient/Display.h"
#include "GameClient/DisplayStringManager.h"
#include "GameClient/Gadget.h"
#include "GameClient/GadgetStaticText.h"
#include "GameClient/GameText.h"
#include "GameClient/GameWindow.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/HeaderTemplate.h"
#include "GameClient/InGameUI.h"
#include "GameClient/Image.h"
#include "GameClient/WinInstanceData.h"
#include "GameLogic/RankInfo.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <vector>

namespace
{

// ControlBar.wnd authoring resolution (its CREATIONRESOLUTION)
const Real WND_W = 800.0f;
const Real WND_H = 600.0f;

// WND x ranges of the stock bar: radar block on the left, unit info on the right
const Real WND_LEFT_BLOCK_END = 187.0f;
const Real WND_RIGHT_BLOCK_START = 614.0f;

struct Box
{
	Real x, y, w, h;
};

struct HudSkin
{
	const char *side;
	const char *texture;
	ICoord2D radarTopRight;
	Int radarTop;
	Int panelTop;
};

// GeneralsX @feature Codex 12/12/2026 Sample each retail faction's own HUD artwork.
const HudSkin HUD_SKINS[] = {
	{ "USA",     "SACommandBar.tga", { 173, 91 }, 89, 125 },
	{ "China",   "SNCommandBar.tga", { 236, 135 }, 90, 119 },
	{ "GLA",     "SUCommandBar.tga", { 214, 112 }, 89, 123 },
};
const HudSkin *s_skin = nullptr;

// GeneralsX @feature Codex 12/12/2026 Place the live USA HUD in the artwork's pixel coordinates.
#define USA_LEFT_HUD_TEXTURE "SAMobileLeftHUD2.tga"
const Box USA_LEFT_HUD_ART = { 0, 59, 242, 197 };
const Box USA_ATTACK_LAMP_ART = { 152, 70, 28, 14 };
Bool s_useUsaLeftHud = FALSE;
GameWinDrawFunc s_stockAttackLampDraw = nullptr;
GameWinDrawFunc s_stockMoneyDraw = nullptr;

struct HudSliceImage : Image {};

const HudSkin *localHudSkin()
{
	Player *player = ThePlayerList ? ThePlayerList->getLocalPlayer() : nullptr;
	if (!player || player->isPlayerObserver())
		return nullptr;
	const AsciiString side = player->getBaseSide().isEmpty() ? player->getSide() : player->getBaseSide();
	if (side.compareNoCase("America") == 0)
		return &HUD_SKINS[0];
	for (const HudSkin &skin : HUD_SKINS)
		if (side.compareNoCase(skin.side) == 0)
			return &skin;
	return nullptr;
}

typedef std::map<GameWindow *, Box> BoxMap;

GameWindow *s_master = nullptr;
BoxMap s_wndBox;              ///< every window of the bar, absolute rect in WND (800x600) space
std::vector<GameWindow *> s_panelWindows;
GameWindow *s_commandBlocker = nullptr;
GameWindow *s_radarBlocker = nullptr;
std::vector<GameWindow *> s_commandButtons;
Bool s_commandPanelVisible = FALSE;
BoxMap s_commandRoots;        ///< final absolute rectangles of command subtree roots
GameWindow *s_entryShortcut = nullptr;
Real s_entryShortcutRestX = 0.0f;
Bool s_entryFollowsMaster = FALSE;
Int s_entryMasterRestY = 0;
Bool s_commandEntryRequested = FALSE;
Bool s_commandEntryStarted = FALSE;
Bool s_commandEntryFinished = FALSE;
Real s_commandSlideX = 0.0f;
std::vector<Box> s_panels;    ///< panels drawn behind the blocks, relative to the master window

// bottom-right corner the general's power shortcut bar hangs from (left of the command column)
Real s_shortcutRight = 0.0f;
Real s_shortcutBottom = 0.0f;
Bool s_haveShortcutAnchor = FALSE;
Real s_shortcutLeft = -1.0f;     ///< left edge of the placed shortcut bar, -1 until there is one
Real s_leftPanelRight = 0.0f;    ///< right edge of the radar panel
Real s_gap = 0.0f;
GameWindow *s_cancelButton = nullptr;   ///< ButtonLarge, reused as "cancel the pending action"
GameWindow *s_boxButton = nullptr;      ///< ButtonMedium, reused as the selection box button
Bool s_boxLatched = FALSE;              ///< tapped: the next one-finger drag draws a box
Bool s_boxHeld = FALSE;                 ///< held down: drags draw boxes while it is held
Bool s_boxActive = FALSE;               ///< a selection box is being drawn, by any gesture

GameWindow *s_expWindow = nullptr;      ///< GeneralsExpPoints.wnd:GenExpParent (general's promotions)
BoxMap s_expBox;                        ///< its stock geometry in WND space

Bool isWindow( GameWindow *win, const char *name )
{
	return win->winGetWindowId() == (Int)TheNameKeyGenerator->nameToKey( name );
}

// GeneralsX @bugfix Codex 12/12/2026 Fit promotions text within the scaled artwork.
void fitPromotionText(const BoxMap &target, Real scale)
{
	if (!TheHeaderTemplateManager || !TheFontLibrary || !TheDisplayStringManager)
		return;

	DisplayString *measure = TheDisplayStringManager->newDisplayString();
	for (const auto &entry : target)
	{
		GameWindow *win = entry.first;
		WinInstanceData *data = win->winGetInstanceData();
		HeaderTemplate *header = TheHeaderTemplateManager->findHeaderTemplate(data->m_headerTemplateName);
		if (!header)
			continue;

		std::vector<UnicodeString> labels;
		labels.push_back(BitIsSet(win->winGetStyle(), GWS_STATIC_TEXT) ? GadgetStaticTextGetText(win) : data->getText());
		if (isWindow(win, "GeneralsExpPoints.wnd:StaticTextTitle") && TheRankInfoStore && TheGameText)
		{
			for (Int rank = 1; rank <= TheRankInfoStore->getRankLevelCount(); ++rank)
			{
				AsciiString key;
				key.format("SCIENCE:Rank%d", rank);
				Bool exists = FALSE;
				const UnicodeString title = TheGameText->fetch(key, &exists);
				if (exists)
					labels.push_back(title);
			}
		}

		const Int width = std::max(1, Int(entry.second.w) - 12);
		const Int height = std::max(1, Int(entry.second.h) - 2);
		for (Int point = std::max(1, Int(header->m_point * scale)); point >= 1; --point)
		{
			GameFont *font = TheFontLibrary->getFont(header->m_fontName, point, header->m_bold);
			if (!font || font->height > height)
				continue;
			measure->setFont(font);
			const Bool fits = std::all_of(labels.begin(), labels.end(), [&](const UnicodeString &label) {
				measure->setText(label);
				return measure->getWidth() <= width;
			});
			if (fits)
			{
				win->winSetFont(font);
				break;
			}
		}
	}
	TheDisplayStringManager->freeDisplayString(measure);
}

GameWindow *findWindow( const char *name )
{
	for( BoxMap::iterator it = s_wndBox.begin(); it != s_wndBox.end(); ++it )
	{
		if( isWindow( it->first, name ) )
			return it->first;
	}
	return nullptr;
}

Box wndBoxOf( GameWindow *win, Real w, Real h )
{
	if( win )
		return s_wndBox[ win ];
	Box b = { 0.0f, 0.0f, w, h };
	return b;
}

Real centerX( const Box &b ) { return b.x + b.w * 0.5f; }
Real centerY( const Box &b ) { return b.y + b.h * 0.5f; }

Bool contains( const Box &b, Real x, Real y )
{
	return x >= b.x && x <= b.x + b.w && y >= b.y && y <= b.y + b.h;
}

Box wndBoxFromScreen( GameWindow *win, Real sx, Real sy )
{
	Int x, y, w, h;
	win->winGetScreenPosition( &x, &y );
	win->winGetSize( &w, &h );
	Box b = { x / sx, y / sy, w / sx, h / sy };
	return b;
}

void captureTree( GameWindow *win, Real sx, Real sy, BoxMap &out )
{
	for( ; win; win = win->winGetNext() )
	{
		out[ win ] = wndBoxFromScreen( win, sx, sy );
		captureTree( win->winGetChild(), sx, sy, out );
	}
}

// Lay the children of a horizontal context panel (under construction, OCL timer,
// beacon, observer info) out top to bottom inside the narrow command column.
// A child whose centre lies inside an earlier sibling (a label drawn over a
// progress bar) keeps its placement relative to that sibling.
void stackChildren( GameWindow *panel, const Box &area, Real scale, Real gap, BoxMap &target )
{
	std::vector<GameWindow *> kids;
	for( GameWindow *child = panel->winGetChild(); child; child = child->winGetNext() )
		kids.push_back( child );

	std::sort( kids.begin(), kids.end(), []( GameWindow *a, GameWindow *b )
	{
		const Box &ba = s_wndBox[ a ];
		const Box &bb = s_wndBox[ b ];
		return ba.y != bb.y ? ba.y < bb.y : ba.x < bb.x;
	} );

	const Real maxW = area.w - 2.0f * gap;
	Real cursor = area.y + gap;
	for( size_t i = 0; i < kids.size(); ++i )
	{
		const Box &b = s_wndBox[ kids[ i ] ];

		GameWindow *host = nullptr;
		for( size_t j = 0; j < i && !host; ++j )
		{
			if( contains( s_wndBox[ kids[ j ] ], centerX( b ), centerY( b ) ) )
				host = kids[ j ];
		}
		if( host )
		{
			const Box &hb = s_wndBox[ host ];
			const Box &ht = target[ host ];
			const Real kx = ht.w / hb.w;
			const Real ky = ht.h / hb.h;
			Box t = { ht.x + ( b.x - hb.x ) * kx, ht.y + ( b.y - hb.y ) * ky, b.w * kx, b.h * ky };
			target[ kids[ i ] ] = t;
			continue;
		}

		Real w = b.w * scale;
		Real h = b.h * scale;
		if( kids[ i ]->winGetStyle() & ( GWS_STATIC_TEXT | GWS_ENTRY_FIELD | GWS_PROGRESS_BAR ) )
		{
			// text keeps its font size, so give it the full width instead of shrinking it
			w = maxW;
		}
		else if( w > maxW )
		{
			h *= maxW / w;
			w = maxW;
		}
		Box t = { area.x + ( area.w - w ) * 0.5f, cursor, w, h };
		target[ kids[ i ] ] = t;
		cursor += h + gap;
	}
}

Int toInt( Real v )
{
	return (Int)std::floor( v + 0.5f );
}

void drawHudSlice(Image &image, Int sx, Int sy, Int ex, Int ey, Int x, Int y, Int right, Int bottom,
	Color tint = 0xFFFFFFFF)
{
	if (right <= x || bottom <= y)
		return;
	Region2D uv = { { (sx + 0.5f) / 1024.0f, (sy + 0.5f) / 256.0f },
		{ (ex - 0.5f) / 1024.0f, (ey - 0.5f) / 256.0f } };
	image.setUV(&uv);
	TheDisplay->drawImage(&image, x, y, right, bottom, tint);
}

void drawUsaAttackLamp(GameWindow *window, WinInstanceData *data)
{
	if (!s_useUsaLeftHud)
	{
		if (s_stockAttackLampDraw)
			s_stockAttackLampDraw(window, data);
		return;
	}

	// The alert animation alternates the enabled state of this window.
	// In the lit phase the original artwork is already visible underneath.
	if (!BitIsSet(window->winGetStatus(), WIN_STATUS_ENABLED))
		return;

	Int x, y, w, h;
	window->winGetScreenPosition(&x, &y);
	window->winGetSize(&w, &h);
	HudSliceImage image;
	image.setFilename(USA_LEFT_HUD_TEXTURE);
	const Box &lamp = USA_ATTACK_LAMP_ART;
	drawHudSlice(image, toInt(lamp.x), toInt(lamp.y), toInt(lamp.x + lamp.w), toInt(lamp.y + lamp.h),
		x, y, x + w, y + h, GameMakeColor(140, 140, 140, 255));
}

void drawUsaMoney(GameWindow *window, WinInstanceData *data)
{
	if (!s_stockMoneyDraw)
		return;

	TextData *text = static_cast<TextData *>(window->winGetUserData());
	if (!s_useUsaLeftHud || !text)
	{
		s_stockMoneyDraw(window, data);
		return;
	}

	const Bool centered = text->centered;
	text->centered = TRUE;
	s_stockMoneyDraw(window, data);
	text->centered = centered;
}

// The cancel button: a red cross on a dark panel, brighter while pressed
void drawCancelButton( GameWindow *window, WinInstanceData *instData )
{
	Int x, y, w, h;
	window->winGetScreenPosition( &x, &y );
	window->winGetSize( &w, &h );

	const Bool pressed = BitIsSet( instData->getState(), WIN_STATE_SELECTED );
	const Bool hilited = BitIsSet( instData->getState(), WIN_STATE_HILITED );
	TheDisplay->drawFillRect( x, y, w, h, pressed ? GameMakeColor( 90, 20, 20, 220 ) : GameMakeColor( 12, 16, 20, 200 ) );
	TheDisplay->drawOpenRect( x, y, w, h, 2.0f, hilited ? GameMakeColor( 230, 90, 90, 255 ) : GameMakeColor( 110, 130, 150, 220 ) );

	const Int inset = std::min( w, h ) / 4;
	const Real thickness = std::max( 3.0f, std::min( w, h ) / 9.0f );
	const Color red = GameMakeColor( 230, 40, 40, 255 );
	TheDisplay->drawLine( x + inset, y + inset, x + w - inset, y + h - inset, thickness, red );
	TheDisplay->drawLine( x + w - inset, y + inset, x + inset, y + h - inset, thickness, red );
}

// The selection box button: a dashed rectangle, lit while the box mode is armed
// or a box is being drawn (whatever gesture started it)
void drawBoxButton( GameWindow *window, WinInstanceData *instData )
{
	Int x, y, w, h;
	window->winGetScreenPosition( &x, &y );
	window->winGetSize( &w, &h );

	const Bool armed = s_boxLatched || s_boxHeld || s_boxActive;
	TheDisplay->drawFillRect( x, y, w, h, armed ? GameMakeColor( 20, 70, 30, 220 ) : GameMakeColor( 12, 16, 20, 200 ) );
	TheDisplay->drawOpenRect( x, y, w, h, 2.0f, armed ? GameMakeColor( 120, 230, 120, 255 ) : GameMakeColor( 110, 130, 150, 220 ) );

	// dashed square, the look of the drag box
	const Int inset = std::min( w, h ) / 4;
	const Real thickness = std::max( 2.0f, std::min( w, h ) / 16.0f );
	const Color line = armed ? GameMakeColor( 160, 255, 160, 255 ) : GameMakeColor( 230, 230, 230, 255 );
	const Int x0 = x + inset, y0 = y + inset, x1 = x + w - inset, y1 = y + h - inset;
	const Int dashes = 4;
	for( Int i = 0; i < dashes; ++i )
	{
		const Int ax = x0 + ( x1 - x0 ) * ( 2 * i ) / ( 2 * dashes - 1 );
		const Int bx = x0 + ( x1 - x0 ) * ( 2 * i + 1 ) / ( 2 * dashes - 1 );
		const Int ay = y0 + ( y1 - y0 ) * ( 2 * i ) / ( 2 * dashes - 1 );
		const Int by = y0 + ( y1 - y0 ) * ( 2 * i + 1 ) / ( 2 * dashes - 1 );
		TheDisplay->drawLine( ax, y0, bx, y0, thickness, line );
		TheDisplay->drawLine( ax, y1, bx, y1, thickness, line );
		TheDisplay->drawLine( x0, ay, x0, by, thickness, line );
		TheDisplay->drawLine( x1, ay, x1, by, thickness, line );
	}
}

void placeChildren( GameWindow *parent, const Box &parentAbs, BoxMap &target )
{
	for( GameWindow *child = parent->winGetChild(); child; child = child->winGetNext() )
	{
		BoxMap::iterator it = target.find( child );
		if( it == target.end() )
			continue;
		const Box &t = it->second;
		child->winSetPosition( toInt( t.x - parentAbs.x ), toInt( t.y - parentAbs.y ) );
		child->winSetSize( toInt( t.w ), toInt( t.h ) );
		placeChildren( child, t, target );
	}
}

}  // namespace

namespace ControlBarMobileLayout
{

Bool isEnabled()
{
#if defined(__ANDROID__)
	static Int enabled = -1;
	if( enabled < 0 )
	{
		const char *mode = getenv( "GX_UI_LAYOUT" );
		enabled = ( mode && strcmp( mode, "classic" ) == 0 ) ? 0 : 1;
	}
	return enabled != 0;
#else
	return FALSE;
#endif
}

void capture( GameWindow *master )
{
	s_master = master;
	s_wndBox.clear();
	s_panels.clear();
	s_panelWindows.clear();
	s_commandButtons.clear();
	s_commandRoots.clear();
	s_commandSlideX = 0.0f;
	resetCommandEntry();
	s_commandBlocker = nullptr;
	s_commandPanelVisible = FALSE;
	s_haveShortcutAnchor = FALSE;
	s_shortcutLeft = -1.0f;
	s_cancelButton = nullptr;
	s_boxButton = nullptr;
	s_boxLatched = FALSE;
	s_boxHeld = FALSE;
	s_boxActive = FALSE;
	s_expWindow = nullptr;
	s_expBox.clear();
	if( !master || !TheDisplay )
		return;

	const Real sx = TheDisplay->getWidth() / WND_W;
	const Real sy = TheDisplay->getHeight() / WND_H;
	s_wndBox[ master ] = wndBoxFromScreen( master, sx, sy );
	captureTree( master->winGetChild(), sx, sy, s_wndBox );
}

void apply( GameWindow *master )
{
	if( !master || !isEnabled() || !TheDisplay )
		return;
	if( master != s_master || s_wndBox.empty() )
		capture( master );
	s_skin = localHudSkin();

	const MobileSafeInsets safe = getMobileSafeInsets( TheDisplay->getWidth(), TheDisplay->getHeight() );
	const Real W = (Real)TheDisplay->getWidth() - safe.left - safe.right;
	const Real H = (Real)TheDisplay->getHeight() - safe.top - safe.bottom;
	const Real s = (Real)TheDisplay->getHeight() / WND_H; // retain control sizes
	const Real gap = std::max( 2.0f, std::floor( 4.0f * s ) );

	// ControlBarScheme::init() has just put these at the rectangles of the faction
	// scheme INI, which can differ from the WND ones (the general button is 80x31 to
	// fit its image, 57x42 in the WND): take their stock geometry from there
	const char *schemePlaced[] = {
		"ControlBar.wnd:PopupCommunicator",
		"ControlBar.wnd:ExpBarForeground",
		"ControlBar.wnd:ButtonIdleWorker",
		"ControlBar.wnd:ButtonOptions",
		"ControlBar.wnd:ButtonPlaceBeacon",
		"ControlBar.wnd:MoneyDisplay",
		"ControlBar.wnd:PowerWindow",
		"ControlBar.wnd:ButtonGeneral",
		"ControlBar.wnd:WinUAttack",
	};
	for( size_t i = 0; i < sizeof( schemePlaced ) / sizeof( schemePlaced[ 0 ] ); ++i )
	{
		if( GameWindow *win = findWindow( schemePlaced[ i ] ) )
			s_wndBox[ win ] = wndBoxFromScreen( win, (Real)TheDisplay->getWidth() / WND_W, (Real)TheDisplay->getHeight() / WND_H );
	}

	BoxMap target;

	// --- default: every window keeps the stock layout shape, uniformly scaled and
	//     anchored to the bottom corner of its block
	Real rightTop = H;
	for( BoxMap::iterator it = s_wndBox.begin(); it != s_wndBox.end(); ++it )
	{
		const Box &b = it->second;
		Box t;
		if( b.w < WND_W * 0.5f && centerX( b ) < WND_LEFT_BLOCK_END )
		{
			Box l = { b.x * s, H - ( WND_H - b.y ) * s, b.w * s, b.h * s };
			t = l;
		}
		else if( b.w < WND_W * 0.5f && centerX( b ) >= WND_RIGHT_BLOCK_START )
		{
			Box r = { W - ( WND_W - b.x ) * s, H - ( WND_H - b.y ) * s, b.w * s, b.h * s };
			t = r;
			if( !BitIsSet( it->first->winGetStatus(), WIN_STATUS_HIDDEN ) )
				rightTop = std::min( rightTop, t.y );
		}
		else
		{
			Box u = { b.x * W / WND_W, b.y * H / WND_H, b.w * W / WND_W, b.h * H / WND_H };
			t = u;
		}
		target[ it->first ] = t;
	}

	// the markers anchor the scheme art and the build tooltip: keep them where they were
	const char *markers[] = { "ControlBar.wnd:BackgroundMarker", "ControlBar.wnd:ForegroundMarker", "ControlBar.wnd:OnTopDraw" };
	for( size_t i = 0; i < sizeof( markers ) / sizeof( markers[ 0 ] ); ++i )
	{
		if( GameWindow *win = findWindow( markers[ i ] ) )
		{
			const Box &b = s_wndBox[ win ];
			Box u = { b.x * W / WND_W, b.y * H / WND_H, b.w * W / WND_W, b.h * H / WND_H };
			target[ win ] = u;
		}
	}

	// --- the three unnamed input blockers (left, centre, right) become the panels
	//     behind the blocks
	const char *namedBlockers[] = {
		"ControlBar.wnd:CenterBackground",
		"ControlBar.wnd:GeneralsExp",
		"ControlBar.wnd:ExpBarForeground",
		"ControlBar.wnd:RightHUD",
		"ControlBar.wnd:PowerWindow",
	};
	GameWindow *leftBlocker = nullptr;
	GameWindow *centreBlocker = nullptr;
	GameWindow *rightBlocker = nullptr;
	for( BoxMap::iterator it = s_wndBox.begin(); it != s_wndBox.end(); ++it )
	{
		GameWindow *win = it->first;
		if( win->winGetParent() != master || win->winGetInputFunc() != GameWinBlockInput )
			continue;
		Bool named = FALSE;
		for( size_t i = 0; i < sizeof( namedBlockers ) / sizeof( namedBlockers[ 0 ] ) && !named; ++i )
			named = isWindow( win, namedBlockers[ i ] );
		if( named )
			continue;
		if( it->second.w >= WND_W * 0.5f )
			centreBlocker = win;
		else if( centerX( it->second ) < WND_LEFT_BLOCK_END )
			leftBlocker = win;
		else
			rightBlocker = win;
	}

	// --- command column on the right edge, above the unit info block; utility
	//     buttons are placed beside the radar below
	GameWindow *smallButtons[] = {
		findWindow( "ControlBar.wnd:ButtonOptions" ),
		findWindow( "ControlBar.wnd:ButtonIdleWorker" ),
		findWindow( "ControlBar.wnd:ButtonPlaceBeacon" ),
		findWindow( "ControlBar.wnd:PopupCommunicator" ),
	};
	const Int numSmall = sizeof( smallButtons ) / sizeof( smallButtons[ 0 ] );

	std::vector<GameWindow *> commands;
	for( Int i = 1; i <= MAX_COMMANDS_PER_SET; ++i )
	{
		char name[ 64 ];
		snprintf( name, sizeof( name ), "ControlBar.wnd:ButtonCommand%02d", i );
		if( GameWindow *win = findWindow( name ) )
			commands.push_back( win );
	}
	const Int rows = std::max( 1, (Int)( commands.size() + 1 ) / 2 );

	const Box smallB = wndBoxOf( smallButtons[ 0 ], 31.0f, 23.0f );
	const Box cmdB = commands.empty() ? wndBoxOf( nullptr, 51.0f, 45.0f ) : s_wndBox[ commands[ 0 ] ];
	const Real smallW = smallB.w * s * 1.75f, smallH = smallB.h * s * 1.75f;

	const Real panelTop = gap;
	const Real panelBottom = rightTop - gap;
	const Real stripH = 0.0f;

	// buttons as large as the free height allows, keeping their WND aspect
	Real bh = ( panelBottom - panelTop - stripH - ( rows + 1 ) * gap ) / rows;
	bh = std::min( bh, cmdB.h * s * 1.25f );
	const Real colH = rows * bh + ( rows + 1 ) * gap;
	// GeneralsX @feature Codex 02/11/2026 Match the information panel's left
	// edge, keeping the command panel's right edge clear of the camera cutout.
	const Real panelX = rightBlocker ? target[rightBlocker].x : W - gap - ( 2.0f * bh * cmdB.w / cmdB.h + 3.0f * gap );
	Real panelRight = W - gap;
	const MobileCutouts commandCutouts = getMobileCutouts( TheDisplay->getWidth(), TheDisplay->getHeight() );
	for( Int i = 0; i < commandCutouts.count; ++i )
	{
		const MobileCutoutRect &r = commandCutouts.rects[i];
		if( r.left > TheDisplay->getWidth() / 2 &&
		    panelTop + safe.top < r.bottom && panelTop + colH + safe.top > r.top )
			panelRight = std::min( panelRight, (Real)r.left - safe.left );
	}
	const Real panelW = std::max( 3.0f * gap + 2.0f, panelRight - panelX );
	const Real colW = panelW;
	const Real bw = ( colW - 3.0f * gap ) / 2.0f;
	const Box panel = { panelX, panelTop, panelW, stripH + colH };
	const Box column = { panelX + ( panelW - colW ) * 0.5f, panelTop + stripH, colW, colH };


	// the stock grid is 2 rows x 7 columns with odd buttons on top; transposed it
	// becomes 7 rows x 2 columns, so each top/bottom pair becomes a left/right pair
	for( size_t i = 0; i < commands.size(); ++i )
	{
		const Int col = (Int)i % 2;
		const Int row = (Int)i / 2;
		Box t = { column.x + gap + col * ( bw + gap ), column.y + gap + row * ( bh + gap ), bw, bh };
		target[ commands[ i ] ] = t;
	}

	if( GameWindow *win = findWindow( "ControlBar.wnd:CenterBackground" ) )
		target[ win ] = column;
	if( GameWindow *win = findWindow( "ControlBar.wnd:CommandWindow" ) )
		target[ win ] = column;

	const char *contextPanels[] = {
		"ControlBar.wnd:UnderConstructionWindow",
		"ControlBar.wnd:OCLTimerWindow",
		"ControlBar.wnd:BeaconWindow",
		"ControlBar.wnd:ObserverPlayerInfoWindow",
		"ControlBar.wnd:ObserverPlayerListWindow",
	};
	for( size_t i = 0; i < sizeof( contextPanels ) / sizeof( contextPanels[ 0 ] ); ++i )
	{
		if( GameWindow *win = findWindow( contextPanels[ i ] ) )
		{
			target[ win ] = column;
			stackChildren( win, column, s, gap, target );
		}
	}

	if( centreBlocker )
		target[ centreBlocker ] = panel;

	// the general's power shortcuts stand just left of the column (applySpecialPowerShortcut)
	s_shortcutRight = panelX - gap;
	s_shortcutBottom = panel.y + panel.h;
	s_haveShortcutAnchor = TRUE;

	// --- money above the radar, the power bar standing up to the right of it
	GameWindow *leftHUD = findWindow( "ControlBar.wnd:LeftHUD" );
	GameWindow *money = findWindow( "ControlBar.wnd:MoneyDisplay" );
	GameWindow *power = findWindow( "ControlBar.wnd:PowerWindow" );
	GameWindow *underAttack = findWindow( "ControlBar.wnd:WinUAttack" );
	s_useUsaLeftHud = leftBlocker && leftHUD && s_skin == &HUD_SKINS[0] &&
		TheFileSystem && TheFileSystem->doesFileExist(TGA_DIR_PATH USA_LEFT_HUD_TEXTURE);
	if (s_useUsaLeftHud)
	{
		const Box leftPanel = { 0.0f, H - USA_LEFT_HUD_ART.h * s, USA_LEFT_HUD_ART.w * s, USA_LEFT_HUD_ART.h * s };
		const auto placeInArtwork = [&](GameWindow *window, const Box &art) {
			if (window)
				target[window] = { leftPanel.x + art.x * s, leftPanel.y + (art.y - USA_LEFT_HUD_ART.y) * s,
					art.w * s, art.h * s };
		};
		target[leftBlocker] = leftPanel;
		placeInArtwork(leftHUD, { 8, 102, 166, 145 });
		placeInArtwork(money, { 39, 64, 102, 17 });
		placeInArtwork(underAttack, USA_ATTACK_LAMP_ART);
		// GeneralsX @tweak Codex 12/12/2026 Set the meter between the new gauge caps
		// and reserve the full width of the adjacent dock for the utility buttons.
		placeInArtwork(power, { 231, 129, 5, 103 });
		for (Int i = 0; i < numSmall; ++i)
			placeInArtwork(smallButtons[i], { 184, 114.0f + i * 33.0f, 35, 32 });
		s_leftPanelRight = leftPanel.x + leftPanel.w;

		if (underAttack && underAttack->winGetDrawFunc() != drawUsaAttackLamp)
		{
			s_stockAttackLampDraw = underAttack->winGetDrawFunc();
			underAttack->winSetDrawFunc(drawUsaAttackLamp);
		}
		if (money && BitIsSet(money->winGetStyle(), GWS_STATIC_TEXT) && money->winGetDrawFunc() != drawUsaMoney)
		{
			s_stockMoneyDraw = money->winGetDrawFunc();
			money->winSetDrawFunc(drawUsaMoney);
		}
	}
	else if( leftBlocker && leftHUD )
	{
		Box &leftPanel = target[ leftBlocker ];
		Box &hud = target[ leftHUD ];
		const Bool footer = s_skin == &HUD_SKINS[2];
		const Real trayHeight = money ? std::max(target[money].h, underAttack ? target[underAttack].h : 0.0f) : 0.0f;
		if (footer && money)
		{
			// Reserve the GLA resource tray inside the base of the radar housing.
			const Real shift = trayHeight + 2.0f * gap;
			for (auto &entry : target)
			{
				for (GameWindow *window = entry.first; window && window != master; window = window->winGetParent())
				{
					if (window == leftHUD)
					{
						entry.second.y -= shift;
						break;
					}
				}
			}
			leftPanel.y -= shift;
			leftPanel.h += shift;
		}
		const Real hudRight = hud.x + hud.w;
		if( power )
		{
			const Real powerW = std::max( 4.0f, s_wndBox[ power ].h * s );
			const Real right = std::max( leftPanel.x + leftPanel.w, hudRight + 2.0f * gap + powerW );
			leftPanel.w = right - leftPanel.x;
			Box t = { hudRight + ( right - hudRight - powerW ) * 0.5f, hud.y, powerW, hud.h };
			target[ power ] = t;
		}
		if( money )
		{
			const Box &mb = s_wndBox[ money ];
			const Real moneyW = mb.w * s, moneyH = mb.h * s;
			const Real top = footer ? leftPanel.y + leftPanel.h - trayHeight - gap : leftPanel.y - trayHeight - gap;
			const Bool lampOnLeft = s_skin == &HUD_SKINS[1] || footer;
			const Real lampWidth = underAttack ? target[underAttack].w : 0.0f;
			const Real combined = moneyW + lampWidth + gap;
			const Real trayLeft = leftPanel.x + std::max(gap, (leftPanel.w - combined) * 0.5f);
			target[money] = { trayLeft + (lampOnLeft ? lampWidth + gap : 0.0f),
				top + (trayHeight - moneyH) * 0.5f, moneyW, moneyH };
			if (underAttack)
			{
				Box &lamp = target[underAttack];
				lamp.x = trayLeft + (lampOnLeft ? 0.0f : moneyW + gap);
				lamp.y = top + (trayHeight - lamp.h) * 0.5f;
			}
			if (!footer)
			{
				leftPanel.h += leftPanel.y - top + gap;
				leftPanel.y = top - gap;
			}
		}
		// GeneralsX @feature Codex 02/11/2026 Larger utility buttons in a
		// separate vertical column outside the radar panel. Keep its background
		// and input blocker unchanged; only the buttons themselves consume taps.
		const Real utilityX = leftPanel.x + leftPanel.w + gap;
		const Real utilityBottom = hud.y + hud.h;
		const Real utilityTop = utilityBottom - numSmall * smallH - ( numSmall - 1 ) * gap;
		for( Int i = 0; i < numSmall; ++i )
		{
			if( !smallButtons[i] )
				continue;
			Box t = { utilityX, utilityTop + i * ( smallH + gap ), smallW, smallH };
			target[smallButtons[i]] = t;
		}
		s_leftPanelRight = leftPanel.x + leftPanel.w;
	}
	s_gap = gap;

	s_panels.clear();
	s_panelWindows.clear();
	s_commandBlocker = centreBlocker;
	s_radarBlocker = leftBlocker;
	s_commandButtons = commands;
	GameWindow *blockers[] = { leftBlocker, centreBlocker, rightBlocker };
	for( size_t i = 0; i < sizeof( blockers ) / sizeof( blockers[ 0 ] ); ++i )
	{
		if( blockers[ i ] )
		{
			s_panels.push_back( target[ blockers[ i ] ] );
			s_panelWindows.push_back( blockers[ i ] );
		}
	}

	// the "lower the bar" toggle would push the full-screen master window off the
	// screen; the button becomes the cancel button instead (a red cross), bottom-left
	// of the unit info block, shown only while there is something to cancel (update())
	if( GameWindow *win = findWindow( "ControlBar.wnd:ButtonLarge" ) )
	{
		const Real infoLeft = rightBlocker ? target[ rightBlocker ].x : W - ( WND_W - WND_RIGHT_BLOCK_START ) * s;
		const Real side = bh * 1.5f;
		Box t = { infoLeft - gap - side, H - gap - side, side, side };
		target[ win ] = t;
		win->winSetDrawFunc( drawCancelButton );
		win->winSetTooltipFunc( nullptr );   // the "lower the bar" tooltip no longer applies
		win->winHide( TRUE );
		s_cancelButton = win;

		// the selection box button (the unused stock ButtonMedium), right above the
		// cancel button; the touch layer drives it (boxButtonContains / setBoxSelect*),
		// so it never sees clicks itself
		if( GameWindow *box = findWindow( "ControlBar.wnd:ButtonMedium" ) )
		{
			Box b = { t.x, t.y - gap - side, side, side };
			target[ box ] = b;
			box->winSetDrawFunc( drawBoxButton );
			box->winSetTooltipFunc( nullptr );
			box->winHide( FALSE );
			s_boxButton = box;
		}
	}

	// GeneralsX @tweak Codex 12/12/2026 Fill the safe height with the promotions
	// window, keeping its aspect ratio where the available width allows.
	if( GameWindow *exp = TheWindowManager->winGetWindowFromId( nullptr, TheNameKeyGenerator->nameToKey( "GeneralsExpPoints.wnd:GenExpParent" ) ) )
	{
		if( exp != s_expWindow )
		{
			// first sight of this window: the scheme has sized it to its background
			// image, the children are still at their WND places
			s_expWindow = exp;
			s_expBox.clear();
			const Real sx = TheDisplay->getWidth() / WND_W;
			const Real sy = TheDisplay->getHeight() / WND_H;
			s_expBox[ exp ] = wndBoxFromScreen( exp, sx, sy );
			captureTree( exp->winGetChild(), sx, sy, s_expBox );
		}
		const Box &eb = s_expBox[ exp ];
		const Real sy = H / eb.h;
		const Real sx = std::min(sy, W / eb.w);
		const Real ew = eb.w * sx;
		const Real ex = safe.left + (W - ew) * 0.5f, ey = safe.top;
		BoxMap expTarget;
		for( BoxMap::iterator it = s_expBox.begin(); it != s_expBox.end(); ++it )
		{
			const Box &b = it->second;
			Box t = { ex + ( b.x - eb.x ) * sx, ey + ( b.y - eb.y ) * sy, b.w * sx, b.h * sy };
			expTarget[ it->first ] = t;
		}
		exp->winSetPosition( toInt( ex ), toInt( ey ) );
		exp->winSetSize( toInt( ew ), toInt( H ) );
		placeChildren( exp, expTarget[ exp ], expTarget );
		fitPromotionText(expTarget, sx);
	}

	// --- apply: the master window covers the whole screen so every block is inside
	//     it for hit testing; it is SEE_THRU and lets world clicks through
	for( BoxMap::iterator it = target.begin(); it != target.end(); ++it )
	{
		it->second.x += safe.left;
		it->second.y += safe.top;
	}
	for( size_t i = 0; i < s_panels.size(); ++i )
	{
		s_panels[i].x += safe.left;
		s_panels[i].y += safe.top;
	}
	s_shortcutRight += safe.left;
	s_shortcutBottom += safe.top;
	s_leftPanelRight += safe.left;

	// GeneralsX @bugfix Codex 02/11/2026 Avoid only the camera's actual bounds.
	// Move each intersecting panel and all its controls together, preserving
	// hit regions and the corner spacing of panels that do not intersect it.
	const Int screenW = TheDisplay->getWidth(), screenH = TheDisplay->getHeight();
	const MobileCutouts cutouts = getMobileCutouts( screenW, screenH );
	for( size_t p = 0; p < s_panels.size(); ++p )
	{
		Box &panelBox = s_panels[p];
		for( Int c = 0; c < cutouts.count; ++c )
		{
			const MobileCutoutRect &r = cutouts.rects[c];
			if( panelBox.x >= r.right || panelBox.x + panelBox.w <= r.left ||
			    panelBox.y >= r.bottom || panelBox.y + panelBox.h <= r.top )
				continue;
			Real dx = 0, dy = 0;
			if( r.left + r.right < screenW / 2 )
				dx = r.right - panelBox.x;
			else if( r.left + r.right > screenW * 3 / 2 )
				dx = r.left - ( panelBox.x + panelBox.w );
			else if( r.top + r.bottom < screenH )
				dy = r.bottom - panelBox.y;
			else
				dy = r.top - ( panelBox.y + panelBox.h );

			// Record anchors before moving the rectangles they refer to.
			if( centreBlocker && target[centreBlocker].x == panelBox.x && target[centreBlocker].y == panelBox.y )
			{
				s_shortcutRight += dx;
				s_shortcutBottom += dy;
			}
			if( leftBlocker && target[leftBlocker].x == panelBox.x && target[leftBlocker].y == panelBox.y )
				s_leftPanelRight += dx;
			for( BoxMap::iterator it = target.begin(); it != target.end(); ++it )
			{
				Box &b = it->second;
				if( b.x >= panelBox.x - 0.5f && b.y >= panelBox.y - 0.5f &&
				    b.x + b.w <= panelBox.x + panelBox.w + 0.5f &&
				    b.y + b.h <= panelBox.y + panelBox.h + 0.5f )
				{
					b.x += dx;
					b.y += dy;
				}
			}
			panelBox.x += dx;
			panelBox.y += dy;
		}
	}
	// GeneralsX @feature Codex 02/11/2026 Keep command roots in screen space:
	// their own horizontal entry must not inherit the master's vertical slide.
	s_commandRoots.clear();
	if( centreBlocker )
	{
		const Box &bounds = target[centreBlocker];
		BoxMap members;
		for( BoxMap::iterator it = target.begin(); it != target.end(); ++it )
		{
			const Box &b = it->second;
			if( it->first != master && b.x >= bounds.x - 0.5f && b.y >= bounds.y - 0.5f &&
			    b.x + b.w <= bounds.x + bounds.w + 0.5f && b.y + b.h <= bounds.y + bounds.h + 0.5f )
				members[it->first] = b;
		}
		for( BoxMap::iterator it = members.begin(); it != members.end(); ++it )
			if( members.find( it->first->winGetParent() ) == members.end() )
				s_commandRoots[it->first] = it->second;
	}
	Box masterBox = { 0.0f, 0.0f, (Real)TheDisplay->getWidth(), (Real)TheDisplay->getHeight() };
	master->winSetPosition( 0, 0 );
	master->winSetSize( TheDisplay->getWidth(), TheDisplay->getHeight() );
	placeChildren( master, masterBox, target );
	if( TheControlBar )
		TheControlBar->setDefaultControlBarPosition( 0, 0 );
}

void applySpecialPowerShortcut( GameWindow *parent )
{
	if( !parent || !isEnabled() || !TheDisplay || !s_haveShortcutAnchor )
		return;

	// the bar is a separate layout (GenPowersShortcutBar*.wnd) on the right screen
	// edge; keep its shape, scale it uniformly and hang it next to the column
	const Real W = (Real)TheDisplay->getWidth();
	const Real H = (Real)TheDisplay->getHeight();
	const Real sx = W / WND_W;
	const Real sy = H / WND_H;
	const Real s = H / WND_H;

	BoxMap wndBox;
	wndBox[ parent ] = wndBoxFromScreen( parent, sx, sy );
	captureTree( parent->winGetChild(), sx, sy, wndBox );

	const Box &pb = wndBox[ parent ];
	const Real anchorX = pb.x + pb.w;
	const Real anchorY = pb.y + pb.h;
	BoxMap target;
	for( BoxMap::iterator it = wndBox.begin(); it != wndBox.end(); ++it )
	{
		const Box &b = it->second;
		Box t = { s_shortcutRight - ( anchorX - b.x ) * s, s_shortcutBottom - ( anchorY - b.y ) * s, b.w * s, b.h * s };
		target[ it->first ] = t;
	}

	const Box &pt = target[ parent ];
	parent->winSetPosition( toInt( pt.x ), toInt( pt.y ) );
	parent->winSetSize( toInt( pt.w ), toInt( pt.h ) );
	placeChildren( parent, pt, target );
	s_shortcutLeft = pt.x;
}

// GeneralsX @bugfix Codex 03/11/2026 Selection updates during loading must
// not consume the one-time HUD entry, including when starting another match.
void resetCommandEntry()
{
	s_entryShortcut = nullptr;
	s_entryFollowsMaster = FALSE;
	s_commandEntryRequested = FALSE;
	s_commandEntryStarted = FALSE;
	s_commandEntryFinished = FALSE;
}

void prepareCommandEntry( Bool animated )
{
	if( !isEnabled() || s_commandEntryRequested )
		return;
	s_commandEntryRequested = TRUE;
	s_commandEntryStarted = !animated;
	s_commandEntryFinished = !animated;
}

void beginCommandEntry( GameWindow *shortcut, Bool animated )
{
	if( !isEnabled() || !s_commandEntryRequested || s_commandEntryStarted )
		return;
	s_commandEntryStarted = TRUE;
	s_entryShortcut = shortcut;
	if( shortcut )
	{
		Int x, y;
		shortcut->winGetPosition( &x, &y );
		s_entryShortcutRestX = (Real)x;
	}
	s_commandEntryFinished = !animated || !shortcut;
}

// GeneralsX @bugfix Codex 04/11/2026 A player without shortcut powers still
// needs command-panel entry. Follow the HUD slide when no shortcut started.
void beginCommandEntryWithoutShortcut( Int restY, Bool animated )
{
	if( !isEnabled() || !s_commandEntryRequested || s_commandEntryStarted )
		return;
	s_commandEntryStarted = TRUE;
	s_commandEntryFinished = !animated;
	s_entryFollowsMaster = animated;
	s_entryMasterRestY = restY;
}

void placeBuildTooltip( GameWindow *tooltip, GameWindow *anchor )
{
	if( !tooltip || !anchor || !isEnabled() || !TheDisplay || !s_haveShortcutAnchor )
		return;

	Int w, h, ax, ay, aw, ah;
	tooltip->winGetSize( &w, &h );
	anchor->winGetScreenPosition( &ax, &ay );
	anchor->winGetSize( &aw, &ah );

	const Int gap = toInt( s_gap );
	Int y = ay + ah / 2 - h / 2;
	y = std::max( gap, std::min( y, (Int)TheDisplay->getHeight() - gap - h ) );

	// a button of a separate layout (general's promotions, power shortcuts): beside
	// that whole window, so the tooltip never covers its other buttons
	GameWindow *top = anchor;
	while( top->winGetParent() )
		top = top->winGetParent();
	if( top != s_master )
	{
		Int tx, ty, tw, th;
		top->winGetScreenPosition( &tx, &ty );
		top->winGetSize( &tw, &th );
		Int x = tx - gap - w;
		if( x < gap )
			x = tx + tw + gap;
		tooltip->winSetPosition( x, y );
		return;
	}

	// beside the block the anchor belongs to: left of the column (and of the
	// shortcut bar hanging off it) or right of the radar panel
	Int x;
	if( ax + aw / 2 > TheDisplay->getWidth() / 2 )
	{
		const Real right = s_shortcutLeft >= 0.0f ? std::min( s_shortcutLeft, s_shortcutRight ) : s_shortcutRight;
		// never on top of the anchor itself (buttons of the info block sit left of the
		// column line): the finger would end up over the tooltip and it would flicker
		x = std::min( toInt( right ), ax ) - gap - w;
	}
	else
	{
		// GeneralsX @bugfix Codex 02/11/2026 Utility buttons sit outside the
		// radar panel. Keep the tooltip beyond its anchor as well, otherwise
		// it steals hover from the button and repeatedly opens and closes.
		x = std::max( toInt( s_leftPanelRight ), ax + aw ) + gap;
	}
	tooltip->winSetPosition( x, y );
}

Bool hasPendingAction()
{
	return TheInGameUI && ( TheInGameUI->getGUICommand() != nullptr
		|| TheInGameUI->getPendingPlaceSourceObjectID() != INVALID_ID
		|| TheInGameUI->isInAttackMoveToMode() );
}

void cancelPendingAction()
{
	if( !TheInGameUI )
		return;
	// what a right click does on PC (SelectionTranslator): cancel the pending action,
	// or deselect when there is none
	if( TheInGameUI->getGUICommand() )
	{
		TheInGameUI->setGUICommand( nullptr );
	}
	else if( TheInGameUI->getPendingPlaceSourceObjectID() != INVALID_ID )
	{
		TheInGameUI->placeBuildAvailable( nullptr, nullptr );
		TheInGameUI->setPreventLeftClickDeselectionInAlternateMouseModeForOneClick( FALSE );
	}
	else if( !TheInGameUI->isInAttackMoveToMode() )
	{
		TheInGameUI->deselectAllDrawables();
	}
	TheInGameUI->clearAttackMoveToMode();
}

void update()
{
	// Disabled actions remain visible so prerequisites can still be inspected.
	// Hidden buttons (including hidden ancestors) do not keep an empty panel up.
	s_commandPanelVisible = FALSE;
	for( size_t i = 0; i < s_commandButtons.size(); ++i )
	{
		Bool visible = TRUE;
		for( GameWindow *w = s_commandButtons[i]; w && w != s_master; w = w->winGetParent() )
			if( w != s_commandBlocker && w->winIsHidden() )
				visible = FALSE;
		if( visible )
		{
			s_commandPanelVisible = TRUE;
			break;
		}
	}
	if( s_commandBlocker && isEnabled() )
		s_commandBlocker->winHide( !s_commandPanelVisible );
	if( isEnabled() && s_master && TheDisplay )
	{
		// Sample the existing shortcut slide instead of running a second clock:
		// both panels now start together and travel at exactly the same speed.
		if( !s_commandEntryStarted )
			s_commandSlideX = (Real)TheDisplay->getWidth();
		else if( !s_commandEntryFinished && s_entryFollowsMaster )
		{
			Int mx, my;
			s_master->winGetPosition( &mx, &my );
			const Int remaining = std::max( 0, my - s_entryMasterRestY );
			// Both stock slides start one display width off-screen.
			s_commandSlideX = (Real)remaining;
			if( remaining == 0 )
				s_commandEntryFinished = TRUE;
		}
		else if( !s_commandEntryFinished && s_entryShortcut )
		{
			Int sx, sy;
			s_entryShortcut->winGetPosition( &sx, &sy );
			s_commandSlideX = std::max( 0.0f, (Real)sx - s_entryShortcutRestX );
			if( s_commandSlideX == 0.0f )
				s_commandEntryFinished = TRUE;
		}
		if( s_commandEntryFinished )
			s_commandSlideX = 0.0f;
		for( BoxMap::iterator it = s_commandRoots.begin(); it != s_commandRoots.end(); ++it )
		{
			// GeneralsX @bugfix Codex 02/11/2026 The empty panel has several
			// transparent sibling windows, not just its background blocker.
			// Collapse every subtree root so hit testing reaches the world;
			// preserve hidden/enabled flags owned by the selection context.
			const Int width = s_commandPanelVisible ? toInt( it->second.w ) : 0;
			const Int height = s_commandPanelVisible ? toInt( it->second.h ) : 0;
			Int currentWidth, currentHeight;
			it->first->winGetSize( &currentWidth, &currentHeight );
			if( width != currentWidth || height != currentHeight )
				it->first->winSetSize( width, height );
			Int px = 0, py = 0;
			if( GameWindow *parent = it->first->winGetParent() )
				parent->winGetScreenPosition( &px, &py );
			it->first->winSetPosition( toInt( it->second.x + s_commandSlideX ) - px, toInt( it->second.y ) - py );
		}
	}
	if( !s_cancelButton || !isEnabled() || !TheInGameUI )
		return;
	const Bool show = hasPendingAction() || TheInGameUI->getSelectCount() > 0;
	if( s_cancelButton->winIsHidden() == show )
		s_cancelButton->winHide( !show );
}

Bool boxButtonContains( Int x, Int y )
{
	if( !s_boxButton || !s_master || !isEnabled() || s_master->winIsHidden() || s_boxButton->winIsHidden() )
		return FALSE;
	Int bx, by, bw, bh;
	s_boxButton->winGetScreenPosition( &bx, &by );
	s_boxButton->winGetSize( &bw, &bh );
	return x >= bx && x < bx + bw && y >= by && y < by + bh;
}

void setBoxSelectLatched( Bool latched ) { s_boxLatched = latched; }
Bool isBoxSelectLatched() { return s_boxLatched; }
void setBoxSelectHeld( Bool held ) { s_boxHeld = held; }
void setBoxSelectActive( Bool active ) { s_boxActive = active; }
Bool isBoxSelectArmed() { return s_boxLatched || s_boxHeld; }

static void drawHudFrame(Image &image, Int sourceX, Int sourceY, Int sourceRight, Int x, Int y, Int w, Int h)
{
	const Int edge = std::min(std::max(3, Int(TheDisplay->getHeight()) / 100), std::min(w, h) / 3);
	if (edge < 1)
		return;
	const Int sx[] = { sourceX, sourceX + 16, sourceRight - 16, sourceRight };
	const Int sy[] = { sourceY, sourceY + 18, 240, 256 };
	const Int dx[] = { x, x + edge, x + w - edge, x + w };
	const Int dy[] = { y, y + edge, y + h - edge, y + h };
	for (Int row = 0; row < 3; ++row)
		for (Int col = 0; col < 3; ++col)
			drawHudSlice(image, sx[col], sy[row], sx[col + 1], sy[row + 1],
				dx[col], dy[row], dx[col + 1], dy[row + 1]);
}

void drawPanels()
{
	update();
	if( !s_master || s_panels.empty() || !TheDisplay )
		return;

	Int ox, oy;
	s_master->winGetScreenPosition( &ox, &oy );   // follows the show/hide slide animation

	const Color fill = GameMakeColor( 12, 16, 20, 170 );
	const Color border = GameMakeColor( 110, 130, 150, 200 );
	HudSliceImage slices;
	if (s_skin)
		slices.setFilename(s_skin->texture);
	for( size_t i = 0; i < s_panels.size(); ++i )
	{
		if( s_panelWindows[i] == s_commandBlocker && !s_commandPanelVisible )
			continue;
		const Box &p = s_panels[ i ];
		const Bool commandPanel = s_panelWindows[i] == s_commandBlocker;
		const Int x = commandPanel ? toInt( p.x + s_commandSlideX ) : ox + toInt( p.x );
		const Int y = commandPanel ? toInt( p.y ) : oy + toInt( p.y );
		const Int w = toInt( p.w ), h = toInt( p.h );
		if (!s_skin)
		{
			TheDisplay->drawFillRect(x, y, w, h, fill);
			TheDisplay->drawOpenRect(x, y, w, h, 1.0f, border);
			continue;
		}

		const Bool radar = s_panelWindows[i] == s_radarBlocker;
		if (radar && s_useUsaLeftHud)
		{
			HudSliceImage artwork;
			artwork.setFilename(USA_LEFT_HUD_TEXTURE);
			drawHudSlice(artwork, 0, toInt(USA_LEFT_HUD_ART.y), toInt(USA_LEFT_HUD_ART.w), 256,
				x, y, x + w, y + h);
			continue;
		}
		drawHudFrame(slices, radar ? 0 : 618, radar ? s_skin->radarTop : s_skin->panelTop,
			radar ? 180 : 799, x, y, w, h);
		if (radar)
		{
			const Int capHeight = std::max(4, toInt(s_gap * (s_skin == &HUD_SKINS[0] ? 1.5f : 2.5f)));
			const Int capTop = s_skin == &HUD_SKINS[0] ? 68 : (s_skin == &HUD_SKINS[1] ? 92 : 58);
			drawHudSlice(slices, 0, capTop, s_skin->radarTopRight.x, s_skin->radarTopRight.y,
				x, y - capHeight, x + w, y + toInt(s_gap));
		}
	}

	if (!s_skin)
		return;
	const char *dockedControls[] = {
		"ControlBar.wnd:ButtonOptions", "ControlBar.wnd:ButtonIdleWorker",
		"ControlBar.wnd:ButtonPlaceBeacon", "ControlBar.wnd:PopupCommunicator",
		"ControlBar.wnd:MoneyDisplay", "ControlBar.wnd:WinUAttack",
		"ControlBar.wnd:ButtonMedium", "ControlBar.wnd:ButtonLarge",
	};
	const Int rim = std::max(1, toInt(s_gap) / 2);
	// The USA artwork already frames the first six controls.
	for (size_t i = s_useUsaLeftHud ? 6 : 0; i < sizeof(dockedControls) / sizeof(dockedControls[0]); ++i)
	{
		GameWindow *win = findWindow(dockedControls[i]);
		if (!win || BitIsSet(win->winGetStatus(), WIN_STATUS_HIDDEN))
			continue;
		Int x, y, w, h;
		win->winGetScreenPosition(&x, &y);
		win->winGetSize(&w, &h);
		drawHudFrame(slices, 618, s_skin->panelTop, 799, x - rim, y - rim, w + 2 * rim, h + 2 * rim);
	}
}

}  // namespace ControlBarMobileLayout
