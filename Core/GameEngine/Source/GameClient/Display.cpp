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

////////////////////////////////////////////////////////////////////////////////
//																																						//
//  (c) 2001-2003 Electronic Arts Inc.																				//
//																																						//
////////////////////////////////////////////////////////////////////////////////

// FILE: Display.cpp //////////////////////////////////////////////////////////
// The implementation of the Display class
// Author: Michael S. Booth, March 2001

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "GameClient/Display.h"
#include "GameClient/CampaignMovieSkip.h"
#include "GameClient/Mouse.h"
#include "GameClient/VideoPlayer.h"
#include "GameClient/DisplayStringManager.h"
#include "GameClient/GameText.h"
#include "GameClient/GlobalLanguage.h"
#if defined(GX_CAMPAIGN_MOVIE_SKIP)
#include "Common/GlobalData.h"
#include "GameClient/InGameUI.h"
#include "GameClient/MobileSafeArea.h"
#include "GameLogic/GameLogic.h"
#endif
//#include "GameLogic/ScriptEngine.h"
//#include "GameLogic/GameLogic.h"

/// The Display singleton instance.
Display *TheDisplay = nullptr;


Display::Display()
{
	m_viewList = nullptr;
	m_width = 0;
	m_height = 0;
	m_bitDepth = 0;
	m_windowed = FALSE;
	m_videoBuffer = nullptr;
	m_videoStream = nullptr;
	m_debugDisplayCallback = nullptr;
	m_debugDisplayUserData = nullptr;
	m_debugDisplay = nullptr;
	m_letterBoxFadeLevel = 0;
	m_letterBoxEnabled = FALSE;
	m_cinematicText = AsciiString::TheEmptyString;
	m_cinematicFont = nullptr;
	m_cinematicTextFrames = 0;
	m_movieHoldTime	= -1;
	m_copyrightHoldTime = -1;
	m_elapsedMovieTime = 0;
	m_elapsedCopywriteTime = 0;
	m_copyrightDisplayString = nullptr;

	m_currentlyPlayingMovie.clear();
	m_letterBoxFadeStartTime = 0;
	m_isBatching = FALSE;
}

/**
 * Destructor for the Display.  Destroy all views attached to it.
 */
Display::~Display()
{

	stopMovie();
	// delete all our views if present
	deleteViews();

}

/**
	* Delete all views in the Display
	*/
void Display::deleteViews()
{
	View *v, *next;

	for( v = m_viewList; v; v = next )
	{
		next = v->getNextView();
		delete v;
	}
	m_viewList = nullptr;
}

/**
 * Attach the given view to the world
 * @todo Rethink the "attachView" notion...
 */
void Display::attachView( View *view )
{
	// prepend to head of list
	m_viewList = view->prependViewToList( m_viewList );
}

/**
 * Render all views of the world
 */
void Display::drawViews()
{

	for( View *v = m_viewList; v; v = v->getNextView() )
		v->drawView();

}

/**
 * Updates all views of the world.  This forces state variables
   to refresh without actually drawing anything.
 */
void Display::updateViews()
{

	for( View *v = m_viewList; v; v = v->getNextView() )
		v->updateView();

}

void Display::stepViews()
{

	for( View *v = m_viewList; v; v = v->getNextView() )
		v->stepView();

}

/// Redraw the entire display
void Display::draw()
{
	// redraw all views
	drawViews();

	// redraw the in-game user interface
	/// @todo Switch between in-game and shell interfaces

}

/** Sets screen resolution/mode*/
Bool Display::setDisplayMode( UnsignedInt xres, UnsignedInt yres, UnsignedInt bitdepth, Bool windowed )
{
	//Get old values
	UnsignedInt oldDisplayHeight=getHeight();
	UnsignedInt oldDisplayWidth=getWidth();
	Int oldViewWidth=TheTacticalView->getWidth();
	Int oldViewHeight=TheTacticalView->getHeight();
	Int oldViewOriginX,oldViewOriginY;
	TheTacticalView->getOrigin(&oldViewOriginX,&oldViewOriginY);

	setWidth(xres);
	setHeight(yres);

	//Adjust view to match previous proportions
	TheTacticalView->setWidth((Real)oldViewWidth/(Real)oldDisplayWidth*(Real)xres);
	TheTacticalView->setHeight((Real)oldViewHeight/(Real)oldDisplayHeight*(Real)yres);
	TheTacticalView->setOrigin((Real)oldViewOriginX/(Real)oldDisplayWidth*(Real)xres,
	(Real)oldViewOriginY/(Real)oldDisplayHeight*(Real)yres);
	return TRUE;
}

// Display::setWidth ==========================================================
/** Set the width of the display */
//=============================================================================
void Display::setWidth( UnsignedInt width )
{

	// set the new width
	m_width = width;

	// set the new mouse limits
	if( TheMouse )
		TheMouse->setMouseLimits();

}

// Display::setHeight =========================================================
/** Set the height of the display */
//=============================================================================
void Display::setHeight( UnsignedInt height )
{

	// se the new height
	m_height = height;

	// set the new mouse limits
	if( TheMouse )
		TheMouse->setMouseLimits();

}

//============================================================================
// Display::playLogoMovie
// minMovieLength is in milliseconds
// minCopyrightLength
//============================================================================

void Display::playLogoMovie( AsciiString movieName, Int minMovieLength, Int minCopyrightLength )
{

	stopMovie();

	m_videoStream = TheVideoPlayer->open( movieName );

	if ( m_videoStream == nullptr )
	{
		return;
	}

	m_currentlyPlayingMovie = movieName;
	m_movieHoldTime = minMovieLength;
	m_copyrightHoldTime = minCopyrightLength;
	m_elapsedMovieTime = timeGetTime();  // we're using time get time because legal wants actual "Seconds"

	m_videoBuffer = createVideoBuffer();
	if (	m_videoBuffer == nullptr ||
				!m_videoBuffer->allocate(	m_videoStream->width(),
													m_videoStream->height())
		)
	{
		stopMovie();
		return;
	}

}

//============================================================================
// Display::playMovie
//============================================================================

void Display::playMovie( AsciiString movieName)
{

	stopMovie();



	m_videoStream = TheVideoPlayer->open( movieName );

	if ( m_videoStream == nullptr )
	{
		return;
	}

	m_currentlyPlayingMovie = movieName;

	m_videoBuffer = createVideoBuffer();
	if (	m_videoBuffer == nullptr ||
				!m_videoBuffer->allocate(	m_videoStream->width(),
													m_videoStream->height())
		)
	{
		stopMovie();
		return;
	}

}

//============================================================================
// Display::stopMovie
//============================================================================

void Display::stopMovie()
{
#if defined(GX_CAMPAIGN_MOVIE_SKIP)
	CampaignMovieSkip::setEnabled(FALSE);
#endif
	delete m_videoBuffer;
	m_videoBuffer = nullptr;

	if ( m_videoStream )
	{
		m_videoStream->close();
		m_videoStream = nullptr;
	}

	if (!m_currentlyPlayingMovie.isEmpty()) {
		//TheScriptEngine->notifyOfCompletedVideo(m_currentlyPlayingMovie); // Removing this sync-error cause MDC
		m_currentlyPlayingMovie = AsciiString::TheEmptyString;
	}
	if(m_copyrightDisplayString)
	{
		TheDisplayStringManager->freeDisplayString(m_copyrightDisplayString);
		m_copyrightDisplayString = nullptr;
	}
	m_copyrightHoldTime = -1;
	m_movieHoldTime = -1;
}

//============================================================================
// Display::update
//============================================================================

void Display::update()
{
	if ( m_videoStream && m_videoBuffer )
	{
#if defined(GX_CAMPAIGN_MOVIE_SKIP)
		if (CampaignMovieSkip::consumeRequest())
		{
			stopMovie();
			return;
		}
#endif
		if ( m_videoStream->isFrameReady())
		{
			m_videoStream->frameDecompress();
			m_videoStream->frameRender( m_videoBuffer );
			if( m_videoStream->frameIndex() != m_videoStream->frameCount() - 1)
				m_videoStream->frameNext();
			else if( m_copyrightHoldTime >= 0 ||m_movieHoldTime >= 0 )
			{
				if( m_elapsedCopywriteTime == 0 && m_elapsedCopywriteTime >= 0)
				{
					//display the copyrighttext;
					deleteInstance(m_copyrightDisplayString);
					m_copyrightDisplayString = TheDisplayStringManager->newDisplayString();
					m_copyrightDisplayString->setText(TheGameText->fetch("GUI:EACopyright"));
					if (TheGlobalLanguageData && TheGlobalLanguageData->m_copyrightFont.name.isNotEmpty())
					{	FontDesc	*fontdesc=&TheGlobalLanguageData->m_copyrightFont;
						m_copyrightDisplayString->setFont(TheFontLibrary->getFont(fontdesc->name,
							TheGlobalLanguageData->adjustFontSize(fontdesc->size),
							fontdesc->bold));
					}
					else
						m_copyrightDisplayString->setFont(TheFontLibrary->getFont("Courier",
						TheGlobalLanguageData->adjustFontSize(12), TRUE));
					m_elapsedCopywriteTime = timeGetTime();
				}
				if(m_movieHoldTime + m_elapsedMovieTime < timeGetTime() &&
						m_copyrightHoldTime + m_elapsedCopywriteTime < timeGetTime())
				{
					m_movieHoldTime = -1;
					m_elapsedMovieTime = 0;
					m_elapsedCopywriteTime = 0;
					m_copyrightHoldTime = -1;
				}
			}
			else
			{
				stopMovie();
			}
		}
	}
}

//============================================================================
// Display::reset
//============================================================================

void Display::reset()
{
	//Remove letterbox border that may have been enabled by a script
	m_letterBoxFadeLevel = 0;
	m_letterBoxEnabled = FALSE;
	stopMovie();

	// Reset all views that need resetting
	for( View *v = m_viewList; v; v = v->getNextView() )
		v->reset();
}

//============================================================================
// Display::isMoviePlaying
//============================================================================

Bool Display::isMoviePlaying()
{
	return m_videoStream != nullptr && m_videoBuffer != nullptr;
}

#if defined(GX_CAMPAIGN_MOVIE_SKIP)
namespace
{
	const UnsignedInt HOLD_TIME_MS = 2000;
	const UnsignedInt HOLD_REWIND_MS = 220;
	const UnsignedInt FADE_TO_BLACK_MS = 250;
	const UnsignedInt FADE_FROM_BLACK_MS = 350;

	enum class SkipFade { None, Darkening, Covered, WaitingForScene, Revealing };
	SkipFade s_skipFade = SkipFade::None;
	UnsignedInt s_skipFadeStarted = 0;
	Bool s_campaignMovieSkipEnabled = FALSE;
	Bool s_scriptedScene = FALSE;
	Bool s_fastForwardScene = FALSE;
	Bool s_fastForwardHintPending = FALSE;
	Bool s_campaignMovieTouchHeld = FALSE;
	UnsignedInt s_campaignMovieTouchStarted = 0;
	UnsignedInt s_holdReleasedAt = 0;
	Real s_releasedHoldProgress = 0.0f;
	DisplayString *s_campaignMovieSkipHint = nullptr;

	Real timeFraction( UnsignedInt now, UnsignedInt started, UnsignedInt duration )
	{
		return MIN(1.0f, Real(now - started) / Real(duration));
	}

	Real smoothFade( Real fraction )
	{
		return fraction * fraction * (3.0f - 2.0f * fraction);
	}

	Bool isScriptedCampaignScene()
	{
		return TheDisplay && TheGameLogic && TheInGameUI && TheGlobalData &&
			TheGameLogic->getGameMode() == GAME_SINGLE_PLAYER &&
			!TheGameLogic->isLoadingMap() && !TheGameLogic->isGamePaused() &&
			!TheGlobalData->m_loadScreenRender && !TheInGameUI->getInputEnabled();
	}

	void clearSkipHint()
	{
		if (!s_campaignMovieSkipHint)
			return;
		TheDisplayStringManager->freeDisplayString(s_campaignMovieSkipHint);
		s_campaignMovieSkipHint = nullptr;
	}
}

Bool CampaignMovieSkip::isEnabled()
{
	return s_campaignMovieSkipEnabled || s_scriptedScene;
}

// GeneralsX @feature Codex 11/12/2026 Hold a finger for two seconds to skip a campaign video.
void CampaignMovieSkip::setEnabled( Bool enabled )
{
	s_campaignMovieSkipEnabled = enabled;
	s_campaignMovieTouchHeld = FALSE;
	s_releasedHoldProgress = 0.0f;
	if (!enabled)
		clearSkipHint();
}

void CampaignMovieSkip::setTouchHeld( Bool held )
{
	if (s_skipFade != SkipFade::None)
		return;

	const UnsignedInt now = timeGetTime();
	if (held && isEnabled())
	{
		s_campaignMovieTouchHeld = TRUE;
		s_campaignMovieTouchStarted = now;
		s_releasedHoldProgress = 0.0f;
	}
	else if (s_campaignMovieTouchHeld)
	{
		s_releasedHoldProgress = timeFraction(now, s_campaignMovieTouchStarted, HOLD_TIME_MS);
		s_holdReleasedAt = now;
		s_campaignMovieTouchHeld = FALSE;
	}
}

// GeneralsX @feature Codex 12/12/2026 Complete the fade before letting the current scene end.
Bool CampaignMovieSkip::consumeRequest()
{
	if (!isEnabled())
		return FALSE;

	if (s_skipFade == SkipFade::Covered)
	{
		s_skipFade = SkipFade::WaitingForScene;
		return TRUE;
	}

	const UnsignedInt now = timeGetTime();
	if (s_skipFade == SkipFade::None && s_campaignMovieTouchHeld &&
		now - s_campaignMovieTouchStarted >= HOLD_TIME_MS)
	{
		s_campaignMovieTouchHeld = FALSE;
		s_releasedHoldProgress = 0.0f;
		s_skipFade = SkipFade::Darkening;
		s_skipFadeStarted = now;
	}
	return FALSE;
}

// GeneralsX @feature Codex 12/12/2026 Advance scripted scenes until the map restores player control.
void CampaignMovieSkip::updateScriptedScene()
{
	const Bool scene = !s_campaignMovieSkipEnabled && isScriptedCampaignScene();
	if (scene != s_scriptedScene)
	{
		s_scriptedScene = scene;
		s_fastForwardScene = FALSE;
		s_fastForwardHintPending = FALSE;
		s_campaignMovieTouchHeld = FALSE;
		s_releasedHoldProgress = 0.0f;
		if (!isEnabled())
			clearSkipHint();
	}
	if (scene && !s_fastForwardScene && consumeRequest())
	{
		if (trySkipScriptedScene())
		{
			s_scriptedScene = FALSE;
			s_campaignMovieTouchHeld = FALSE;
			clearSkipHint();
			return;
		}
		s_fastForwardScene = TRUE;
		s_fastForwardHintPending = TRUE;
	}
}

Bool CampaignMovieSkip::isFastForwarding()
{
	return s_fastForwardScene && !s_campaignMovieSkipEnabled && isScriptedCampaignScene();
}

Bool CampaignMovieSkip::shouldOmitSceneRender()
{
	return isFastForwarding() && !s_fastForwardHintPending;
}

static void drawSkipHint( Bool skipping )
{
	const Int height = TheDisplay->getHeight();
	const Int width = TheDisplay->getWidth();
	if (!s_campaignMovieSkipHint)
	{
		s_campaignMovieSkipHint = TheDisplayStringManager->newDisplayString();
		Bool hasTranslation = FALSE;
		const UnicodeString text = TheGameText->fetch("GUI:CampaignMovieHoldToSkip", &hasTranslation);
		if (hasTranslation)
			s_campaignMovieSkipHint->setText(text);
		else
			s_campaignMovieSkipHint->setText(L"Hold for 2 seconds to skip");
		s_campaignMovieSkipHint->setFont(TheFontLibrary->getFont("Arial", MAX(14, height / 36), TRUE));
	}
	if (skipping)
		s_campaignMovieSkipHint->setText(L"Skipping...");

	Int textWidth, textHeight;
	s_campaignMovieSkipHint->getSize(&textWidth, &textHeight);
	const MobileSafeInsets insets = getMobileSafeInsets(width, height);
	const Int margin = MAX(8, height / 45);
	const Int padding = MAX(4, margin / 2);
	const Int barHeight = skipping ? 0 : MAX(3, height / 150);
	const Int x = width - insets.right - margin - textWidth - padding;
	const Int y = insets.top + margin + padding;
	const Int barY = y + textHeight + padding / 2;
	const UnsignedInt now = timeGetTime();
	Real progress = s_releasedHoldProgress * (1.0f - smoothFade(timeFraction(now, s_holdReleasedAt, HOLD_REWIND_MS)));
	if (s_campaignMovieTouchHeld)
		progress = timeFraction(now, s_campaignMovieTouchStarted, HOLD_TIME_MS);
	else if (s_skipFade == SkipFade::Darkening)
		progress = 1.0f;
	const Int filledWidth = Real(textWidth) * progress;
	TheDisplay->drawFillRect(x - padding, y - padding, textWidth + 2 * padding,
		barY + barHeight - y + 2 * padding, GameMakeColor(0, 0, 0, 200));
	s_campaignMovieSkipHint->draw(x, y, GameMakeColor(255, 255, 255, 255), 0, 0, 0);
	if (skipping)
		return;
	TheDisplay->drawFillRect(x, barY, textWidth, barHeight, GameMakeColor(100, 110, 125, 255));
	if (filledWidth > 0)
		TheDisplay->drawFillRect(x, barY, filledWidth, barHeight, GameMakeColor(235, 190, 86, 255));
}

void CampaignMovieSkip::drawHint()
{
	if (isEnabled() && (s_skipFade == SkipFade::None || s_skipFade == SkipFade::Darkening))
		drawSkipHint(FALSE);
}

void CampaignMovieSkip::drawTransition( Bool canReveal )
{
	if (s_skipFade == SkipFade::None)
		return;

	const UnsignedInt now = timeGetTime();
	if (canReveal && !isFastForwarding() &&
		(s_skipFade == SkipFade::WaitingForScene || (s_skipFade == SkipFade::Covered && !isEnabled())))
	{
		s_skipFade = SkipFade::Revealing;
		s_skipFadeStarted = now;
	}

	Real opacity = 1.0f;
	if (s_skipFade == SkipFade::Darkening)
	{
		opacity = smoothFade(timeFraction(now, s_skipFadeStarted, FADE_TO_BLACK_MS));
		if (opacity >= 1.0f)
			s_skipFade = SkipFade::Covered;
	}
	else if (s_skipFade == SkipFade::Revealing)
	{
		opacity = 1.0f - smoothFade(timeFraction(now, s_skipFadeStarted, FADE_FROM_BLACK_MS));
		if (opacity <= 0.0f)
			s_skipFade = SkipFade::None;
	}

	if (opacity > 0.0f)
		TheDisplay->drawFillRect(0, 0, TheDisplay->getWidth(), TheDisplay->getHeight(),
			GameMakeColor(0, 0, 0, UnsignedByte(255.0f * opacity)));
	if (s_fastForwardHintPending && s_skipFade == SkipFade::WaitingForScene)
	{
		drawSkipHint(TRUE);
		s_fastForwardHintPending = FALSE;
	}
}
#endif

//============================================================================
// Display::setDebugDisplayCallback
//============================================================================

void Display::setDebugDisplayCallback( DebugDisplayCallback *callback, void *userData )
{
	m_debugDisplayCallback = callback;
	m_debugDisplayUserData = userData;
}

//============================================================================
// Display::getDebugDisplayCallback
//============================================================================

Display::DebugDisplayCallback *Display::getDebugDisplayCallback()
{
	return m_debugDisplayCallback;
}

void Display::beginBatch()
{
	if (m_isBatching)
	{
		return;
	}
	m_isBatching = TRUE;
	onBeginBatch();
}

void Display::endBatch()
{
	if (!m_isBatching)
	{
		return;
	}
	onFlush();
	m_isBatching = FALSE;
	onEndBatch();
}

void Display::flush()
{
	if (m_isBatching)
	{
		onFlush();
	}
}
