#include "PreRTS.h"

// GeneralsX @feature Codex 03/11/2026 Touch-accessible solo records in the main menu.
#include "GameClient/SoloAchievements.h"
#include "GameClient/Shell.h"
#include "GameClient/WindowLayout.h"
#include "GameClient/GameWindowTransitions.h"
#include "GameLogic/GameLogic.h"
#include "Common/BattleHonors.h"
#include "Common/SkirmishBattleHonors.h"
#include "Common/NameKeyGenerator.h"
#include "GameClient/ChallengeGenerals.h"
#include "GameClient/Display.h"
#include "GameClient/DisplayString.h"
#include "GameClient/GameText.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/Gadget.h"
#include "GameClient/GadgetListBox.h"
#include "GameClient/GadgetPushButton.h"
#include "GameClient/GadgetSlider.h"
#include "GameClient/GadgetStaticText.h"
#include "GameClient/KeyDefs.h"
#include "GameClient/MapUtil.h"
#include "GameClient/MobileSafeArea.h"
#include "GameNetwork/GameInfo.h"
#include "WWDownload/Registry.h"
#include <algorithm>

namespace SoloAchievements
{
namespace
{
GameWindow *s_button = nullptr;
GameWindow *s_dialog = nullptr;
GameWindow *s_content = nullptr;
Bool s_closing = FALSE;
Bool s_entryPending = FALSE;
Int s_entryDelay = 0;
GameWindow *s_list = nullptr;
GameWindow *s_close = nullptr;
GameWinDrawFunc s_buttonDraw = nullptr;
GameWinInputFunc s_listInput = nullptr;
Bool s_dragging = FALSE;
Int s_dragY = 0;
Int s_dragScroll = 0;

Int scaled( Real value )
{
	return std::max( 1, (Int)(value * TheDisplay->getHeight() / 600.0f) );
}

// GeneralsX @bugfix Codex 03/11/2026 Use the shell stack and the same FULLFADE
// lifecycle as skirmish, instead of a full-screen modal attached to MainMenu.
void closeDialog()
{
	if( !s_dialog || s_closing )
		return;
	s_closing = TRUE;
	TheShell->pop();
}

WindowMsgHandledType dialogSystem( GameWindow *, UnsignedInt msg, WindowMsgData data1, WindowMsgData data2 )
{
	if( msg == GWM_INPUT_FOCUS )
	{
		if( data1 )
			*(Bool *)data2 = TRUE;
		return MSG_HANDLED;
	}
	if( msg == GBM_SELECTED && (GameWindow *)data1 == s_close )
	{
		closeDialog();
		return MSG_HANDLED;
	}
	return MSG_IGNORED;
}

WindowMsgHandledType dialogInput( GameWindow *, UnsignedInt msg, WindowMsgData data1, WindowMsgData data2 )
{
	if( msg == GWM_CHAR && data1 == KEY_ESC )
	{
		if( BitIsSet( data2, KEY_STATE_UP ) )
			closeDialog();
		return MSG_HANDLED;
	}
	// Consume background pointer input instead of activating the shell map.
	return msg == GWM_CHAR ? MSG_IGNORED : MSG_HANDLED;
}

WindowMsgHandledType listInput( GameWindow *window, UnsignedInt msg, WindowMsgData data1, WindowMsgData data2 )
{
	ListboxData *list = (ListboxData *)window->winGetUserData();
	if( msg == GWM_CHAR && data1 == KEY_ESC )
		return dialogInput( window, msg, data1, data2 );
	if( msg == GWM_LEFT_DOWN )
	{
		s_dragging = TRUE;
		s_dragY = HILONGTOSHORT( data1 );
		s_dragScroll = list->displayPos;
		TheWindowManager->winCapture( window );
		return MSG_HANDLED;
	}
	if( (msg == GWM_LEFT_DRAG || msg == GWM_MOUSE_POS) && s_dragging )
	{
		const Int limit = std::max( 0, list->totalHeight - list->displayHeight + 3 );
		list->displayPos = std::max( 0, std::min( limit,
			s_dragScroll + s_dragY - (Int)HILONGTOSHORT(data1) ) );
		if( list->slider )
		{
			SliderData *slider = (SliderData *)list->slider->winGetUserData();
			TheWindowManager->winSendSystemMsg( list->slider, GSM_SET_SLIDER,
				slider->maxVal - list->displayPos, 0 );
		}
		return MSG_HANDLED;
	}
	if( msg == GWM_LEFT_UP && s_dragging )
	{
		s_dragging = FALSE;
		TheWindowManager->winRelease( window );
		return MSG_HANDLED;
	}
	return s_listInput ? s_listInput( window, msg, data1, data2 ) : MSG_IGNORED;
}

// GeneralsX @bugfix Codex 03/11/2026 Keep the existing scrollbar hit regions
// and slider behavior, but make its track, arrows and thumb visible on the dark panel.
void drawScrollPart( GameWindow *window, WinInstanceData *data )
{
	Int x, y, w, h;
	window->winGetScreenPosition( &x, &y );
	window->winGetSize( &w, &h );
	ListboxData *list = (ListboxData *)s_list->winGetUserData();
	const Bool track = window == list->slider;
	const Bool active = BitIsSet( data->getState(), WIN_STATE_HILITED | WIN_STATE_SELECTED );
	const Color fill = track ? GameMakeColor(12,16,36,255) :
		(active ? GameMakeColor(175,190,235,255) : GameMakeColor(105,125,185,255));
	TheDisplay->drawFillRect( x, y, w, h, fill );
	TheDisplay->drawOpenRect( x, y, w, h, 1.0f, GameMakeColor(70,85,160,255) );
	if( window == list->upButton || window == list->downButton )
	{
		const Int direction = window == list->upButton ? -1 : 1;
		const Int cx = x+w/2, cy = y+h/2;
		const Color arrow = GameMakeColor(235,240,255,255);
		TheDisplay->drawLine( cx-w/4, cy-direction*h/8, cx, cy+direction*h/8, 2.0f, arrow );
		TheDisplay->drawLine( cx, cy+direction*h/8, cx+w/4, cy-direction*h/8, 2.0f, arrow );
	}
}

void drawTrophy( GameWindow *window, WinInstanceData *data )
{
	if( s_buttonDraw )
		s_buttonDraw( window, data );
	Int x, y, w, h;
	window->winGetScreenPosition( &x, &y );
	window->winGetSize( &w, &h );
	if( BitIsSet( data->getState(), WIN_STATE_SELECTED ) )
	{
		x += scaled(1);
		y += scaled(1);
	}
	const Color gold = BitIsSet( data->getState(), WIN_STATE_HILITED ) ?
		GameMakeColor(255,230,115,255) : GameMakeColor(245,199,62,255);
	const Int cx = x + w/2;
	const Int top = y + h/5;
	const Int bowlH = h/3;
	// Solid cup, two handles, stem and base; no font glyph or extra texture required.
	for( Int i = 0; i < bowlH; ++i )
	{
		const Int half = w/5 - i*w/(12*std::max(1,bowlH));
		TheDisplay->drawFillRect( cx - half, top + i, 2*half, 1, gold );
	}
	TheDisplay->drawOpenRect( cx - w/3, top + h/20, w/5, h/5, 2.0f, gold );
	TheDisplay->drawOpenRect( cx + w/7, top + h/20, w/5, h/5, 2.0f, gold );
	TheDisplay->drawFillRect( cx - w/25, top + bowlH, std::max(2,w/12), h/7, gold );
	TheDisplay->drawFillRect( cx - w/5, y + h*3/4, w*2/5, std::max(2,h/12), gold );
}

GameWindow *label( GameWindow *parent, const UnicodeString &text, Int x, Int y, Int w, Int h, GameFont *font )
{
	WinInstanceData data;
	data.m_style = GWS_STATIC_TEXT;
	data.m_textLabelString = "Achievements";
	TextData td = {};
	td.centeredVertically = TRUE;
	GameWindow *window = TheWindowManager->gogoGadgetStaticText( parent,
		WIN_STATUS_ENABLED | WIN_STATUS_NO_INPUT, x, y, w, h, &data, &td, font, TRUE );
	if( window )
	{
		window->winSetEnabledColor( 0, GameMakeColor(0,0,0,0) );
		window->winSetEnabledBorderColor( 0, GameMakeColor(0,0,0,0) );
		window->winSetEnabledTextColors( GameMakeColor(255,255,255,255), GameMakeColor(0,0,0,255) );
		GadgetStaticTextSetText( window, text );
	}
	return window;
}

void addHonor( GameWindow *list, const Image *image, Bool enabled, Int honor, Int extra = 0 )
{
	const Int row = GadgetListBoxGetNumEntries( list );
	const Int iconH = scaled( 76 );
	const Int iconW = iconH * MAX_BATTLE_HONOR_IMAGE_WIDTH / MAX_BATTLE_HONOR_IMAGE_HEIGHT;
	GadgetListBoxAddEntryImage( list, image, row, 0, iconH, iconW, TRUE,
		enabled ? GameMakeColor(255,255,255,255) : GameMakeColor(80,80,80,255) );
	UnicodeString description = GetBattleHonorDescription( honor | (enabled ? 0 : BATTLE_HONOR_NOT_GAINED), extra );
	if( enabled && honor != BATTLE_HONOR_OFFICERSCLUB )
	{
		const UnicodeString requirement = GetBattleHonorDescription( honor | BATTLE_HONOR_NOT_GAINED, extra );
		if( requirement != description )
		{
			description.concat( L"\n" );
			description.concat( requirement );
		}
	}
	GadgetListBoxAddEntryText( list, description, GameMakeColor(235,235,235,255), row, 1, TRUE );
	// A separate spacer keeps wrapped descriptions and adjacent medals apart.
	GadgetListBoxAddEntryImage( list, nullptr, row + 1, 0, scaled(12), 1, TRUE );
}

void populateHonors( GameWindow *list )
{
	SkirmishBattleHonors stats;
	const Int honors = stats.getHonors();
	// FIRST ROW OF HONORS


	// TEST FOR CHINA CAMPAIGN HONOR (GOLD, SILVER, BRONZE or GREYED OUT)
	if (stats.getCHINACampaignComplete(DIFFICULTY_HARD))
	{
		addHonor(list, TheMappedImageCollection->findImageByName("ChinaCampaign_G"), TRUE,
			BATTLE_HONOR_CAMPAIGN_CHINA);
	}
	else if (stats.getCHINACampaignComplete(DIFFICULTY_NORMAL))
	{
		addHonor(list, TheMappedImageCollection->findImageByName("ChinaCampaign_S"), TRUE,
			BATTLE_HONOR_CAMPAIGN_CHINA);
	}
	else if (stats.getCHINACampaignComplete(DIFFICULTY_EASY))
	{
		addHonor(list, TheMappedImageCollection->findImageByName("ChinaCampaign_B"), TRUE,
			BATTLE_HONOR_CAMPAIGN_CHINA);
	}
	else
	{
		addHonor(list, TheMappedImageCollection->findImageByName("ChinaCampaign_B"), (honors & BATTLE_HONOR_CAMPAIGN_CHINA),
			BATTLE_HONOR_CAMPAIGN_CHINA);
	}

	// TEST FOR GLA CAMPAIGN HONOR (GOLD, SILVER, BRONZE or GREYED OUT)
	if (stats.getGLACampaignComplete(DIFFICULTY_HARD))
	{
		addHonor(list, TheMappedImageCollection->findImageByName("GLACampaign_G"), TRUE,
			BATTLE_HONOR_CAMPAIGN_GLA);
	}
	else if (stats.getGLACampaignComplete(DIFFICULTY_NORMAL))
	{
		addHonor(list, TheMappedImageCollection->findImageByName("GLACampaign_S"), TRUE,
			BATTLE_HONOR_CAMPAIGN_GLA);
	}
	else if (stats.getGLACampaignComplete(DIFFICULTY_EASY))
	{
		addHonor(list, TheMappedImageCollection->findImageByName("GLACampaign_B"), TRUE,
			BATTLE_HONOR_CAMPAIGN_GLA);
	}
	else
	{
		addHonor(list, TheMappedImageCollection->findImageByName("GLACampaign_B"), (honors & BATTLE_HONOR_CAMPAIGN_GLA),
			BATTLE_HONOR_CAMPAIGN_GLA);
	}

	// TEST FOR GLA CAMPAIGN HONOR (GOLD, SILVER, BRONZE or GREYED OUT)
	if (stats.getUSACampaignComplete(DIFFICULTY_HARD))
	{
		addHonor(list, TheMappedImageCollection->findImageByName("USACampaign_G"), TRUE,
			BATTLE_HONOR_CAMPAIGN_USA);
	}
	else if (stats.getUSACampaignComplete(DIFFICULTY_NORMAL))
	{
		addHonor(list, TheMappedImageCollection->findImageByName("USACampaign_S"), TRUE,
			BATTLE_HONOR_CAMPAIGN_USA);
	}
	else if (stats.getUSACampaignComplete(DIFFICULTY_EASY))
	{
		addHonor(list, TheMappedImageCollection->findImageByName("USACampaign_B"), TRUE,
			BATTLE_HONOR_CAMPAIGN_USA);
	}
	else
	{
		addHonor(list, TheMappedImageCollection->findImageByName("USACampaign_B"), (honors & BATTLE_HONOR_CAMPAIGN_USA),
			BATTLE_HONOR_CAMPAIGN_USA);
	}

	// TEST FOR GENERALS CHALLENGE HONOR (GOLD, SILVER, BRONZE or GREYED OUT)
	Bool completedOnHard		= FALSE;
	Bool completedOnNormal	= FALSE;
	Bool completedOnEasy		= FALSE;
	for (int i = 0; i < MAX_GLOBAL_GENERAL_TYPES; ++i)
	{
		if (stats.getChallengeCampaignComplete(i, DIFFICULTY_HARD))
			completedOnHard = TRUE;

		if (stats.getChallengeCampaignComplete(i, DIFFICULTY_NORMAL))
			completedOnNormal = TRUE;

		if (stats.getChallengeCampaignComplete(i, DIFFICULTY_EASY))
			completedOnEasy = TRUE;
	}

	if (completedOnHard)
	{
		addHonor(list, TheMappedImageCollection->findImageByName("Challenge_Gold"), TRUE,
			BATTLE_HONOR_CHALLENGE_MODE);
	}
	else if (completedOnNormal)
	{
		addHonor(list, TheMappedImageCollection->findImageByName("Challenge_Silver"), TRUE,
			BATTLE_HONOR_CHALLENGE_MODE);
	}
	else if (completedOnEasy)
	{
		addHonor(list, TheMappedImageCollection->findImageByName("Challenge_Bronz"), TRUE,
			BATTLE_HONOR_CHALLENGE_MODE);
	}
	else
	{
		addHonor(list, TheMappedImageCollection->findImageByName("Challenge_Bronz"), FALSE,
			BATTLE_HONOR_CHALLENGE_MODE);
	}

	// TEST FOR AIR WING HONOR
	addHonor(list, TheMappedImageCollection->findImageByName("HonorAirWing"), (honors & BATTLE_HONOR_AIR_WING),
		BATTLE_HONOR_AIR_WING);

	// TEST FOR BATTLE TANK HONOR
	addHonor(list, TheMappedImageCollection->findImageByName("HonorBattleTank"), (honors & BATTLE_HONOR_BATTLE_TANK),
		BATTLE_HONOR_BATTLE_TANK);


	// NEXT ROW OF HONORS


	// TEST FOR ENDURANCE HONOR (GOLD, SILVER, BRONZE or GREYED OUT)
	MapCache::const_iterator it;
	Bool missingEasy = FALSE;
	Bool missingMedium = FALSE;
	Bool missingBrutal = FALSE;
	for (it = TheMapCache->begin(); it != TheMapCache->end(); ++it)
	{
		if (!it->second.m_isOfficial || !it->second.m_isMultiplayer)
			continue;

		Bool easy = TRUE;
		Bool med = TRUE;
		Bool hard = TRUE;
		if (stats.getEnduranceMedal(it->first, SLOT_EASY_AI) == 0)
			easy = FALSE;
		if (stats.getEnduranceMedal(it->first, SLOT_MED_AI) == 0)
			med = FALSE;
		if (stats.getEnduranceMedal(it->first, SLOT_BRUTAL_AI) == 0)
			hard = FALSE;

		if (!easy && !med && !hard)
			missingEasy = TRUE;

		if (!med && !hard)
			missingMedium = TRUE;

		if (!hard)
			missingBrutal = TRUE;
	}
	if (!missingBrutal)
	{
		addHonor(list, TheMappedImageCollection->findImageByName("Endurance_G"), TRUE,
			BATTLE_HONOR_ENDURANCE);
	}
	else if (!missingMedium)
	{
		addHonor(list, TheMappedImageCollection->findImageByName("Endurance_S"), TRUE,
			BATTLE_HONOR_ENDURANCE);
	}
	else if (!missingEasy)
	{
		addHonor(list, TheMappedImageCollection->findImageByName("Endurance_B"), TRUE,
			BATTLE_HONOR_ENDURANCE);
	}
	else
	{
		addHonor(list, TheMappedImageCollection->findImageByName("Endurance_B"), FALSE,
			BATTLE_HONOR_ENDURANCE);
	}

	// TEST FOR APOCALYPSE HONOR
	addHonor(list, TheMappedImageCollection->findImageByName("Apocalypse"), (honors & BATTLE_HONOR_APOCALYPSE),
		BATTLE_HONOR_APOCALYPSE);

	// TEST FOR BLITZ HONOR
	if (honors & BATTLE_HONOR_BLITZ5)
	{
		addHonor(list, TheMappedImageCollection->findImageByName("HonorBlitz5"), TRUE,
			BATTLE_HONOR_BLITZ5);
	}
	else if (honors & BATTLE_HONOR_BLITZ10)
	{
		addHonor(list, TheMappedImageCollection->findImageByName("HonorBlitz10"), TRUE,
			BATTLE_HONOR_BLITZ10);
	}
	else
	{
		addHonor(list, TheMappedImageCollection->findImageByName("HonorBlitz10"), FALSE,
			BATTLE_HONOR_BLITZ10);
	}

	// TEST FOR STREAK HONOR
	Int streak = stats.getBestWinStreak();

	if (streak >= 1000)
	{
		addHonor(list, TheMappedImageCollection->findImageByName("HonorStreak_1000"), TRUE,
			BATTLE_HONOR_STREAK, streak);
	}
	else if (streak >= 500)
	{
		addHonor(list, TheMappedImageCollection->findImageByName("HonorStreak_500"), TRUE,
			BATTLE_HONOR_STREAK, streak);
	}
	else if (streak >= 100)
	{
		addHonor(list, TheMappedImageCollection->findImageByName("HonorStreak_100"), TRUE,
			BATTLE_HONOR_STREAK, streak);
	}
	else if (streak >= 25)
	{
		addHonor(list, TheMappedImageCollection->findImageByName("HonorStreak_G"), TRUE,
			BATTLE_HONOR_STREAK, streak);
	}
	else if (streak >= 10)
	{
		addHonor(list, TheMappedImageCollection->findImageByName("HonorStreak_S"), TRUE,
			BATTLE_HONOR_STREAK, streak);
	}
	else if (streak >= 3)
	{
		addHonor(list, TheMappedImageCollection->findImageByName("HonorStreak_B"), TRUE,
			BATTLE_HONOR_STREAK, streak);
	}
	else
	{
		addHonor(list, TheMappedImageCollection->findImageByName("HonorStreak_B"), FALSE,
			BATTLE_HONOR_STREAK, streak);
	}

	// TEST FOR DOMINATION HONOR
	Int totalWins = stats.getWins();

	if (totalWins >= 10000)
	{
		addHonor(list, TheMappedImageCollection->findImageByName("Domination_10000"), TRUE,
			BATTLE_HONOR_DOMINATION, totalWins);
	}
	else if (totalWins >= 1000)
	{
		addHonor(list, TheMappedImageCollection->findImageByName("Domination_1000"), TRUE,
			BATTLE_HONOR_DOMINATION, totalWins);
	}
	else if (totalWins >= 500)
	{
		addHonor(list, TheMappedImageCollection->findImageByName("Domination_500"), TRUE,
			BATTLE_HONOR_DOMINATION, totalWins);
	}
	else if (totalWins >= 100)
	{
		addHonor(list, TheMappedImageCollection->findImageByName("Domination_100"), TRUE,
			BATTLE_HONOR_DOMINATION, totalWins);
	}
	else
	{
		addHonor(list, TheMappedImageCollection->findImageByName("Domination_100"), FALSE,
			BATTLE_HONOR_DOMINATION, totalWins);
	}

	// TEST FOR ULTIMATE HONOR
	Bool perfect = TRUE;
	for (it = TheMapCache->begin(); it != TheMapCache->end(); ++it)
	{
		if (!it->second.m_isOfficial || !it->second.m_isMultiplayer)
			continue;

		Int totalOpponentSlots = it->second.m_numPlayers - 1;
		Int numBrutalOpponentsBeaten = stats.getEnduranceMedal(it->first, SLOT_BRUTAL_AI);
		if (numBrutalOpponentsBeaten < totalOpponentSlots)
		{
			perfect = FALSE;
			break;
		}
	}
	addHonor(list, TheMappedImageCollection->findImageByName("Ultimate"), perfect,
		BATTLE_HONOR_ULTIMATE);

	// TEST FOR CHALLENGE HONOR

	UnsignedInt isPreorder = 0;
	GetUnsignedIntFromRegistry("", "Preorder", isPreorder);
	if (isPreorder != 0)
	{
		addHonor(list, TheMappedImageCollection->findImageByName("OfficersClub"), TRUE,
			BATTLE_HONOR_OFFICERSCLUB);
	}
	GadgetListBoxSetTopVisibleEntry( list, 0 );
}

void buildContents()
{
	Int w, h;
	s_content->winGetSize( &w, &h );
	const Int pad = scaled(16);
	const Int left = pad, right = w-pad, top = scaled(10), bottom = h-scaled(10);
	WinInstanceData data;
	GameFont *font = TheWindowManager->winFindFont( "Arial", scaled(16), FALSE );
	// GeneralsX @bugfix Codex 03/11/2026 Use the short title, not the paragraph
	// describing the entire honor system, and reserve a single compact header row.
	GameFont *titleFont = TheWindowManager->winFindFont( "Arial", scaled(16), TRUE );
	label( s_content, TheGameText->fetch("GUI:BattleHonors"), left, top,
		right-left, scaled(32), titleFont );
	const Int statsWidth = (right-left)*27/100;
	const Int awardsLeft = left + statsWidth + scaled(20);
	const Int bodyTop = top + scaled(48);
	SkirmishBattleHonors stats;
	const char *keys[] = { "GUI:CareerWins", "GUI:CareerLosses", "GUI:CurrentWinStreak", "GUI:BestWinStreak" };
	const Int values[] = { stats.getWins(), stats.getLosses(), stats.getWinStreak(), stats.getBestWinStreak() };
	for( Int i = 0; i < 4; ++i )
	{
		UnicodeString text = TheGameText->fetch( keys[i] ), number;
		number.format( L"\n%d", values[i] );
		text.concat( number );
		label( s_content, text, left, bodyTop + scaled(80*i),
			statsWidth, scaled(68), font );
	}
	data.init();
	data.m_style = GWS_SCROLL_LISTBOX;
	ListboxData ld = {};
	Int *columns = NEW Int[2];
	columns[0] = 14;
	columns[1] = 86;
	ld.listLength = 64;
	ld.columns = 2;
	ld.columnWidthPercentage = columns;
	ld.scrollBar = TRUE;
	s_list = TheWindowManager->gogoGadgetListBox( s_content, WIN_STATUS_ENABLED,
		awardsLeft, bodyTop, right-awardsLeft, bottom-bodyTop-scaled(54), &data, &ld, font, TRUE );
	if( !s_list )
	{
		return;
	}
	// The list owns the percentage array; give descriptions the remaining width.
	ListboxData *list = (ListboxData *)s_list->winGetUserData();
	const Int total = list->columnWidth[0] + list->columnWidth[1];
	list->columnWidth[0] = scaled(100);
	list->columnWidth[1] = total - list->columnWidth[0];
	s_listInput = s_list->winGetInputFunc();
	s_list->winSetInputFunc( listInput );
	const Color bg = GameMakeColor(2,2,2,180), border = GameMakeColor(46,55,168,255);
	const Color clear = GameMakeColor(0,0,0,0);
	GadgetListBoxSetColors( s_list, bg,border,clear,clear, bg,border,clear,clear, bg,border,clear,clear );
	populateHonors( s_list );
	if( list->slider )
	{
		list->slider->winSetDrawFunc( drawScrollPart );
		if( GameWindow *thumb = GadgetSliderGetThumb( list->slider ) )
			thumb->winSetDrawFunc( drawScrollPart );
		list->upButton->winSetDrawFunc( drawScrollPart );
		list->downButton->winSetDrawFunc( drawScrollPart );
	}
}
} // namespace

void createButton( GameWindow *parent )
{
	if( !parent || !TheDisplay )
		return;
	const Int W = TheDisplay->getWidth(), H = TheDisplay->getHeight();
	const MobileSafeInsets safe = getMobileSafeInsets( W, H );
	Int x = safe.left + scaled(12), y = safe.top + scaled(12);
	const Int size = scaled(56);
	// Align the top with the translucent menu frame and mirror its right margin.
	if( GameWindow *frame = TheWindowManager->winGetWindowFromId( parent, NAMEKEY("MainMenu.wnd:MapBorder2") ) )
	{
		Int fx, fy, fw, fh;
		frame->winGetScreenPosition( &fx, &fy );
		frame->winGetSize( &fw, &fh );
		x = std::max( safe.left, W-fx-fw );
		y = std::max( safe.top, fy );
	}
	const MobileCutouts cutouts = getMobileCutouts( W, H );
	for( Int i = 0; i < cutouts.count; ++i )
	{
		const MobileCutoutRect &c = cutouts.rects[i];
		if( x < c.right && x+size > c.left && y < c.bottom && y+size > c.top )
			x = c.right + scaled(6);
	}
	Int px, py;
	parent->winGetScreenPosition( &px, &py );
	WinInstanceData data;
	data.m_style = GWS_PUSH_BUTTON | GWS_MOUSE_TRACK;
	s_button = TheWindowManager->gogoGadgetPushButton( parent, WIN_STATUS_ENABLED | WIN_STATUS_IMAGE,
		x-px, y-py, size, size, &data, nullptr, TRUE );
	if( s_button )
	{
		s_button->winSetWindowId( NAMEKEY("MainMenu.wnd:ButtonAchievements") );
		// Use the stock menu button's complete normal/hover/pressed/disabled skin.
		if( GameWindow *style = TheWindowManager->winGetWindowFromId( parent, NAMEKEY("MainMenu.wnd:ButtonOptions") ) )
		{
			const WinInstanceData *source = style->winGetInstanceData();
			WinInstanceData *target = s_button->winGetInstanceData();
			for( Int i = 0; i < MAX_DRAW_DATA; ++i )
			{
				target->m_enabledDrawData[i] = source->m_enabledDrawData[i];
				target->m_disabledDrawData[i] = source->m_disabledDrawData[i];
				target->m_hiliteDrawData[i] = source->m_hiliteDrawData[i];
			}
		}
		s_buttonDraw = s_button->winGetDrawFunc();
		s_button->winSetDrawFunc( drawTrophy );
		s_button->winGetInstanceData()->setTooltipText( TheGameText->fetch("TOOLTIP:BattleHonors") );
	}
}

bool handleButton( int id )
{
	if( !s_button || id != s_button->winGetWindowId() )
		return false;
	TheShell->push( "Menus/SoloAchievements.wnd" );
	return true;
}

void shutdown()
{
	// MainMenu owns only the trophy; the shell owns the achievements layout.
	if( s_button )
		TheWindowManager->winDestroy( s_button );
	s_button = nullptr;
	s_buttonDraw = nullptr;
}

void initMenu( WindowLayout *layout )
{
	s_dialog = layout->getFirstWindow();
	s_content = TheWindowManager->winGetWindowFromId( s_dialog, NAMEKEY("SoloAchievements.wnd:SubParent") );
	s_close = TheWindowManager->winGetWindowFromId( s_dialog, NAMEKEY("SoloAchievements.wnd:ButtonBack") );
	s_dialog->winSetSystemFunc( dialogSystem );
	s_dialog->winSetInputFunc( dialogInput );
	s_content->winSetSystemFunc( dialogSystem );
	GadgetButtonSetText( s_close, TheGameText->fetch("GUI:Close") );
	buildContents();
	s_closing = FALSE;
	s_dragging = FALSE;
	s_entryPending = TRUE;
	s_entryDelay = 2;
	TheShell->showShellMap( TRUE );
	layout->hide( FALSE );
	s_content->winHide( TRUE );
	TheWindowManager->winSetFocus( s_dialog );
}

void finishMenu( WindowLayout *layout )
{
	layout->hide( TRUE );
	s_dialog = s_content = s_list = s_close = nullptr;
	s_listInput = nullptr;
	TheShell->shutdownComplete( layout );
}

void shutdownMenu( WindowLayout *layout, void *userData )
{
	s_closing = TRUE;
	if( s_dragging && s_list )
		TheWindowManager->winRelease( s_list );
	s_dragging = FALSE;
	if( userData && *(Bool *)userData )
	{
		TheTransitionHandler->remove( "SoloAchievementsFade" );
		finishMenu( layout );
		return;
	}
	// Escape can arrive before the delayed entry is initialized.
	if( s_entryPending )
	{
		TheTransitionHandler->setGroup( "SoloAchievementsFade", TRUE );
		s_entryPending = FALSE;
	}
	TheShell->reverseAnimatewindow();
	TheTransitionHandler->reverse( "SoloAchievementsFade" );
}

void updateMenu( WindowLayout *layout )
{
	if( s_entryPending )
	{
		if( s_entryDelay > 0 )
			--s_entryDelay;
		if( s_entryDelay == 0 && !TheGameLogic->isLoadingMap() )
		{
			TheTransitionHandler->setGroup( "SoloAchievementsFade" );
			s_entryPending = FALSE;
		}
	}
	if( s_closing && TheShell->isAnimFinished() && TheTransitionHandler->isFinished() )
		finishMenu( layout );
}
} // namespace SoloAchievements

void SoloAchievementsInit( WindowLayout *layout, void * ) { SoloAchievements::initMenu( layout ); }
void SoloAchievementsUpdate( WindowLayout *layout, void * ) { SoloAchievements::updateMenu( layout ); }
void SoloAchievementsShutdown( WindowLayout *layout, void *data ) { SoloAchievements::shutdownMenu( layout, data ); }
