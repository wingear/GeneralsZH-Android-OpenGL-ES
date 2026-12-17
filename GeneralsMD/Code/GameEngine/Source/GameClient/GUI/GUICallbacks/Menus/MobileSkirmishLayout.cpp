#include "PreRTS.h"

// GeneralsX @feature Codex 08/11/2026 Eight touch cards and a map/settings sidebar.
#include "GameClient/MobileSkirmishLayout.h"
#include "GameClient/Display.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/GameFont.h"
#include "GameClient/GameText.h"
#include "GameClient/Gadget.h"
#include "GameClient/GadgetComboBox.h"
#include "GameClient/GadgetPushButton.h"
#include "GameClient/GadgetSlider.h"
#include "GameClient/GadgetStaticText.h"
#include "GameClient/MapUtil.h"
#include "GameNetwork/GameInfo.h"
#include "Common/NameKeyGenerator.h"
#include <algorithm>
#include <map>

extern SkirmishGameInfo *TheSkirmishGameInfo;
extern void setFPSTextBox( Int position );
extern void skirmishPositionStartSpots();

namespace MobileSkirmishLayout
{
#if defined(__ANDROID__)
namespace
{
struct Rect { Int x, y, w, h; };
GameWindow *s_frame = nullptr;
GameWindow *s_cards[MAX_SLOTS] = {};
GameWindow *s_player[MAX_SLOTS] = {};
GameWindow *s_color[MAX_SLOTS] = {};
GameWindow *s_army[MAX_SLOTS] = {};
GameWindow *s_team[MAX_SLOTS] = {};
GameWindow *s_title = nullptr;
GameWindow *s_cashLabel = nullptr;
GameWindow *s_speedLabel = nullptr;
GameWindow *s_previewLabel = nullptr;
GameWindow *s_speed = nullptr;
GameWindow *s_back = nullptr;
GameWinDrawFunc s_backDraw = nullptr;
GameWinInputFunc s_speedInput = nullptr;
Bool s_speedDragging = FALSE;
Int s_order[MAX_SLOTS] = {};
Int s_addSlot = -1;
Int s_activeCount = 0;
Int s_width = 0, s_height = 0;

GameWindow *find( const char *name )
{
	AsciiString full;
	full.format( "SkirmishGameOptionsMenu.wnd:%s", name );
	return TheWindowManager->winGetWindowFromId( nullptr, NAMEKEY(full) );
}

Int scaled( Int value )
{
	return std::max( 1, (Int)( value * TheDisplay->getHeight() / 600.0f ) );
}

Int capacity()
{
	const MapMetaData *map = TheMapCache->findMap( TheSkirmishGameInfo->getMap() );
	return map ? (map->m_isMultiplayer ? std::max( 1, std::min( MAX_SLOTS, map->m_numPlayers ) ) : 1) : 1;
}

Bool active( Int slot )
{
	const GameSlot *player = TheSkirmishGameInfo->getSlot(slot);
	return player && (player->isHuman() || player->isAI());
}

Int team( Int slot )
{
	return TheSkirmishGameInfo->getSlot(slot)->getTeamNumber();
}

// Group only assigned teams (the retail "no team" value is -1). Keep the
// human's group first and stable slot order within every group. Never move slots.
void orderCards()
{
	Bool used[MAX_SLOTS] = {};
	Int count = 0;
	for( Int i = 0; i < MAX_SLOTS; ++i )
	{
		if( used[i] || !active(i) )
			continue;
		s_order[count++] = i;
		used[i] = TRUE;
		if( team(i) >= 0 )
			for( Int j = i+1; j < MAX_SLOTS; ++j )
				if( !used[j] && active(j) && team(j) == team(i) )
				{
					s_order[count++] = j;
					used[j] = TRUE;
				}
	}
	s_activeCount = count;
	s_addSlot = -1;
	for( Int i = 0; i < MAX_SLOTS; ++i )
		if( !used[i] )
		{
			if( s_addSlot < 0 && s_activeCount < capacity() )
				s_addSlot = i;
			s_order[count++] = i;
		}
}

Color teamColor( Int value )
{
	const Color colors[] = { GameMakeColor(110,185,245,255), GameMakeColor(240,175,85,255),
		GameMakeColor(160,210,100,255), GameMakeColor(210,140,230,255) };
	return colors[value % 4];
}

void drawCard( GameWindow *window, WinInstanceData *data )
{
	Int slot = -1, position = 0;
	for( Int i = 0; i < MAX_SLOTS; ++i )
		if( s_cards[i] == window ) slot = i;
	if( slot < 0 || !TheSkirmishGameInfo ) return;
	while( position < MAX_SLOTS && s_order[position] != slot ) ++position;
	Int x, y, w, h;
	window->winGetScreenPosition( &x, &y ); window->winGetSize( &w, &h );
	const Bool filled = active(slot);
	const Bool add = slot == s_addSlot;
	const Bool hover = BitIsSet( data->getState(), WIN_STATE_HILITED | WIN_STATE_SELECTED );
	const Color border = filled && team(slot) >= 0 ? teamColor(team(slot)) :
		(filled || add ? GameMakeColor(115,145,220,255) : GameMakeColor(65,72,100,255));
	TheDisplay->drawOpenRect( x, y, w, h, (Real)scaled(2), border );
	if( add )
	{
		const Int length = std::min(w,h)/4, thickness = scaled(5);
		const Color color = hover ? GameMakeColor(186,255,12,255) : GameMakeColor(165,185,240,255);
		TheDisplay->drawFillRect( x+w/2-length/2, y+h/2-thickness/2, length, thickness, color );
		TheDisplay->drawFillRect( x+w/2-thickness/2, y+h/2-length/2, thickness, length, color );
	}
	if( filled && position > 0 && team(slot) >= 0 )
	{
		const Int previous = s_order[position-1];
		if( active(previous) && team(previous) == team(slot) )
		{
			Int px, py, pw, ph;
			s_cards[previous]->winGetScreenPosition( &px, &py );
			s_cards[previous]->winGetSize( &pw, &ph );
			if( position % 4 )
				TheDisplay->drawLine( px+pw, py+ph/2, x, y+h/2, (Real)scaled(3), border );
			else
			{
				// Wrap a group through the empty gutter between the two rows.
				const Int gutterY = (py+ph+y)/2;
				TheDisplay->drawLine( px+pw/2, py+ph, px+pw/2, gutterY, (Real)scaled(3), border );
				TheDisplay->drawLine( px+pw/2, gutterY, x+w/2, gutterY, (Real)scaled(3), border );
				TheDisplay->drawLine( x+w/2, gutterY, x+w/2, y, (Real)scaled(3), border );
			}
		}
	}
}

void drawBack( GameWindow *window, WinInstanceData *data )
{
	if( s_backDraw ) s_backDraw( window, data );
	Int x,y,w,h;
	window->winGetScreenPosition(&x,&y); window->winGetSize(&w,&h);
	const Color color = GameMakeColor(230,235,255,255);
	const Real thickness = (Real)scaled(2);
	TheDisplay->drawLine(x+w/4,y+h/2,x+3*w/4,y+h/2,thickness,color);
	TheDisplay->drawLine(x+w/4,y+h/2,x+w/2,y+h/4,thickness,color);
	TheDisplay->drawLine(x+w/4,y+h/2,x+w/2,y+3*h/4,thickness,color);
}

void drawSpeed( GameWindow *window, WinInstanceData * )
{
	Int x,y,w,h;
	window->winGetScreenPosition(&x,&y); window->winGetSize(&w,&h);
	const SliderData *slider = (SliderData *)window->winGetUserData();
	const Int count = 10, gap = scaled(3);
	const Int filled = 1+(slider->position-slider->minVal)*(count-1)/std::max(1,slider->maxVal-slider->minVal);
	for( Int i = 0; i < count; ++i )
	{
		const Int left = x+i*w/count;
		const Int width = (i+1)*w/count-i*w/count-gap;
		if( i < filled )
			TheDisplay->drawFillRect(left,y,width,h,GameMakeColor(120,150,220,255));
		else
			TheDisplay->drawOpenRect(left,y,width,h,(Real)scaled(1),GameMakeColor(95,115,165,255));
	}
}

WindowMsgHandledType speedInput( GameWindow *window, UnsignedInt msg, WindowMsgData data1, WindowMsgData data2 )
{
	if( msg == GWM_LEFT_DOWN )
	{
		s_speedDragging = TRUE;
		TheWindowManager->winCapture(window);
	}
	if( s_speedDragging && (msg == GWM_LEFT_DOWN || msg == GWM_LEFT_DRAG || msg == GWM_MOUSE_POS || msg == GWM_LEFT_UP) )
	{
		Int x,y,w,h;
		window->winGetScreenPosition(&x,&y); window->winGetSize(&w,&h);
		SliderData *slider = (SliderData *)window->winGetUserData();
		const Int offset = std::max(0,std::min(w-1,(Int)LOLONGTOSHORT(data1)-x));
		const Int value = slider->minVal + (offset*(slider->maxVal-slider->minVal)+(w-1)/2)/std::max(1,w-1);
		GadgetSliderSetPosition(window,value);
		setFPSTextBox(value);
		if( msg == GWM_LEFT_UP )
		{
			s_speedDragging = FALSE;
			TheWindowManager->winRelease(window);
		}
		return MSG_HANDLED;
	}
	return s_speedInput ? s_speedInput(window,msg,data1,data2) : MSG_IGNORED;
}

// Bottom-row selectors open upwards. Move the entire combo hit rectangle as
// well as its children, so the existing lone-window popup routing still works.
struct ComboHooks
{
	GameWinSystemFunc system;
	GameWinInputFunc input;
	Int above;
};
std::map<GameWindow *, ComboHooks> s_comboHooks;
GameWinSystemFunc s_comboSystem = nullptr;
GameWinInputFunc s_comboInput = nullptr;
Bool s_adjustingCombo = FALSE;

void restoreCombo( GameWindow *window )
{
	std::map<GameWindow *, ComboHooks>::iterator it = s_comboHooks.find(window);
	if( it == s_comboHooks.end() || !it->second.above ) return;
	const Int offset = it->second.above;
	it->second.above = 0;
	Int x,y,w,h;
	window->winGetPosition(&x,&y);
	window->winSetPosition(x,y+offset);
	GameWindow *edit = GadgetComboBoxGetEditBox(window);
	GameWindow *arrow = GadgetComboBoxGetDropDownButton(window);
	edit->winGetSize(&w,&h);
	edit->winSetPosition(0,0);
	arrow->winGetPosition(&x,&y);
	arrow->winSetPosition(x,0);
	GadgetComboBoxGetListBox(window)->winSetPosition(0,h);
}

void fitCombo( GameWindow *window )
{
	GameWindow *list = GadgetComboBoxGetListBox(window);
	if( !list || list->winIsHidden() ) return;
	// GeneralsX @bugfix Codex 08/11/2026 The popup is a child of the combo.
	// Lift its entire parent above the other player cards while it is open.
	window->winBringToTop();
	Int x,y,w,h,lw,lh;
	window->winGetScreenPosition(&x,&y);
	GadgetComboBoxGetEditBox(window)->winGetSize(&w,&h);
	list->winGetSize(&lw,&lh);
	if( y+h+lh <= (Int)TheDisplay->getHeight()-scaled(8) || y < lh ) return;
	window->winGetPosition(&x,&y);
	s_comboHooks[window].above = lh;
	window->winSetPosition(x,y-lh);
	GadgetComboBoxGetEditBox(window)->winSetPosition(0,lh);
	GameWindow *arrow = GadgetComboBoxGetDropDownButton(window);
	arrow->winGetPosition(&x,&y);
	arrow->winSetPosition(x,lh);
	list->winSetPosition(0,0);
}

WindowMsgHandledType comboSystem( GameWindow *window, UnsignedInt msg, WindowMsgData data1, WindowMsgData data2 )
{
	std::map<GameWindow *, ComboHooks>::iterator it = s_comboHooks.find(window);
	GameWinSystemFunc native = it == s_comboHooks.end() ? s_comboSystem : it->second.system;
	if( s_adjustingCombo || it == s_comboHooks.end() ) return native(window,msg,data1,data2);
	s_adjustingCombo = TRUE;
	restoreCombo(window);
	WindowMsgHandledType result = native(window,msg,data1,data2);
	if( msg != GWM_DESTROY ) fitCombo(window);
	s_adjustingCombo = FALSE;
	return result;
}

WindowMsgHandledType comboInput( GameWindow *window, UnsignedInt msg, WindowMsgData data1, WindowMsgData data2 )
{
	std::map<GameWindow *, ComboHooks>::iterator it = s_comboHooks.find(window);
	GameWinInputFunc native = it == s_comboHooks.end() ? s_comboInput : it->second.input;
	if( s_adjustingCombo || it == s_comboHooks.end() ) return native(window,msg,data1,data2);
	s_adjustingCombo = TRUE;
	restoreCombo(window);
	WindowMsgHandledType result = native(window,msg,data1,data2);
	fitCombo(window);
	s_adjustingCombo = FALSE;
	return result;
}

void hookCombo( GameWindow *window )
{
	if( s_comboHooks.find(window) != s_comboHooks.end() ) return;
	ComboHooks hooks = { window->winGetSystemFunc(), window->winGetInputFunc(), 0 };
	s_comboSystem = hooks.system;
	s_comboInput = hooks.input;
	s_comboHooks[window] = hooks;
	window->winSetSystemFunc(comboSystem);
	window->winSetInputFunc(comboInput);
}

// All placement is relative to the stock animated SubParent, so the existing
// shell fade and input/lifecycle remain authoritative.
void place( GameWindow *window, Int x, Int y, Int w, Int h )
{
	if( !window ) return;
	Int fx,fy,px,py;
	s_frame->winGetScreenPosition(&fx,&fy);
	window->winGetParent()->winGetScreenPosition(&px,&py);
	window->winSetPosition(fx+x-px,fy+y-py);
	window->winSetSize(std::max(1,w),std::max(1,h));
}

void placeCombo( GameWindow *window, Int x, Int y, Int w, Int h )
{
	hookCombo(window);
	restoreCombo(window);
	place(window,x,y,w,h);
	// Retail resize retains the old arrow dimensions; make the whole control
	// finger-sized, including its button, edit field and popup row font.
	GameWindow *arrow = GadgetComboBoxGetDropDownButton(window);
	GameWindow *edit = GadgetComboBoxGetEditBox(window);
	if( arrow ) { arrow->winSetSize(h,h); arrow->winSetPosition(w-h,0); }
	if( edit ) { edit->winSetSize(w-h,h); edit->winSetPosition(0,0); }
	GameFont *font = TheFontLibrary->getFont("Arial",scaled(15),FALSE);
	GadgetComboBoxSetFont(window,font);
	GadgetComboBoxSetMaxDisplay(window,5);
}

GameWindow *label( const char *key )
{
	WinInstanceData data;
	data.m_style = GWS_STATIC_TEXT;
	TextData td = {};
	td.centeredVertically = TRUE;
	GameWindow *window = TheWindowManager->gogoGadgetStaticText(s_frame,
		WIN_STATUS_ENABLED | WIN_STATUS_NO_INPUT,0,0,1,1,&data,&td,
		TheFontLibrary->getFont("Arial",scaled(15),FALSE),TRUE);
	if( window )
	{
		window->winSetEnabledColor(0,GameMakeColor(0,0,0,0));
		window->winSetEnabledBorderColor(0,GameMakeColor(0,0,0,0));
		window->winSetEnabledTextColors(GameMakeColor(235,235,245,255),GameMakeColor(0,0,0,255));
		GadgetStaticTextSetText(window,TheGameText->fetch(key));
	}
	return window;
}

void layout()
{
	s_frame->winGetSize(&s_width,&s_height);
	const Int margin = scaled(12), gap = scaled(12), header = scaled(48);
	const Int rightW = s_width*21/100;
	const Int rightX = s_width-margin-rightW;
	const Int gridW = rightX-gap-margin;
	const Int cardW = (gridW-3*gap)/4;
	const Int cardH = (s_height-header-margin-gap)/2;
	for( Int p = 0; p < MAX_SLOTS; ++p )
	{
		const Int slot = s_order[p];
		Rect r = { margin+(p%4)*(cardW+gap), header+(p/4)*(cardH+gap),cardW,cardH };
		place(s_cards[slot],r.x,r.y,r.w,r.h);
		const Int inset = scaled(8), controlGap = scaled(5);
		const Int controlH = (r.h-2*inset-3*controlGap)/4;
		place(s_player[slot],r.x+inset,r.y+inset,r.w-2*inset,controlH);
		if( slot ) placeCombo(s_player[slot],r.x+inset,r.y+inset,r.w-2*inset,controlH);
		else s_player[slot]->winSetFont(TheFontLibrary->getFont("Arial",scaled(15),FALSE));
		placeCombo(s_color[slot],r.x+inset,r.y+inset+controlH+controlGap,r.w-2*inset,controlH);
		placeCombo(s_army[slot],r.x+inset,r.y+inset+2*(controlH+controlGap),r.w-2*inset,controlH);
		placeCombo(s_team[slot],r.x+inset,r.y+inset+3*(controlH+controlGap),r.w-2*inset,controlH);
	}
	place(s_back,margin,scaled(6),scaled(38),scaled(32));
	place(s_title,margin+scaled(46),scaled(6),gridW-scaled(46),scaled(32));
	s_title->winSetFont(TheFontLibrary->getFont("Generals",scaled(18),FALSE));
	place(s_previewLabel,rightX,scaled(4),rightW,scaled(24));
	const Int previewY = scaled(32);
	const Int bottom = s_height-margin;
	const Int playH = scaled(38), checkH = scaled(31), cashH = scaled(33), labelH = scaled(23);
	const Int speedH = scaled(25), selectH = scaled(38), mapNameH = scaled(23), smallGap = scaled(5);
	const Int playY = bottom-playH;
	const Int checkY = playY-smallGap-checkH;
	const Int cashY = checkY-smallGap-cashH;
	const Int cashLabelY = cashY-labelH;
	const Int speedY = cashLabelY-smallGap-speedH;
	const Int speedLabelY = speedY-labelH;
	const Int selectY = speedLabelY-smallGap-selectH;
	const Int previewH = std::min(rightW,selectY-smallGap-mapNameH-previewY);
	place(find("MapWindow"),rightX,previewY,rightW,previewH);
	place(find("TextEntryMapDisplay"),rightX,previewY+previewH,rightW,mapNameH);
	place(find("ButtonSelectMap"),rightX,selectY,rightW,selectH);
	place(s_speedLabel,rightX,speedLabelY,rightW*3/4,labelH);
	place(find("StaticTextGameSpeed"),rightX+rightW*3/4,speedLabelY,rightW/4,labelH);
	place(s_speed,rightX,speedY,rightW,speedH);
	place(s_cashLabel,rightX,cashLabelY,rightW,labelH);
	placeCombo(find("ComboBoxStartingCash"),rightX,cashY,rightW,cashH);
	place(find("CheckboxLimitSuperweapons"),rightX,checkY,rightW,checkH);
	place(find("ButtonStart"),rightX,playY,rightW,playH);
	for( const char *name : { "ButtonSelectMap", "TextEntryMapDisplay", "StaticTextGameSpeed", "CheckboxLimitSuperweapons", "ButtonStart" } )
		if( GameWindow *window = find(name) )
			window->winSetFont(TheFontLibrary->getFont("Arial",scaled(14),FALSE));
}
}
#endif

void init( GameWindow *root )
{
#if defined(__ANDROID__)
	shutdown();
	s_frame = find("SubParent");
	if( !root || !s_frame ) return;
	s_back = find("ButtonBack");
	s_speed = find("SliderGameSpeed");
	for( Int i = 0; i < MAX_SLOTS; ++i )
	{
		AsciiString name;
		name.format("ComboBoxPlayer%d",i); s_player[i] = i ? find(name.str()) : find("TextEntryPlayerName");
		name.format("ComboBoxColor%d",i); s_color[i] = find(name.str());
		name.format("ComboBoxPlayerTemplate%d",i); s_army[i] = find(name.str());
		name.format("ComboBoxTeam%d",i); s_team[i] = find(name.str());
	}
	// Remove the old table headings and decorative/statistics panels, keeping
	// every live gadget (including map start buttons inside the preview).
	for( GameWindow *child = s_frame->winGetChild(); child; child = child->winGetNext() )
	{
		Bool keep = child == s_back || child == s_speed;
		for( const char *name : { "MapWindow", "TextEntryMapDisplay", "ButtonSelectMap", "StaticTextGameSpeed", "CheckboxLimitSuperweapons", "ComboBoxStartingCash", "ButtonStart" } )
			keep = keep || child == find(name);
		for( Int i = 0; i < MAX_SLOTS; ++i )
			keep = keep || child == s_player[i] || child == s_color[i] || child == s_army[i] || child == s_team[i];
		child->winHide(!keep);
	}
	for( Int i = 0; i < MAX_SLOTS; ++i )
	{
		WinInstanceData data;
		data.m_style = GWS_PUSH_BUTTON | GWS_MOUSE_TRACK;
		s_cards[i] = TheWindowManager->gogoGadgetPushButton(s_frame,WIN_STATUS_ENABLED,0,0,1,1,&data,nullptr,TRUE);
		// GeneralsX @bugfix Codex 08/11/2026 Dispatch selection to the menu
		// callback; SubParent has no system callback of its own.
		s_cards[i]->winSetOwner(root);
		AsciiString id; id.format("SkirmishGameOptionsMenu.wnd:PlayerCard%d",i);
		s_cards[i]->winSetWindowId(NAMEKEY(id));
		s_cards[i]->winSetDrawFunc(drawCard);
	}
	s_title = label("GUI:Skirmish");
	s_cashLabel = label("GUI:StartingMoney");
	s_speedLabel = label("GUI:GameSpeed");
	s_previewLabel = label("GUI:MapPreview");
	s_backDraw = s_back->winGetDrawFunc();
	s_back->winSetDrawFunc(drawBack);
	GadgetButtonSetText(s_back,UnicodeString::TheEmptyString);
	s_speedInput = s_speed->winGetInputFunc();
	s_speed->winSetInputFunc(speedInput);
	s_speed->winSetDrawFunc(drawSpeed);
	for( GameWindow *child = s_speed->winGetChild(); child; child = child->winGetNext() ) child->winHide(TRUE);
	refresh();
	skirmishPositionStartSpots();
#endif
}

void shutdown()
{
#if defined(__ANDROID__)
	// Shell owns the windows. Discard pointers before it destroys this layout.
	s_comboHooks.clear();
	s_frame = nullptr;
	s_addSlot = -1;
	s_speedDragging = FALSE;
	s_backDraw = nullptr;
	s_speedInput = nullptr;
#endif
}

void constrainSlots()
{
#if defined(__ANDROID__)
	if( !TheSkirmishGameInfo ) return;
	Int remaining = capacity()-1;
	for( Int i = 1; i < MAX_SLOTS; ++i )
	{
		GameSlot *slot = TheSkirmishGameInfo->getSlot(i);
		if( slot->isAI() && remaining-- <= 0 )
		{
			slot->setState(SLOT_CLOSED);
			slot->setStartPos(-1);
		}
	}
#endif
}

void refresh()
{
#if defined(__ANDROID__)
	if( !s_frame || !TheSkirmishGameInfo ) return;
	for( const char *name : { "StaticTextPlayers", "StaticTextColor", "StaticTextTeam", "StaticTextFaction" } )
		if( GameWindow *heading = find(name) ) heading->winHide(TRUE);
	orderCards();
	layout();
	for( Int i = 0; i < MAX_SLOTS; ++i )
	{
		const Bool filled = active(i);
		for( GameWindow *control : { s_player[i], s_color[i], s_army[i], s_team[i] } )
		{
			if( !filled && BitIsSet(control->winGetStyle(),GWS_COMBO_BOX) ) GadgetComboBoxHideList(control);
			control->winBringToTop();
			control->winHide(!filled);
		}
		if( i == s_addSlot ) s_cards[i]->winClearStatus(WIN_STATUS_NO_INPUT);
		else s_cards[i]->winSetStatus(WIN_STATUS_NO_INPUT);
	}
#endif
}

bool addPlayer( int controlID )
{
#if defined(__ANDROID__)
	if( !s_frame || s_addSlot < 1 || !TheSkirmishGameInfo || s_activeCount >= capacity()
		|| controlID != s_cards[s_addSlot]->winGetWindowId() ) return false;
	GameSlot *slot = TheSkirmishGameInfo->getSlot(s_addSlot);
	slot->setState(SLOT_EASY_AI,TheGameText->fetch("GUI:EasyAI"));
	slot->setColor(-1);
	slot->setPlayerTemplate(PLAYERTEMPLATE_RANDOM);
	slot->setTeamNumber(-1);
	slot->setStartPos(-1);
	return true;
#else
	return false;
#endif
}
}
