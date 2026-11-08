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

// FILE: OptionsMenu.cpp //////////////////////////////////////////////////////////////////////////
// Author: Colin Day, October 2001
// Description: options menu window callbacks
///////////////////////////////////////////////////////////////////////////////////////////////////

// INCLUDES ///////////////////////////////////////////////////////////////////////////////////////
#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "gamespy/ghttp/ghttp.h"

#include "Common/AudioAffect.h"
#include "Common/AudioSettings.h"
#include "Common/GameAudio.h"
#include "Common/GameEngine.h"
#include "Common/OptionPreferences.h"
#include "Common/GameLOD.h"
#include "Common/Recorder.h"
#include "Common/Registry.h"
#include "Common/version.h"

#include "GameClient/ClientInstance.h"
#include "GameClient/GameClient.h"
#include "GameClient/InGameUI.h"
#include "GameClient/LookAtXlat.h"
#include "GameClient/WindowLayout.h"
#include "Common/FileSystem.h"
#include "GameClient/Gadget.h"
#include "GameClient/GadgetCheckBox.h"
#include "GameClient/GadgetPushButton.h"
#include "GameClient/GadgetStaticText.h"
#include "GameClient/GadgetTextEntry.h"
#include "GameClient/GadgetComboBox.h"
#include "GameClient/GadgetRadioButton.h"
#include "GameClient/GadgetSlider.h"
#include "GameClient/GameFont.h"

#include <map>
#include <algorithm>
#include <string>
#include <vector>
#include "GameClient/HeaderTemplate.h"
#include "GameClient/Shell.h"
#include "GameClient/KeyDefs.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/Mouse.h"
#include "GameClient/GameText.h"
#include "GameClient/Display.h"
#include "GameClient/IMEManager.h"
#include "GameClient/ShellHooks.h"
#include "GameClient/GUICallbacks.h"
#include "GameClient/GlobalLanguage.h"
#include "GameNetwork/FirewallHelper.h"
#include "GameNetwork/IPEnumeration.h"
#include "GameNetwork/GameSpyOverlay.h"
#include "GameNetwork/GameSpy/PeerDefs.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/ScriptEngine.h"
#include "WWDownload/Registry.h"
#include "GameClient/MessageBox.h"

#include "ww3d.h"
#include "texturefilter.h"

// This is for non-RC builds only!!!
#define VERBOSE_VERSION L"Release"



static NameKeyType		comboBoxOnlineIPID	= NAMEKEY_INVALID;
static GameWindow *		comboBoxOnlineIP		= nullptr;

static NameKeyType		comboBoxLANIPID	= NAMEKEY_INVALID;
static GameWindow *		comboBoxLANIP		= nullptr;

static NameKeyType    comboBoxAntiAliasingID   = NAMEKEY_INVALID;
static GameWindow *   comboBoxAntiAliasing     = nullptr;

static NameKeyType    comboBoxResolutionID      = NAMEKEY_INVALID;
static GameWindow *   comboBoxResolution       = nullptr;

static NameKeyType    comboBoxDetailID      = NAMEKEY_INVALID;
static GameWindow *   comboBoxDetail        = nullptr;

static NameKeyType		checkAlternateMouseID	= NAMEKEY_INVALID;
static GameWindow *		checkAlternateMouse		= nullptr;

static NameKeyType		checkRetaliationID	= NAMEKEY_INVALID;
static GameWindow *		checkRetaliation		= nullptr;

static NameKeyType		checkDoubleClickAttackMoveID	= NAMEKEY_INVALID;
static GameWindow *		checkDoubleClickAttackMove		= nullptr;

static NameKeyType		sliderScrollSpeedID	= NAMEKEY_INVALID;
static GameWindow *		sliderScrollSpeed		= nullptr;

static NameKeyType    checkLanguageFilterID = NAMEKEY_INVALID;
static GameWindow *   checkLanguageFilter   = nullptr;

static NameKeyType		checkUseCameraID		= NAMEKEY_INVALID;
static GameWindow *		checkUseCamera			= nullptr;

static NameKeyType		checkSaveCameraID		= NAMEKEY_INVALID;
static GameWindow *		checkSaveCamera			= nullptr;

static NameKeyType		checkSendDelayID		= NAMEKEY_INVALID;
static GameWindow *		checkSendDelay			= nullptr;

static NameKeyType		checkDrawAnchorID		= NAMEKEY_INVALID;
static GameWindow *		checkDrawAnchor			= nullptr;

static NameKeyType		checkMoveAnchorID		= NAMEKEY_INVALID;
static GameWindow *		checkMoveAnchor			= nullptr;

static NameKeyType		buttonFirewallRefreshID	= NAMEKEY_INVALID;
static GameWindow *		buttonFirewallRefresh		= nullptr;
//
//static NameKeyType    checkAudioHardwareID = NAMEKEY_INVALID;
//static GameWindow *   checkAudioHardware   = nullptr;
//
//static NameKeyType    checkAudioSurroundID = NAMEKEY_INVALID;
//static GameWindow *   checkAudioSurround   = nullptr;
////volume controls
//
static NameKeyType    sliderMusicVolumeID = NAMEKEY_INVALID;
static GameWindow *   sliderMusicVolume   = nullptr;

static NameKeyType    sliderSFXVolumeID = NAMEKEY_INVALID;
static GameWindow *   sliderSFXVolume   = nullptr;

static NameKeyType    sliderVoiceVolumeID = NAMEKEY_INVALID;
static GameWindow *   sliderVoiceVolume   = nullptr;

static NameKeyType    sliderGammaID = NAMEKEY_INVALID;
static GameWindow *   sliderGamma = nullptr;

//Advanced Options Screen
static NameKeyType    WinAdvancedDisplayID      = NAMEKEY_INVALID;
static GameWindow *   WinAdvancedDisplay				= nullptr;

static NameKeyType    ButtonAdvancedAcceptID      = NAMEKEY_INVALID;
static GameWindow *   ButtonAdvancedAccept				= nullptr;

static NameKeyType    ButtonAdvancedCancelID      = NAMEKEY_INVALID;
static GameWindow *   ButtonAdvancedCancel				= nullptr;

static NameKeyType    sliderTextureResolutionID = NAMEKEY_INVALID;
static GameWindow *   sliderTextureResolution = nullptr;

static NameKeyType    sliderParticleCapID = NAMEKEY_INVALID;
static GameWindow *   sliderParticleCap = nullptr;

static NameKeyType    check3DShadowsID = NAMEKEY_INVALID;
static GameWindow *   check3DShadows   = nullptr;

static NameKeyType    check2DShadowsID = NAMEKEY_INVALID;
static GameWindow *   check2DShadows   = nullptr;

static NameKeyType    checkCloudShadowsID = NAMEKEY_INVALID;
static GameWindow *   checkCloudShadows   = nullptr;

static NameKeyType    checkGroundLightingID = NAMEKEY_INVALID;
static GameWindow *   checkGroundLighting   = nullptr;

static NameKeyType    checkSmoothWaterID = NAMEKEY_INVALID;
static GameWindow *   checkSmoothWater   = nullptr;

static NameKeyType    checkBuildingOcclusionID = NAMEKEY_INVALID;
static GameWindow *   checkBuildingOcclusion   = nullptr;

static NameKeyType    checkPropsID = NAMEKEY_INVALID;
static GameWindow *   checkProps   = nullptr;

static NameKeyType    checkExtraAnimationsID = NAMEKEY_INVALID;
static GameWindow *   checkExtraAnimations   = nullptr;

static NameKeyType    checkNoDynamicLodID = NAMEKEY_INVALID;
static GameWindow *   checkNoDynamicLod   = nullptr;

static NameKeyType    checkUnlockFpsID = NAMEKEY_INVALID;
static GameWindow *   checkUnlockFps   = nullptr;

static NameKeyType    checkHeatEffectsID = NAMEKEY_INVALID;
static GameWindow *   checkHeatEffects   = nullptr;

/*

static NameKeyType    radioHighID = NAMEKEY_INVALID;
static GameWindow *   radioHigh   = nullptr;
static NameKeyType    radioMediumID = NAMEKEY_INVALID;
static GameWindow *   radioMedium   = nullptr;
static NameKeyType    radioLowID = NAMEKEY_INVALID;
static GameWindow *   radioLow   = nullptr;

*/

DisplaySettings oldDispSettings, newDispSettings;
Bool dispChanged = FALSE;
extern Int timer;
extern void DoResolutionDialog();
static Bool ignoreSelected = FALSE;
WindowLayout *OptionsLayout = nullptr;

static OptionPreferences *pref = nullptr;

static void setDefaults()
{
	constexpr const Bool ModifyDisplaySettings = FALSE;

	//-------------------------------------------------------------------------------------------------
	// provider type
//	GadgetCheckBoxSetChecked(checkAudioHardware, FALSE);

	//-------------------------------------------------------------------------------------------------
	// speaker type
//	GadgetCheckBoxSetChecked(checkAudioSurround, FALSE);

	//-------------------------------------------------------------------------------------------------
	// language filter
	GadgetCheckBoxSetChecked( checkLanguageFilter, TRUE );

	//-------------------------------------------------------------------------------------------------
	// send Delay
	GadgetCheckBoxSetChecked(checkSendDelay, FALSE);

	if constexpr (ModifyDisplaySettings)
	{
	//-------------------------------------------------------------------------------------------------
	// LOD
	if ((TheGameLogic->isInGame() == FALSE) || (TheGameLogic->isInShellGame() == TRUE))
	{
		GadgetComboBoxSetSelectedPos(comboBoxDetail, (Int)TheGameLODManager->getRecommendedStaticLODLevel());
	}

	//-------------------------------------------------------------------------------------------------
	// Resolution
	//Find index of 800x600 mode.
	if ((TheGameLogic->isInGame() == FALSE || TheGameLogic->isInShellGame() == TRUE) && !TheGameSpyInfo) {
		Int numResolutions = TheDisplay->getDisplayModeCount();
		Int defaultResIndex=0;
		for( Int i = 0; i < numResolutions; ++i )
		{	Int xres,yres,bitDepth;
			TheDisplay->getDisplayModeDescription(i,&xres,&yres,&bitDepth);
			if (xres == DEFAULT_DISPLAY_WIDTH && yres == DEFAULT_DISPLAY_HEIGHT)	//keep track of default mode in case we need it.
			{	defaultResIndex=i;
				break;
			}
		}
		GadgetComboBoxSetSelectedPos( comboBoxResolution, defaultResIndex );	//should be 800x600 (our lowest supported mode)
	}
	}

	//-------------------------------------------------------------------------------------------------
	// Mouse Mode
	GadgetCheckBoxSetChecked(checkAlternateMouse, FALSE);
	GadgetCheckBoxSetChecked(checkRetaliation, TRUE );
	GadgetCheckBoxSetChecked( checkDoubleClickAttackMove, FALSE );

	//-------------------------------------------------------------------------------------------------
//	// scroll speed val
	Int scrollPos = (Int)(TheGlobalData->m_keyboardDefaultScrollFactor*100.0f);
	GadgetSliderSetPosition( sliderScrollSpeed, scrollPos );


	Int valMin, valMax;

	//-------------------------------------------------------------------------------------------------
	// slider music volume
	GadgetSliderGetMinMax(sliderMusicVolume,&valMin, &valMax);
	GadgetSliderSetPosition(sliderMusicVolume,REAL_TO_INT(TheAudio->getAudioSettings()->m_defaultMusicVolume * 100.0f));

	//-------------------------------------------------------------------------------------------------
	// slider SFX volume
	GadgetSliderGetMinMax(sliderSFXVolume,&valMin, &valMax);
	Real maxVolume = MAX( TheAudio->getAudioSettings()->m_defaultSoundVolume, TheAudio->getAudioSettings()->m_default3DSoundVolume );
	GadgetSliderSetPosition( sliderSFXVolume, REAL_TO_INT( maxVolume * 100.0f ) );

	//-------------------------------------------------------------------------------------------------
	// slider Voice volume
	GadgetSliderGetMinMax(sliderVoiceVolume,&valMin, &valMax);
	GadgetSliderSetPosition(sliderVoiceVolume, REAL_TO_INT(TheAudio->getAudioSettings()->m_defaultSpeechVolume * 100.0f));

	//-------------------------------------------------------------------------------------------------
 	// slider Gamma
 	GadgetSliderGetMinMax(sliderGamma,&valMin, &valMax);
 	GadgetSliderSetPosition(sliderGamma, ((valMax - valMin) / 2 + valMin));

	if constexpr (ModifyDisplaySettings)
	{
	if ((TheGameLogic->isInGame() == FALSE) || (TheGameLogic->isInShellGame() == TRUE))
	{
		//-------------------------------------------------------------------------------------------------
		// Texture resolution slider
		//
		Int	txtFact=TheGameLODManager->getRecommendedTextureReduction();

		GadgetSliderSetPosition( sliderTextureResolution, 2-txtFact);

		//-------------------------------------------------------------------------------------------------
 		// 3D Shadows checkbox
		//
		GadgetCheckBoxSetChecked( check3DShadows, TheGlobalData->m_useShadowVolumes);

		//-------------------------------------------------------------------------------------------------
 		// 2D Shadows checkbox
		//
		GadgetCheckBoxSetChecked( check2DShadows, TheGlobalData->m_useShadowDecals);

		//-------------------------------------------------------------------------------------------------
 		// Cloud Shadows checkbox
		//
		GadgetCheckBoxSetChecked( checkCloudShadows, TheGlobalData->m_useCloudMap);

		//-------------------------------------------------------------------------------------------------
 		// Ground Lighting (lightmap) checkbox
		//
		GadgetCheckBoxSetChecked( checkGroundLighting, TheGlobalData->m_useLightMap);

		//-------------------------------------------------------------------------------------------------
 		// Smooth Water Border checkbox
		//
		GadgetCheckBoxSetChecked( checkSmoothWater, TheGlobalData->m_showSoftWaterEdge);

		//-------------------------------------------------------------------------------------------------
 		// Extra Animations (tree sway and buildups) checkbox
		//
		GadgetCheckBoxSetChecked( checkExtraAnimations, !TheGlobalData->m_useDrawModuleLOD);

		//-------------------------------------------------------------------------------------------------
 		// DisableDynamicLOD
		//
		GadgetCheckBoxSetChecked( checkNoDynamicLod, !TheGlobalData->m_enableDynamicLOD);

		//-------------------------------------------------------------------------------------------------
 		// Disable FPS Limit
		//
		GadgetCheckBoxSetChecked( checkUnlockFps, !TheGlobalData->m_useFpsLimit);

		//-------------------------------------------------------------------------------------------------
 		// Heat Effects
		//
		GadgetCheckBoxSetChecked( checkHeatEffects, TheGlobalData->m_useHeatEffects);

		//-------------------------------------------------------------------------------------------------
 		// Building Occlusion checkbox
		//
		GadgetCheckBoxSetChecked( checkBuildingOcclusion, TheGlobalData->m_enableBehindBuildingMarkers);

		//-------------------------------------------------------------------------------------------------
 		// Particle Cap slider
		//
		GadgetSliderSetPosition( sliderParticleCap, TheGlobalData->m_maxParticleCount);

		//-------------------------------------------------------------------------------------------------
 		// Trees and Shrubs
		//
		GadgetCheckBoxSetChecked( checkProps, TheGlobalData->m_useTrees);
	}
	}
}

static void saveOptions()
{
	Int index;
	Int val;
	//-------------------------------------------------------------------------------------------------
//	// provider type
//	Bool isChecked = GadgetCheckBoxIsChecked(checkAudioHardware);
//	TheAudio->setHardwareAccelerated(isChecked);
//	(*pref)["3DAudioProvider"] = TheAudio->getProviderName(TheAudio->getSelectedProvider());
//
	//-------------------------------------------------------------------------------------------------
//	// speaker type
	//	isChecked = GadgetCheckBoxIsChecked(checkAudioSurround);
	//	TheAudio->setSpeakerSurround(isChecked);
	//	(*pref)["SpeakerType"] = TheAudio->translateUnsignedIntToSpeakerType(TheAudio->getSpeakerType());
	//
	//-------------------------------------------------------------------------------------------------
	// language filter
	if( GadgetCheckBoxIsChecked( checkLanguageFilter ) )
	{
			//GadgetCheckBoxSetChecked( checkLanguageFilter, true);
			TheWritableGlobalData->m_languageFilterPref = true;
			(*pref)["LanguageFilter"] = "true";
	}
	else
	{
			//GadgetCheckBoxSetChecked( checkLanguageFilter, false);
			TheWritableGlobalData->m_languageFilterPref = false;
			(*pref)["LanguageFilter"] = "false";
	}

	//-------------------------------------------------------------------------------------------------
	// send Delay
	if (checkSendDelay && checkSendDelay->winGetEnabled())
	{
		TheWritableGlobalData->m_firewallSendDelay = GadgetCheckBoxIsChecked(checkSendDelay);
		if (TheGlobalData->m_firewallSendDelay) {
			(*pref)["SendDelay"] = "yes";
		} else {
			(*pref)["SendDelay"] = "no";
		}
	}

	//-------------------------------------------------------------------------------------------------
	// Custom game detail settings.
	GadgetComboBoxGetSelectedPos( comboBoxDetail, &index );
	if (index == STATIC_GAME_LOD_CUSTOM)
	{
 		//-------------------------------------------------------------------------------------------------
 		// Texture resolution slider
		{
		 		val = 2 - GadgetSliderGetPosition(sliderTextureResolution);

				AsciiString prefString;
				prefString.format("%d",val);
				(*pref)["TextureReduction"] = prefString;

				TheWritableGlobalData->m_textureReductionFactor = val;
				TheGameClient->setTextureLOD(val);
		}

		TheWritableGlobalData->m_useShadowVolumes = GadgetCheckBoxIsChecked( check3DShadows );
		(*pref)["UseShadowVolumes"] = TheWritableGlobalData->m_useShadowVolumes ? "yes" : "no";

		TheWritableGlobalData->m_useShadowDecals = GadgetCheckBoxIsChecked( check2DShadows );
		(*pref)["UseShadowDecals"] = TheWritableGlobalData->m_useShadowDecals ? "yes" : "no";

		TheWritableGlobalData->m_useCloudMap = GadgetCheckBoxIsChecked( checkCloudShadows );
		(*pref)["UseCloudMap"] = TheGlobalData->m_useCloudMap ? "yes" : "no";

		TheWritableGlobalData->m_useLightMap = GadgetCheckBoxIsChecked( checkGroundLighting );
		(*pref)["UseLightMap"] = TheGlobalData->m_useLightMap ? "yes" : "no";

		TheWritableGlobalData->m_showSoftWaterEdge = GadgetCheckBoxIsChecked( checkSmoothWater );
		(*pref)["ShowSoftWaterEdge"] = TheGlobalData->m_showSoftWaterEdge ? "yes" : "no";

		TheWritableGlobalData->m_useDrawModuleLOD = !GadgetCheckBoxIsChecked( checkExtraAnimations );
		TheWritableGlobalData->m_useTreeSway = !TheWritableGlobalData->m_useDrawModuleLOD;	//borrow same setting.
		(*pref)["ExtraAnimations"] = TheGlobalData->m_useDrawModuleLOD ? "no" : "yes";

		TheWritableGlobalData->m_enableDynamicLOD = !GadgetCheckBoxIsChecked( checkNoDynamicLod );
		(*pref)["DynamicLOD"] = TheGlobalData->m_enableDynamicLOD ? "yes" : "no";

		TheWritableGlobalData->m_useHeatEffects = GadgetCheckBoxIsChecked( checkHeatEffects );
		(*pref)["HeatEffects"] = TheGlobalData->m_useHeatEffects ? "yes" : "no";

		// Never write this out
		//TheWritableGlobalData->m_useFpsLimit = !GadgetCheckBoxIsChecked( checkUnlockFps );
		//(*pref)["FPSLimit"] = TheGlobalData->m_useFpsLimit ? "yes" : "no";

		TheWritableGlobalData->m_enableBehindBuildingMarkers = GadgetCheckBoxIsChecked( checkBuildingOcclusion );
		(*pref)["BuildingOcclusion"] = TheWritableGlobalData->m_enableBehindBuildingMarkers ? "yes" : "no";

		TheWritableGlobalData->m_useTrees = GadgetCheckBoxIsChecked( checkProps);
		(*pref)["ShowTrees"] = TheWritableGlobalData->m_useTrees ? "yes" : "no";

 		//-------------------------------------------------------------------------------------------------
		// Particle Cap slider
		{
				AsciiString prefString;

		 		val = GadgetSliderGetPosition(sliderParticleCap);

				prefString.format("%d",val);
				(*pref)["MaxParticleCount"] = prefString;

				TheWritableGlobalData->m_maxParticleCount = val;
		}
	}

	//-------------------------------------------------------------------------------------------------
	// LOD
	if (comboBoxDetail && comboBoxDetail->winGetEnabled())
	{
		GadgetComboBoxGetSelectedPos( comboBoxDetail, &index );
		const Bool levelChanged = TheGameLODManager->setStaticLODLevel((StaticGameLODLevel)index);

		if (levelChanged)
			(*pref)["StaticGameLOD"] = TheGameLODManager->getStaticGameLODLevelName(TheGameLODManager->getStaticLODLevel());
	}

	//-------------------------------------------------------------------------------------------------
	// IP address
	if (comboBoxLANIP && comboBoxLANIP->winGetEnabled())
	{
		UnsignedInt ip;
		GadgetComboBoxGetSelectedPos(comboBoxLANIP, &index);
		if (index>=0 && TheGlobalData)
		{
			// GeneralsX @bugfix BenderAI 12/02/2026 - Cast via uintptr_t for 64-bit
			ip = static_cast<UnsignedInt>(reinterpret_cast<uintptr_t>(GadgetComboBoxGetItemData(comboBoxLANIP, index)));
			TheWritableGlobalData->m_defaultIP = ip;
			pref->setLANIPAddress(ip);
		}
	}

	if (comboBoxOnlineIP && comboBoxOnlineIP->winGetEnabled())
	{
		UnsignedInt ip;
		GadgetComboBoxGetSelectedPos(comboBoxOnlineIP, &index);
		if (index>=0)
		{
			// GeneralsX @bugfix BenderAI 12/02/2026 - Cast via uintptr_t for 64-bit
			ip = static_cast<UnsignedInt>(reinterpret_cast<uintptr_t>(GadgetComboBoxGetItemData(comboBoxOnlineIP, index)));
			pref->setOnlineIPAddress(ip);
		}
	}

	//-------------------------------------------------------------------------------------------------
	// HTTP Proxy
	GameWindow *textEntryHTTPProxy = TheWindowManager->winGetWindowFromId(nullptr, NAMEKEY("OptionsMenu.wnd:TextEntryHTTPProxy"));
	if (textEntryHTTPProxy && textEntryHTTPProxy->winGetEnabled())
	{
		UnicodeString uStr = GadgetTextEntryGetText(textEntryHTTPProxy);
		AsciiString aStr;
		aStr.translate(uStr);
		SetStringInRegistry("", "Proxy", aStr.str());
		ghttpSetProxy(aStr.str());
	}

	//-------------------------------------------------------------------------------------------------
	// Firewall Port Override
	GameWindow *textEntryFirewallPortOverride = TheWindowManager->winGetWindowFromId(nullptr, NAMEKEY("OptionsMenu.wnd:TextEntryFirewallPortOverride"));
	if (textEntryFirewallPortOverride && textEntryFirewallPortOverride->winGetEnabled())
	{
		UnicodeString uStr = GadgetTextEntryGetText(textEntryFirewallPortOverride);
		AsciiString aStr;
		aStr.translate(uStr);
		Int portOverride = atoi(aStr.str());
		if (portOverride < 0 || portOverride > 65535)
			portOverride = 0;
		if (TheGlobalData->m_firewallPortOverride != portOverride)
		{	TheWritableGlobalData->m_firewallPortOverride = portOverride;
		    aStr.format("%d", portOverride);
			(*pref)["FirewallPortOverride"] = aStr;
		}
	}

	//-------------------------------------------------------------------------------------------------
	// antialiasing
  GadgetComboBoxGetSelectedPos(comboBoxAntiAliasing, &index);
#if defined(__ANDROID__)
	// Off / MSAA 2x / MSAA 4x / FXAA, done by the GLES backend and applied at once
	if( index >= 0 )
	{
		const Int msaaSamples = ( index == 1 ) ? 2 : ( index == 2 ) ? 4 : 0;
		const Bool fxaa = ( index == 3 );
		AsciiString prefString;
		if( fxaa )
			prefString = OptionPreferences::MobileAntiAliasingFxaa;
		else
			prefString.format( "%d", msaaSamples );
		(*pref)["AntiAliasing"] = prefString;
		WW3D::Set_Backend_Anti_Aliasing( msaaSamples, fxaa );
	}
#else
  if( index >= 0 )
  {
		Int mode = WW3D::MULTISAMPLE_MODE_NONE;

		// TheSuperHackers @info We are converting comboBox entry position to MultiSampleModeEnum values
		index = clamp((int)OptionPreferences::AntiAliasingMode_OFF, index, (int)OptionPreferences::AntiAliasingMode_MSAA_8X);
		mode = (index > 0) ? 1 << index : 0;

		TheWritableGlobalData->m_antiAliasLevel = mode;
    AsciiString prefString;
		prefString.format("%d", mode);
		(*pref)["AntiAliasing"] = prefString;
  }
#endif

	//-------------------------------------------------------------------------------------------------
	// texture filter mode
	val = pref->getTextureFilterMode();
	if (val >= 0)
	{
		val = clamp((int)TextureFilterClass::TEXTURE_FILTER_NONE, val, (int)TextureFilterClass::TEXTURE_FILTER_ANISOTROPIC);

		TheWritableGlobalData->m_textureFilteringMode = val;
		AsciiString prefString;
		prefString = TextureFilterClass::TextureFilterModeString[val];
		(*pref)["TextureFilter"] = prefString;
	}

	//-------------------------------------------------------------------------------------------------
	// anisotropy level
	val = pref->getTextureAnisotropyLevel();
	if (val >= 0)
	{
		val = clamp((int)TextureFilterClass::TEXTURE_FILTER_ANISOTROPIC_2X, val, (int)TextureFilterClass::TEXTURE_FILTER_ANISOTROPIC_16X);

		TheWritableGlobalData->m_textureAnisotropyLevel = val;
		AsciiString prefString;
		prefString.format("%d", val);
		(*pref)["AnisotropyLevel"] = prefString;
	}

	//-------------------------------------------------------------------------------------------------
	// mouse mode
	TheWritableGlobalData->m_useAlternateMouse = GadgetCheckBoxIsChecked(checkAlternateMouse);
	(*pref)["UseAlternateMouse"] = TheWritableGlobalData->m_useAlternateMouse ? "yes" : "no";

	TheWritableGlobalData->m_clientRetaliationModeEnabled = GadgetCheckBoxIsChecked(checkRetaliation);
	(*pref)["Retaliation"] = TheWritableGlobalData->m_clientRetaliationModeEnabled? "yes" : "no";

	TheWritableGlobalData->m_doubleClickAttackMove = GadgetCheckBoxIsChecked( checkDoubleClickAttackMove );
	(*pref)["UseDoubleClickAttackMove"] = TheWritableGlobalData->m_doubleClickAttackMove ? "yes" : "no";

	// TheSuperHackers @todo Add combo box ?
	{
		CursorCaptureMode mode = pref->getCursorCaptureMode();
		(*pref)["CursorCaptureEnabledInWindowedGame"] = (mode & CursorCaptureMode_EnabledInWindowedGame) ? "yes" : "no";
		(*pref)["CursorCaptureEnabledInWindowedMenu"] = (mode & CursorCaptureMode_EnabledInWindowedMenu) ? "yes" : "no";
		(*pref)["CursorCaptureEnabledInFullscreenGame"] = (mode & CursorCaptureMode_EnabledInFullscreenGame) ? "yes" : "no";
		(*pref)["CursorCaptureEnabledInFullscreenMenu"] = (mode & CursorCaptureMode_EnabledInFullscreenMenu) ? "yes" : "no";
		TheMouse->setCursorCaptureMode(mode);
	}

	// TheSuperHackers @todo Add combo box ?
	{
		ScreenEdgeScrollMode mode = pref->getScreenEdgeScrollMode();
		(*pref)["ScreenEdgeScrollEnabledInWindowedApp"] = (mode & ScreenEdgeScrollMode_EnabledInWindowedApp) ? "yes" : "no";
		(*pref)["ScreenEdgeScrollEnabledInFullscreenApp"] = (mode & ScreenEdgeScrollMode_EnabledInFullscreenApp) ? "yes" : "no";
		TheLookAtTranslator->setScreenEdgeScrollMode(mode);
	}

	// TheSuperHackers @todo Add checkbox ?
	{
		Bool enabled = pref->getPlayerObserverEnabled();
		(*pref)["PlayerObserverEnabled"] = enabled ? "yes" : "no";
		TheWritableGlobalData->m_enablePlayerObserver = enabled;
	}

	// TheSuperHackers @todo Add checkbox ?
	{
		Bool enabled = pref->getArchiveReplaysEnabled();
		(*pref)["ArchiveReplays"] = enabled ? "yes" : "no";
		TheRecorder->setArchiveEnabled(enabled);
	}

	//-------------------------------------------------------------------------------------------------
	// scroll speed val
	val = GadgetSliderGetPosition(sliderScrollSpeed);
	if(val > 0)
	{
		TheWritableGlobalData->m_keyboardScrollFactor = val/100.0f;
		DEBUG_LOG(("Scroll Speed val %d, keyboard scroll factor %f", val, TheGlobalData->m_keyboardScrollFactor));
		AsciiString prefString;
		prefString.format("%d", val);
		(*pref)["ScrollFactor"] = prefString;
	}

	//-------------------------------------------------------------------------------------------------
	// draw scroll anchor
	{
		if( TheInGameUI->getDrawRMBScrollAnchor() )
				(*pref)["DrawScrollAnchor"] = "yes";
		else
				(*pref)["DrawScrollAnchor"] = "no";
	}

	//-------------------------------------------------------------------------------------------------
	// move scroll anchor
	{
		if( TheInGameUI->getMoveRMBScrollAnchor() )
				(*pref)["MoveScrollAnchor"] = "yes";
		else
				(*pref)["MoveScrollAnchor"] = "no";
	}

	//-------------------------------------------------------------------------------------------------
	// slider music volume
	val = GadgetSliderGetPosition(sliderMusicVolume);
	if(val != -1)
	{
    AsciiString prefString;
    prefString.format("%d", val);
    (*pref)["MusicVolume"] = prefString;
    TheAudio->setVolume(val / 100.0f, (AudioAffect) (AudioAffect_Music | AudioAffect_SystemSetting));
	}

	//-------------------------------------------------------------------------------------------------
	// slider SFX volume
	val = GadgetSliderGetPosition(sliderSFXVolume);
	if(val != -1)
	{
		//Both 2D and 3D sound effects are sharing the same slider. However, there is a
		//relative slider that gets applied to one of these values to lower that sound volume.
		Real sound2DVolume = val / 100.0f;
		Real sound3DVolume = val / 100.0f;
		Real relative2DVolume = TheAudio->getAudioSettings()->m_relative2DVolume;
		relative2DVolume = MIN( 1.0f, MAX( -1.0, relative2DVolume ) );
		if( relative2DVolume < 0.0f )
		{
			//Lower the 2D volume
			sound2DVolume *= 1.0f + relative2DVolume;
		}
		else
		{
			//Lower the 3D volume
			sound3DVolume *= 1.0f - relative2DVolume;
		}

		//Apply the sound volumes in the audio system now.
    TheAudio->setVolume( sound2DVolume, (AudioAffect) (AudioAffect_Sound | AudioAffect_SystemSetting) );
		TheAudio->setVolume( sound3DVolume, (AudioAffect) (AudioAffect_Sound3D | AudioAffect_SystemSetting) );

		//Save the settings in the options.ini.
    AsciiString prefString;
    prefString.format("%d", REAL_TO_INT( sound2DVolume * 100.0f ) );
    (*pref)["SFXVolume"] = prefString;
    prefString.format("%d", REAL_TO_INT( sound3DVolume * 100.0f ) );
		(*pref)["SFX3DVolume"] = prefString;
	}

	//-------------------------------------------------------------------------------------------------
	// slider Voice volume
	val = GadgetSliderGetPosition(sliderVoiceVolume);
	if(val != -1)
	{
    AsciiString prefString;
    prefString.format("%d", val);
    (*pref)["VoiceVolume"] = prefString;
    TheAudio->setVolume(val / 100.0f, (AudioAffect) (AudioAffect_Speech | AudioAffect_SystemSetting));
	}

	//-------------------------------------------------------------------------------------------------
	// Money tick volume
	// TheSuperHackers @todo Add options slider ?
	{
		val = pref->getMoneyTransactionVolume();
		AsciiString prefString;
		prefString.format("%d", val);
		(*pref)["MoneyTransactionVolume"] = prefString;
		TheAudio->friend_getAudioSettings()->m_preferredMoneyTransactionVolume = val / 100.0f;
	}

 	//-------------------------------------------------------------------------------------------------
 	// slider Gamma
 	val = GadgetSliderGetPosition(sliderGamma);
 	if(val != -1)
 	{
		Real gammaval=1.0f;
		//generate a value between 0.6 and 2.0.
		if (val < 50)
		{	//darker gamma
			if (val <= 0)
				gammaval = 0.6f;
			else
				gammaval=1.0f-(0.4f) * (Real)(50-val)/50.0f;
		}
		else
		if (val > 50)
			gammaval=1.0f+(1.0f) * (Real)(val-50)/50.0f;

 		AsciiString prefString;
 		prefString.format("%d", val);
 		(*pref)["Gamma"] = prefString;

		if (TheGlobalData->m_displayGamma != gammaval)
		{	TheWritableGlobalData->m_displayGamma = gammaval;
			TheDisplay->setGamma(TheGlobalData->m_displayGamma,0.0f, 1.0f, FALSE);
		}
 	}

	//-------------------------------------------------------------------------------------------------
	// Set Network Latency Font Size
	val = pref->getNetworkLatencyFontSize();
	if (val >= 0)
	{
		AsciiString prefString;
		prefString.format("%d", val);
		(*pref)["NetworkLatencyFontSize"] = prefString;
		TheInGameUI->refreshNetworkLatencyResources();
	}

	//-------------------------------------------------------------------------------------------------
	// Set Render FPS Font Size
	val = pref->getRenderFpsFontSize();
	if (val >= 0)
	{
		AsciiString prefString;
		prefString.format("%d", val);
		(*pref)["RenderFpsFontSize"] = prefString;
		TheInGameUI->refreshRenderFpsResources();
	}

	//-------------------------------------------------------------------------------------------------
	// Set System Time Font Size
	val = pref->getSystemTimeFontSize(); // TheSuperHackers @todo replace with options input when applicable
	if (val >= 0)
	{
		AsciiString prefString;
		prefString.format("%d", val);
		(*pref)["SystemTimeFontSize"] = prefString;
		TheInGameUI->refreshSystemTimeResources();
	}

	//-------------------------------------------------------------------------------------------------
	// Set Game Time Font Size
	val = pref->getGameTimeFontSize(); // TheSuperHackers @todo replace with options input when applicable
	if (val >= 0)
	{
		AsciiString prefString;
		prefString.format("%d", val);
		(*pref)["GameTimeFontSize"] = prefString;
		TheInGameUI->refreshGameTimeResources();
	}

	//-------------------------------------------------------------------------------------------------
	// Set Player Info List Font Size
	val = pref->getPlayerInfoListFontSize();
	if (val >= 0)
	{
		AsciiString prefString;
		prefString.format("%d", val);
		(*pref)["PlayerInfoListFontSize"] = prefString;
		TheInGameUI->refreshPlayerInfoListResources();
	}

	//-------------------------------------------------------------------------------------------------
	// Set User Font Scaling Percentage
	val = pref->getResolutionFontAdjustment() * 100.0f; // TheSuperHackers @todo replace with options input when applicable
	if (val >= 0 || val == -100)
	{
		AsciiString prefString;
		prefString.format("%d", REAL_TO_INT( val ) );
		(*pref)["ResolutionFontAdjustment"] = prefString;
		TheGlobalLanguageData->m_userResolutionFontSizeAdjustment = (Real)val / 100.0f;
	}

	//-------------------------------------------------------------------------------------------------
	// Set Money Per Minute
	{
		Bool show = pref->getShowMoneyPerMinute();
		AsciiString prefString;
		prefString = show ? "yes" : "no";
		(*pref)["ShowMoneyPerMinute"] = prefString;
		TheWritableGlobalData->m_showMoneyPerMinute = show;
	}

	//-------------------------------------------------------------------------------------------------
	// Resolution
	//
	// TheSuperHackers @bugfix xezon 12/06/2025 Now performs the resolution change at the very end of
	// processing all the options. This is necessary, because recreating the Shell will destroy the
	// Options Menu and therefore prevent any further ui gadget interactions afterwards.

	GadgetComboBoxGetSelectedPos( comboBoxResolution, &index );
	Int xres, yres, bitDepth;

	oldDispSettings.xRes = TheDisplay->getWidth();
	oldDispSettings.yRes = TheDisplay->getHeight();
	oldDispSettings.bitDepth = TheDisplay->getBitDepth();
	oldDispSettings.windowed = TheDisplay->getWindowed();

	if (comboBoxResolution && comboBoxResolution->winGetEnabled() && index < TheDisplay->getDisplayModeCount() && index >= 0)
	{
		TheDisplay->getDisplayModeDescription(index,&xres,&yres,&bitDepth);
		if (TheGlobalData->m_xResolution != xres || TheGlobalData->m_yResolution != yres)
		{
			if (TheDisplay->setDisplayMode(xres,yres,bitDepth,TheDisplay->getWindowed()))
			{
				dispChanged = TRUE;
				TheWritableGlobalData->m_xResolution = xres;
				TheWritableGlobalData->m_yResolution = yres;

				TheHeaderTemplateManager->onResolutionChanged();
				TheMouse->onResolutionChanged();

				//Save new settings for a dialog box confirmation after options are accepted
				newDispSettings.xRes = xres;
				newDispSettings.yRes = yres;
				newDispSettings.bitDepth = bitDepth;
				newDispSettings.windowed = TheDisplay->getWindowed();

				AsciiString prefString;
				prefString.format("%d %d", xres, yres );
				(*pref)["Resolution"] = prefString;

				TheShell->recreateWindowLayouts();

				TheInGameUI->recreateControlBar();
				TheInGameUI->refreshCustomUiResources();

				// TheSuperHackers @info Only update the camera limits and set the zoom to max to not interfere with the scripted camera on the shellmap
				// The tactical view gets reset at game start, this is here so the shell map looks correct once the resolution is adjusted
				TheTacticalView->setCameraHeightAboveGroundLimitsToDefault();
				TheTacticalView->setZoomToMax();
			}
		}
	}

	// MUST NEVER ADD ANOTHER OPTION HERE AT THE END !
}

static void DestroyOptionsLayout() {

	SignalUIInteraction(SHELL_SCRIPT_HOOK_OPTIONS_CLOSED);

	TheShell->destroyOptionsLayout();
	OptionsLayout = nullptr;
}

static void showAdvancedOptions()
{
	WinAdvancedDisplay->winHide(FALSE);
}

static void acceptAdvancedOptions()
{
	WinAdvancedDisplay->winHide(TRUE);
}

static void cancelAdvancedOptions()
{
	//restore the detail selection back to initial state
	GadgetComboBoxSetSelectedPos(comboBoxDetail, (Int)TheGameLODManager->getStaticLODLevel());

	WinAdvancedDisplay->winHide(TRUE);
}

// TheSuperHackers @tweak Now prints additional version information in the version label.
static void initLabelVersion()
{
	NameKeyType versionID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:LabelVersion" );
	GameWindow *labelVersion = TheWindowManager->winGetWindowFromId( nullptr, versionID );

	if (labelVersion)
	{
		if (TheVersion && TheGlobalData)
		{
			UnicodeString text = TheVersion->getUnicodeProductVersionHashString();
			GadgetStaticTextSetText( labelVersion, text );
		}
		else
		{
			labelVersion->winHide( TRUE );
		}
	}
}

//-------------------------------------------------------------------------------------------------
/** Initialize the options menu */
//-------------------------------------------------------------------------------------------------
#if defined(__ANDROID__)
//-------------------------------------------------------------------------------------------------
// Touch layout: the stock window shows all four option groups at once, crammed
// together. Here tabs left of the window pick one group (display / audio /
// controls / network), the group moves to the top-left of the window, and the
// action buttons stand in a column in its bottom-right corner.
//-------------------------------------------------------------------------------------------------
static const Int OPTIONS_TAB_COUNT = 4;

struct OptionsTabGroup
{
	const char *header;        ///< group parent; its top-row static text names the tab
	const char *windows[ 5 ];  ///< windows shown with the group, nullptr-terminated
	Real dx, dy;               ///< move to the display group's corner, in WND (800x600) units
};

static const OptionsTabGroup optionsTabGroups[ OPTIONS_TAB_COUNT ] =
{
	{ "VideoParent",   { "VideoParent", nullptr },                                          0.0f,    0.0f },
	{ "AudioParent",   { "AudioParent", "SliderMusicVolume", "SliderSFXVolume", nullptr }, -240.0f,  0.0f },
	{ "ScrollParent",  { "ScrollParent", nullptr },                                         0.0f, -203.0f },
	{ "NetworkParent", { "NetworkParent", nullptr },                                        0.0f, -330.0f },
};

static NameKeyType optionsTabID[ OPTIONS_TAB_COUNT ] = { NAMEKEY_INVALID, NAMEKEY_INVALID, NAMEKEY_INVALID, NAMEKEY_INVALID };
static Int optionsActiveTab = 0;

// The whole window (tabs included) is scaled uniformly to fit inside the shell
// frame the main menu sits in (its line is at about 40..759 x 40..559 of 800x600).
// Every window is placed from its stock screen rect through one transform, so
// reopening the window or switching tabs never drifts.
struct OptionsHomeRect { Int x, y, w, h; };
static GameWindow *optionsLayoutRoot = nullptr;           ///< OptionsMenuParent the rects belong to
static std::map<GameWindow *, OptionsHomeRect> optionsHome;
static Real optionsScale = 1.0f;
static Int optionsHeaderCrop[ OPTIONS_TAB_COUNT ] = { 0, 0, 0, 0 };   ///< stock px cut off each group's top (its title)
static ICoord2D optionsHomeOrigin;   ///< stock screen top-left of the window frame
static ICoord2D optionsOrigin;       ///< its new screen top-left

static GameWindow *findOptionsWindow( const char *name )
{
	AsciiString fullName;
	fullName.format( "OptionsMenu.wnd:%s", name );
	return TheWindowManager->winGetWindowFromId( nullptr, TheNameKeyGenerator->nameToKey( fullName ) );
}

static void captureOptionsHome( GameWindow *win )
{
	for( ; win; win = win->winGetNext() )
	{
		OptionsHomeRect r;
		win->winGetScreenPosition( &r.x, &r.y );
		win->winGetSize( &r.w, &r.h );
		optionsHome[ win ] = r;
		captureOptionsHome( win->winGetChild() );
	}
}

static void setOptionsScreenRect( GameWindow *win, Int x, Int y, Int w, Int h )
{
	Int px = 0, py = 0;
	if( GameWindow *parent = win->winGetParent() )
		parent->winGetScreenPosition( &px, &py );
	win->winSetPosition( x - px, y - py );
	win->winSetSize( w, h );
}

// place a window from its stock rect, optionally moved by (dx, dy) stock pixels
static void placeOptionsWindow( GameWindow *win, Int dx = 0, Int dy = 0 )
{
	std::map<GameWindow *, OptionsHomeRect>::iterator it = optionsHome.find( win );
	if( it == optionsHome.end() )
		return;
	const OptionsHomeRect &r = it->second;
	setOptionsScreenRect( win,
		optionsOrigin.x + (Int)( ( r.x + dx - optionsHomeOrigin.x ) * optionsScale ),
		optionsOrigin.y + (Int)( ( r.y + dy - optionsHomeOrigin.y ) * optionsScale ),
		(Int)( r.w * optionsScale ), (Int)( r.h * optionsScale ) );
}

static void placeOptionsTree( GameWindow *win )
{
	for( ; win; win = win->winGetNext() )
	{
		placeOptionsWindow( win );
		placeOptionsTree( win->winGetChild() );
	}
}

static void showOptionsTab( Int tab )
{
	const Real sx = (Real)TheDisplay->getWidth() / 800.0f;
	const Real sy = (Real)TheDisplay->getHeight() / 600.0f;
	optionsActiveTab = tab;
	for( Int g = 0; g < OPTIONS_TAB_COUNT; ++g )
	{
		const OptionsTabGroup &group = optionsTabGroups[ g ];
		for( Int i = 0; group.windows[ i ]; ++i )
		{
			GameWindow *win = findOptionsWindow( group.windows[ i ] );
			if( !win )
				continue;
			if( g == tab )
				placeOptionsWindow( win, (Int)( group.dx * sx ), (Int)( group.dy * sy ) - optionsHeaderCrop[ g ] );
			else
				placeOptionsWindow( win );
			win->winHide( g != tab );
		}
	}
}

// the group's title: the static text on its parent's top row
static GameWindow *findOptionsGroupHeader( const char *parentName )
{
	GameWindow *parent = findOptionsWindow( parentName );
	if( !parent )
		return nullptr;
	for( GameWindow *child = parent->winGetChild(); child; child = child->winGetNext() )
	{
		Int x, y;
		child->winGetPosition( &x, &y );
		if( BitIsSet( child->winGetStyle(), GWS_STATIC_TEXT ) && y <= 2 )
			return child;
	}
	return nullptr;
}

// Finger-sized combo boxes: their font as big as the labels', the boxes 1.5x
// taller (growOptionsCombos). Fonts are compared on screen: the WND point sizes
// are scaled to the resolution when the window is loaded.
static const char *const optionsComboNames[] = { "ComboBoxResolution", "ComboBoxDetail", "ComboBoxAntiAliasing", "ComboBoxOnlineIP", "ComboBoxIP" };
static const Int OPTIONS_COMBO_COUNT = sizeof( optionsComboNames ) / sizeof( optionsComboNames[ 0 ] );

// win's font face at the size of like's font
static void setOptionsWindowFontSize( GameWindow *win, GameWindow *like )
{
	GameFont *font = win ? win->winGetFont() : nullptr;
	const GameFont *likeFont = like ? like->winGetFont() : nullptr;
	if( !font || !likeFont || font->pointSize == likeFont->pointSize )
		return;
	if( GameFont *sized = TheFontLibrary->getFont( font->nameString, likeFont->pointSize, font->bold ) )
		win->winSetFont( sized );
}

// an unnamed static text of the parent, by its label
static GameWindow *findOptionsStaticText( const char *parentName, const char *label )
{
	GameWindow *parent = findOptionsWindow( parentName );
	for( GameWindow *child = parent ? parent->winGetChild() : nullptr; child; child = child->winGetNext() )
	{
		if( BitIsSet( child->winGetStyle(), GWS_STATIC_TEXT ) && child->winGetInstanceData()->m_textLabelString == label )
			return child;
	}
	return nullptr;
}

// the window title, "OPTIONS"
static GameWindow *findOptionsTitle()
{
	return findOptionsStaticText( "OptionsMenuParentOld", "GUI:Options" );
}

// The stock window hides its anti-aliasing list (label and combo box lie over
// the brightness slider). On Android it is the backend's MSAA/FXAA: in stock
// rects, put the label under the slider and the combo box under the label,
// spaced like resolution's, and grow the display group to hold them.
static void placeOptionsAntiAliasing()
{
	GameWindow *video = findOptionsWindow( "VideoParent" );
	GameWindow *label = findOptionsStaticText( "VideoParent", "GUI:AntiAliasing" );
	GameWindow *combo = findOptionsWindow( "ComboBoxAntiAliasing" );
	GameWindow *slider = findOptionsWindow( "SliderGamma" );
	GameWindow *sliderLabel = findOptionsWindow( "GammaLabel" );
	GameWindow *resLabel = findOptionsWindow( "ResolutionLabel" );
	GameWindow *resCombo = findOptionsWindow( "ComboBoxResolution" );
	GameWindow *detailCombo = findOptionsWindow( "ComboBoxDetail" );
	GameWindow *const needed[] = { video, label, combo, slider, sliderLabel, resLabel, resCombo, detailCombo };
	for( Int i = 0; i < (Int)( sizeof( needed ) / sizeof( needed[ 0 ] ) ); ++i )
	{
		if( !needed[ i ] || optionsHome.find( needed[ i ] ) == optionsHome.end() )
			return;
	}
	OptionsHomeRect &vr = optionsHome[ video ];
	const OptionsHomeRect &sr = optionsHome[ slider ];
	const OptionsHomeRect &slr = optionsHome[ sliderLabel ];
	const OptionsHomeRect &rlr = optionsHome[ resLabel ];
	const OptionsHomeRect &rcr = optionsHome[ resCombo ];
	const Int bottomMargin = vr.y + vr.h - ( sr.y + sr.h );
	const Int labelToCombo = rcr.y - ( rlr.y + rlr.h );
	const OptionsHomeRect &dcr = optionsHome[ detailCombo ];
	const Int controlToLabel = slr.y - ( dcr.y + dcr.h );   // detail's combo box to brightness's label

	OptionsHomeRect &lr = optionsHome[ label ];
	lr.x = slr.x;
	lr.y = sr.y + sr.h + MAX( 0, controlToLabel );
	lr.w = slr.w;
	lr.h = slr.h;
	OptionsHomeRect &cr = optionsHome[ combo ];
	cr.x = rcr.x;
	cr.y = lr.y + lr.h + labelToCombo;
	cr.w = rcr.w;
	cr.h = rcr.h;
	vr.h = cr.y + cr.h + bottomMargin - vr.y;
}

// before the combo boxes are filled: a list row takes its height from the font
// when the entry is added
static void setOptionsTouchFonts()
{
	GameWindow *label = findOptionsWindow( "ResolutionLabel" );   // Arial 14, the combo boxes' 10
	for( Int c = 0; c < OPTIONS_COMBO_COUNT; ++c )
		setOptionsWindowFontSize( findOptionsWindow( optionsComboNames[ c ] ), label );
	// the title (Generals 20) at the buttons' size (Generals 15): 3/4
	setOptionsWindowFontSize( findOptionsTitle(), findOptionsWindow( "ButtonBack" ) );
}

static void shiftOptionsHome( GameWindow *win, Int dy )
{
	std::map<GameWindow *, OptionsHomeRect>::iterator it = optionsHome.find( win );
	if( it != optionsHome.end() )
		it->second.y += dy;
	for( GameWindow *child = win->winGetChild(); child; child = child->winGetNext() )
		shiftOptionsHome( child, dy );
}

// In stock rects (once per window set): each combo box 1.5x taller with a square
// drop-down button, whatever is below it in its group moves down by the same,
// what stands beside it moves down half that, and the group grows
static void growOptionsCombos()
{
	std::vector<std::pair<GameWindow *, Int> > grownRows;   // (group, stock top) already made room for
	for( Int c = 0; c < OPTIONS_COMBO_COUNT; ++c )
	{
		GameWindow *combo = findOptionsWindow( optionsComboNames[ c ] );
		GameWindow *parent = combo ? combo->winGetParent() : nullptr;
		if( !parent || optionsHome.find( combo ) == optionsHome.end() || optionsHome.find( parent ) == optionsHome.end() )
			continue;
		OptionsHomeRect &cr = optionsHome[ combo ];
		const Int top = cr.y;
		const Int bottom = cr.y + cr.h;
		const Int extra = cr.h / 2;
		cr.h += extra;

		const OptionsHomeRect box = { cr.x, cr.y, cr.w - cr.h, cr.h };
		const OptionsHomeRect button = { cr.x + cr.w - cr.h, cr.y, cr.h, cr.h };
		const OptionsHomeRect list = { cr.x, cr.y, cr.w, cr.h };   // hidden; sized on opening
		if( GameWindow *win = GadgetComboBoxGetEditBox( combo ) )
			optionsHome[ win ] = box;
		if( GameWindow *win = GadgetComboBoxGetDropDownButton( combo ) )
			optionsHome[ win ] = button;
		if( GameWindow *win = GadgetComboBoxGetListBox( combo ) )
			optionsHome[ win ] = list;

		const std::pair<GameWindow *, Int> row( parent, top );
		if( std::find( grownRows.begin(), grownRows.end(), row ) != grownRows.end() )
			continue;
		grownRows.push_back( row );
		for( GameWindow *sibling = parent->winGetChild(); sibling; sibling = sibling->winGetNext() )
		{
			std::map<GameWindow *, OptionsHomeRect>::iterator it = optionsHome.find( sibling );
			if( sibling == combo || it == optionsHome.end() )
				continue;
			if( it->second.y >= bottom )
				shiftOptionsHome( sibling, extra );
			else if( it->second.y >= top && !BitIsSet( sibling->winGetStyle(), GWS_COMBO_BOX ) )
				shiftOptionsHome( sibling, extra / 2 );
		}
		optionsHome[ parent ].h += extra;
	}
}

static UnicodeString optionsGroupTitle( const char *parentName )
{
	GameWindow *header = findOptionsGroupHeader( parentName );
	if( !header )
		return UnicodeString::TheEmptyString;
	const AsciiString &label = header->winGetInstanceData()->m_textLabelString;
	if( label.isNotEmpty() )
		return TheGameText->fetch( label );
	return GadgetStaticTextGetText( header );
}

// The titles are "DISPLAY OPTIONS", "AUDIO OPTIONS", ...: on a tab the word they
// all share is noise. Drop the words common to every title, whatever the language.
static void stripCommonTitleWords( UnicodeString titles[ OPTIONS_TAB_COUNT ] )
{
	std::vector<std::wstring> words[ OPTIONS_TAB_COUNT ];
	for( Int g = 0; g < OPTIONS_TAB_COUNT; ++g )
	{
		std::wstring title( titles[ g ].str() );
		size_t pos = 0;
		while( pos < title.size() )
		{
			const size_t end = title.find( L' ', pos );
			const std::wstring word = title.substr( pos, end == std::wstring::npos ? std::wstring::npos : end - pos );
			if( !word.empty() )
				words[ g ].push_back( word );
			if( end == std::wstring::npos )
				break;
			pos = end + 1;
		}
	}
	for( Int g = 0; g < OPTIONS_TAB_COUNT; ++g )
	{
		std::wstring kept;
		for( size_t w = 0; w < words[ g ].size(); ++w )
		{
			Bool common = TRUE;
			for( Int o = 0; o < OPTIONS_TAB_COUNT && common; ++o )
				common = std::find( words[ o ].begin(), words[ o ].end(), words[ g ][ w ] ) != words[ o ].end();
			if( common )
				continue;
			if( !kept.empty() )
				kept += L' ';
			kept += words[ g ][ w ];
		}
		if( !kept.empty() )
			titles[ g ] = UnicodeString( kept.c_str() );
	}
}

// A folder tab: same fill and border as the window frame. The active tab has no
// right edge and runs a little into the frame, covering its border there, so it
// reads as part of the window; the others are darker with a full border.
static void drawOptionsTab( GameWindow *window, WinInstanceData *instData )
{
	GameWindow *frame = findOptionsWindow( "OptionsMenuParentOld" );
	if( !frame )
		return;
	const WinDrawData &frameData = frame->winGetInstanceData()->m_enabledDrawData[ 0 ];
	const Bool active = window->winGetWindowId() == (Int)optionsTabID[ optionsActiveTab ];

	Int x, y, w, h;
	window->winGetScreenPosition( &x, &y );
	window->winGetSize( &w, &h );

	Color fill = frameData.color;
	if( !active )
	{
		UnsignedByte r, g, b, a;
		GameGetColorComponents( fill, &r, &g, &b, &a );
		fill = GameMakeColor( r / 3, g / 3, b / 3, (UnsignedByte)MIN( 255, a + 60 ) );
	}
	const Color border = frameData.borderColor;
	// the tab ends exactly where the frame starts; the frame leaves its left edge
	// open beside the active tab (drawOptionsFrame), so the two fills join seamlessly
	TheDisplay->drawFillRect( x, y, w, h, fill );
	TheDisplay->drawLine( x, y, x + w, y, 1.0f, border );
	TheDisplay->drawLine( x, y + h, x + w, y + h, 1.0f, border );
	TheDisplay->drawLine( x, y, x, y + h, 1.0f, border );
	if( !active )
		TheDisplay->drawLine( x + w, y, x + w, y + h, 1.0f, border );

	DisplayString *text = instData->getTextDisplayString();
	if( text && text->getTextLength() > 0 )
	{
		text->setFont( window->winGetFont() );
		text->setWordWrapCentered( TRUE );
		text->setWordWrap( w - 8 );
		Int tw, th;
		text->getSize( &tw, &th );
		const Color textColor = active ? GameMakeColor( 255, 255, 255, 255 ) : GameMakeColor( 150, 150, 150, 255 );
		text->draw( x + ( w - tw ) / 2, y + ( h - th ) / 2, textColor, GameMakeColor( 0, 0, 0, 255 ) );
	}
}

// The window frame as the stock draw does it (fill + 1 px border), except that
// its left edge stays open beside the active tab
static void drawOptionsFrame( GameWindow *window, WinInstanceData *instData )
{
	const WinDrawData &data = instData->m_enabledDrawData[ 0 ];
	Int x, y, w, h;
	window->winGetScreenPosition( &x, &y );
	window->winGetSize( &w, &h );
	TheDisplay->drawFillRect( x, y, w, h, data.color );
	TheDisplay->drawLine( x, y, x + w, y, 1.0f, data.borderColor );
	TheDisplay->drawLine( x, y + h, x + w, y + h, 1.0f, data.borderColor );
	TheDisplay->drawLine( x + w, y, x + w, y + h, 1.0f, data.borderColor );

	Int gapTop = y, gapBottom = y;
	if( GameWindow *tab = TheWindowManager->winGetWindowFromId( nullptr, optionsTabID[ optionsActiveTab ] ) )
	{
		Int tx, tw, th;
		tab->winGetScreenPosition( &tx, &gapTop );
		tab->winGetSize( &tw, &th );
		gapBottom = gapTop + th;
	}
	if( gapTop > y )
		TheDisplay->drawLine( x, y, x, gapTop, 1.0f, data.borderColor );
	if( gapBottom < y + h )
		TheDisplay->drawLine( x, gapBottom, x, y + h, 1.0f, data.borderColor );
}

static void layoutOptionsMenuForTouch()
{
	GameWindow *root = findOptionsWindow( "OptionsMenuParent" );
	GameWindow *frame = findOptionsWindow( "OptionsMenuParentOld" );
	GameWindow *back = findOptionsWindow( "ButtonBack" );
	GameWindow *video = findOptionsWindow( "VideoParent" );
	if( !root || !frame || !back || !video )
		return;

	if( root != optionsLayoutRoot )
	{
		optionsLayoutRoot = root;
		optionsHome.clear();
		OptionsHomeRect r;
		root->winGetScreenPosition( &r.x, &r.y );
		root->winGetSize( &r.w, &r.h );
		optionsHome[ root ] = r;
		captureOptionsHome( root->winGetChild() );

		// the group titles go (the tabs name the groups): cut each group's frame
		// below its title; the content keeps its screen place, the group then
		// moves up by the cut (showOptionsTab)
		for( Int g = 0; g < OPTIONS_TAB_COUNT; ++g )
		{
			optionsHeaderCrop[ g ] = 0;
			GameWindow *parent = findOptionsWindow( optionsTabGroups[ g ].header );
			GameWindow *header = findOptionsGroupHeader( optionsTabGroups[ g ].header );
			if( !parent || !header )
				continue;
			OptionsHomeRect &ph = optionsHome[ parent ];
			const OptionsHomeRect &hh = optionsHome[ header ];
			const Int crop = hh.y + hh.h - ph.y;
			if( crop <= 0 || crop >= ph.h )
				continue;
			ph.y += crop;
			ph.h -= crop;
			optionsHeaderCrop[ g ] = crop;
		}
		placeOptionsAntiAliasing();
		growOptionsCombos();
	}
	if( GameWindow *combo = findOptionsWindow( "ComboBoxAntiAliasing" ) )
		combo->winHide( FALSE );
	if( GameWindow *label = findOptionsStaticText( "VideoParent", "GUI:AntiAliasing" ) )
	{
		label->winHide( FALSE );
		// left-aligned like the other labels of the group (the stock one is centred)
		if( TextData *text = (TextData *)label->winGetUserData() )
			text->centered = FALSE;
	}
	for( Int g = 0; g < OPTIONS_TAB_COUNT; ++g )
	{
		if( GameWindow *header = findOptionsGroupHeader( optionsTabGroups[ g ].header ) )
			header->winHide( TRUE );
	}
	const char *titleLines[] = { "Line1", "Line2", "Line3", "Line4" };
	for( Int i = 0; i < 4; ++i )
	{
		if( GameWindow *line = findOptionsWindow( titleLines[ i ] ) )
			line->winHide( TRUE );
	}

	const Real sx = (Real)TheDisplay->getWidth() / 800.0f;
	const Real sy = (Real)TheDisplay->getHeight() / 600.0f;
	const OptionsHomeRect &fh = optionsHome[ frame ];

	// fit tab column + frame inside the shell frame, centred
	const Real left = 44.0f * sx, right = 755.0f * sx, top = 44.0f * sy, bottom = 555.0f * sy;
	const Real tabColumn = 120.0f * sx;   // stock pixels, scaled with the rest
	optionsScale = MIN( 1.0f, MIN( ( bottom - top ) / fh.h, ( right - left ) / ( fh.w + tabColumn ) ) );
	const Real totalW = ( fh.w + tabColumn ) * optionsScale;
	const Real totalH = fh.h * optionsScale;
	const Int newLeft = (Int)( left + ( ( right - left ) - totalW ) * 0.5f );
	optionsHomeOrigin.x = fh.x;
	optionsHomeOrigin.y = fh.y;
	optionsOrigin.x = newLeft + (Int)( tabColumn * optionsScale );
	optionsOrigin.y = (Int)( top + ( ( bottom - top ) - totalH ) * 0.5f );

	// the SEE_THRU parent covers the tabs and the frame; then everything inside it
	setOptionsScreenRect( root, newLeft, optionsOrigin.y, (Int)totalW, (Int)totalH );
	placeOptionsTree( root->winGetChild() );
	frame->winSetDrawFunc( drawOptionsFrame );

	// --- the action buttons in a column, bottom-right of the window, Back lowest
	const char *actions[] = { "ButtonDefaults", "ButtonExtras", "ButtonAccept", "ButtonBack" };
	const Int numActions = sizeof( actions ) / sizeof( actions[ 0 ] );
	const OptionsHomeRect backHome = optionsHome[ back ];
	const Int gapHome = (Int)( 6.0f * sy );
	Int slot = 0;
	for( Int i = numActions - 1; i >= 0; --i )
	{
		GameWindow *button = findOptionsWindow( actions[ i ] );
		if( !button || optionsHome.find( button ) == optionsHome.end() )
			continue;
		if( button != back && !button->winGetEnabledImage( 0 ) )
		{
			// the runtime-made Extras button: give it the stock button look
			WinInstanceData *data = button->winGetInstanceData();
			const WinInstanceData *backData = back->winGetInstanceData();
			for( Int k = 0; k < MAX_DRAW_DATA; ++k )
			{
				data->m_enabledDrawData[ k ] = backData->m_enabledDrawData[ k ];
				data->m_disabledDrawData[ k ] = backData->m_disabledDrawData[ k ];
				data->m_hiliteDrawData[ k ] = backData->m_hiliteDrawData[ k ];
			}
			data->m_enabledText = backData->m_enabledText;
			data->m_disabledText = backData->m_disabledText;
			data->m_hiliteText = backData->m_hiliteText;
			button->winSetFont( back->winGetFont() );
			button->winSetDrawFunc( back->winGetDrawFunc() );
		}
		const Int homeY = backHome.y - slot * ( backHome.h + gapHome );
		setOptionsScreenRect( button,
			optionsOrigin.x + (Int)( ( backHome.x - optionsHomeOrigin.x ) * optionsScale ),
			optionsOrigin.y + (Int)( ( homeY - optionsHomeOrigin.y ) * optionsScale ),
			(Int)( backHome.w * optionsScale ), (Int)( backHome.h * optionsScale ) );
		++slot;
	}

	// --- the tabs, left of the frame and touching it, from the line under the
	//     window title down
	Int tabsTop = optionsOrigin.y;
	if( GameWindow *titleLine = findOptionsWindow( "Line" ) )
	{
		Int lx;
		titleLine->winGetScreenPosition( &lx, &tabsTop );
	}
	const Int tabW = (Int)( tabColumn * optionsScale );
	const Int tabH = (Int)( 72.0f * sy * optionsScale );   // finger-sized
	const Int tabGap = (Int)( 6.0f * sy * optionsScale );
	UnicodeString titles[ OPTIONS_TAB_COUNT ];
	for( Int g = 0; g < OPTIONS_TAB_COUNT; ++g )
		titles[ g ] = optionsGroupTitle( optionsTabGroups[ g ].header );
	stripCommonTitleWords( titles );

	for( Int g = 0; g < OPTIONS_TAB_COUNT && tabW > 0; ++g )
	{
		AsciiString name;
		name.format( "OptionsMenu.wnd:ButtonTab%d", g );
		optionsTabID[ g ] = TheNameKeyGenerator->nameToKey( name );
		GameWindow *tab = TheWindowManager->winGetWindowFromId( nullptr, optionsTabID[ g ] );
		if( !tab )
		{
			WinInstanceData instData;
			instData.init();
			BitSet( instData.m_style, GWS_PUSH_BUTTON | GWS_MOUSE_TRACK );
			// a label creates the button's display string (set to the real title below)
			instData.m_textLabelString = "Tab";
			tab = TheWindowManager->gogoGadgetPushButton( root, WIN_STATUS_ENABLED, 0, 0, tabW, tabH,
				&instData, back->winGetFont(), TRUE );
			if( !tab )
				continue;
			tab->winSetWindowId( optionsTabID[ g ] );
			// the label goes through the gadget's own system callback: set it before
			// the callback is replaced to route the clicks to OptionsMenuSystem
			GadgetButtonSetText( tab, titles[ g ] );
			tab->winSetSystemFunc( OptionsMenuSystem );
			tab->winSetDrawFunc( drawOptionsTab );
		}
		setOptionsScreenRect( tab, newLeft, tabsTop + g * ( tabH + tabGap ), tabW, tabH );
	}

	showOptionsTab( optionsActiveTab );
}

static Bool handleOptionsTabClick( Int controlID )
{
	for( Int g = 0; g < OPTIONS_TAB_COUNT; ++g )
	{
		if( controlID == (Int)optionsTabID[ g ] )
		{
			showOptionsTab( g );
			return TRUE;
		}
	}
	return FALSE;
}
#endif

void OptionsMenuInit( WindowLayout *layout, void *userData )
{
	ignoreSelected = TRUE;
	if (TheGameEngine->getQuitting())
		return;
	OptionsLayout = layout;
	if (!pref)
	{
		pref = NEW OptionPreferences;
	}

	SignalUIInteraction(SHELL_SCRIPT_HOOK_OPTIONS_OPENED);

	comboBoxLANIPID				 = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ComboBoxIP" );
	comboBoxLANIP					 = TheWindowManager->winGetWindowFromId( nullptr,  comboBoxLANIPID);
	comboBoxOnlineIPID		 = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ComboBoxOnlineIP" );
	comboBoxOnlineIP			 = TheWindowManager->winGetWindowFromId( nullptr,  comboBoxOnlineIPID);
	checkAlternateMouseID  = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckAlternateMouse" );
	checkAlternateMouse	   = TheWindowManager->winGetWindowFromId( nullptr, checkAlternateMouseID);
	checkRetaliationID		 = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:Retaliation" );
	checkRetaliation	     = TheWindowManager->winGetWindowFromId( nullptr, checkRetaliationID);
	checkDoubleClickAttackMoveID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckDoubleClickAttackMove" );
	checkDoubleClickAttackMove   = TheWindowManager->winGetWindowFromId( nullptr, checkDoubleClickAttackMoveID );
	sliderScrollSpeedID	   = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:SliderScrollSpeed" );
	sliderScrollSpeed		   = TheWindowManager->winGetWindowFromId( nullptr,  sliderScrollSpeedID);
	comboBoxAntiAliasingID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ComboBoxAntiAliasing" );
	comboBoxAntiAliasing   = TheWindowManager->winGetWindowFromId( nullptr, comboBoxAntiAliasingID );
	comboBoxResolutionID   = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ComboBoxResolution" );
	comboBoxResolution     = TheWindowManager->winGetWindowFromId( nullptr, comboBoxResolutionID );
	comboBoxDetailID			 = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ComboBoxDetail" );
	comboBoxDetail		   = TheWindowManager->winGetWindowFromId( nullptr, comboBoxDetailID );

	checkLanguageFilterID  = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckLanguageFilter" );
	checkLanguageFilter    = TheWindowManager->winGetWindowFromId( nullptr, checkLanguageFilterID );
	checkSendDelayID       = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckSendDelay" );
	checkSendDelay				 = TheWindowManager->winGetWindowFromId( nullptr, checkSendDelayID);
	buttonFirewallRefreshID	= TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ButtonFirewallRefresh" );
	buttonFirewallRefresh		= TheWindowManager->winGetWindowFromId( nullptr, buttonFirewallRefreshID);
	checkDrawAnchorID       = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckBoxDrawAnchor" );
	checkDrawAnchor				 = TheWindowManager->winGetWindowFromId( nullptr, checkDrawAnchorID);
	checkMoveAnchorID       = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckBoxMoveAnchor" );
	checkMoveAnchor				 = TheWindowManager->winGetWindowFromId( nullptr, checkMoveAnchorID);

	// Replay camera
	checkSaveCameraID      = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckBoxSaveCamera" );
	checkSaveCamera        = TheWindowManager->winGetWindowFromId( nullptr, checkSaveCameraID );
	checkUseCameraID       = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckBoxUseCamera" );
	checkUseCamera         = TheWindowManager->winGetWindowFromId( nullptr, checkUseCameraID );

//	// Speakers and 3-D Audio
//	checkAudioSurroundID   = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckAudioSurround" );
//	checkAudioSurround     = TheWindowManager->winGetWindowFromId( nullptr, checkAudioSurroundID );
//	checkAudioHardwareID   = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckAudioHardware" );
//	checkAudioHardware     = TheWindowManager->winGetWindowFromId( nullptr, checkAudioHardwareID );
//
	// Volume Controls
	sliderMusicVolumeID    = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:SliderMusicVolume" );
	sliderMusicVolume      = TheWindowManager->winGetWindowFromId( nullptr, sliderMusicVolumeID );
	sliderSFXVolumeID      = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:SliderSFXVolume" );
	sliderSFXVolume        = TheWindowManager->winGetWindowFromId( nullptr, sliderSFXVolumeID );
	sliderVoiceVolumeID    = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:SliderVoiceVolume" );
	sliderVoiceVolume      = TheWindowManager->winGetWindowFromId( nullptr, sliderVoiceVolumeID );
 	sliderGammaID    = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:SliderGamma" );
 	sliderGamma      = TheWindowManager->winGetWindowFromId( nullptr, sliderGammaID );

//	checkBoxLowTextureDetailID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckLowTextureDetail" );
//	checkBoxLowTextureDetail      = TheWindowManager->winGetWindowFromId( nullptr, checkBoxLowTextureDetailID );

	WinAdvancedDisplayID		= TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:WinAdvancedDisplayOptions" );
	WinAdvancedDisplay      = TheWindowManager->winGetWindowFromId( nullptr, WinAdvancedDisplayID );

	ButtonAdvancedAcceptID		= TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ButtonAdvanceAccept" );
	ButtonAdvancedAccept      = TheWindowManager->winGetWindowFromId( nullptr, ButtonAdvancedAcceptID );

	ButtonAdvancedCancelID		= TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ButtonAdvanceBack" );
	ButtonAdvancedCancel      = TheWindowManager->winGetWindowFromId( nullptr, ButtonAdvancedCancelID );

	sliderTextureResolutionID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:LowResSlider" );
	sliderTextureResolution = TheWindowManager->winGetWindowFromId( nullptr, sliderTextureResolutionID );

	check3DShadowsID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:Check3DShadows" );
	check3DShadows   = TheWindowManager->winGetWindowFromId( nullptr, check3DShadowsID);

	check2DShadowsID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:Check2DShadows" );
	check2DShadows   = TheWindowManager->winGetWindowFromId( nullptr, check2DShadowsID);

	checkCloudShadowsID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckCloudShadows" );
	checkCloudShadows   = TheWindowManager->winGetWindowFromId( nullptr, checkCloudShadowsID);

	checkGroundLightingID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckGroundLighting" );
	checkGroundLighting   = TheWindowManager->winGetWindowFromId( nullptr, checkGroundLightingID);

	checkSmoothWaterID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckSmoothWater" );
	checkSmoothWater   = TheWindowManager->winGetWindowFromId( nullptr, checkSmoothWaterID);

	checkExtraAnimationsID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckExtraAnimations" );
	checkExtraAnimations   = TheWindowManager->winGetWindowFromId( nullptr, checkExtraAnimationsID);

	checkNoDynamicLodID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckNoDynamicLOD" );
	checkNoDynamicLod   = TheWindowManager->winGetWindowFromId( nullptr, checkNoDynamicLodID);

	checkHeatEffectsID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckHeatEffects" );
	checkHeatEffects   = TheWindowManager->winGetWindowFromId( nullptr, checkHeatEffectsID);

	checkUnlockFpsID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckUnlockFPS" );
	checkUnlockFps   = TheWindowManager->winGetWindowFromId( nullptr, checkUnlockFpsID);

	checkBuildingOcclusionID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckBehindBuilding" );
	checkBuildingOcclusion   = TheWindowManager->winGetWindowFromId( nullptr, checkBuildingOcclusionID);

	checkPropsID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckShowProps" );
	checkProps   = TheWindowManager->winGetWindowFromId( nullptr, checkPropsID);

	sliderParticleCapID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ParticleCapSlider" );
  sliderParticleCap = TheWindowManager->winGetWindowFromId( nullptr, sliderParticleCapID );

	WinAdvancedDisplay->winHide(TRUE);

#if defined(__ANDROID__)
	setOptionsTouchFonts();
#endif

	Color color =  GameMakeColor(255,255,255,255);

	initLabelVersion();

	// Choose an IP address, then initialize the IP combo box
	UnsignedInt selectedIP = pref->getLANIPAddress();

	UnicodeString str;
	IPEnumeration IPs;
	EnumeratedIP *IPlist = IPs.getAddresses();
	Int index;
	Int selectedIndex = -1;
	Int count = 0;
	GadgetComboBoxReset(comboBoxLANIP);
	while (IPlist)
	{
		count++;
		str.translate(IPlist->getIPstring());
		index = GadgetComboBoxAddEntry(comboBoxLANIP, str, color);
		GadgetComboBoxSetItemData(comboBoxLANIP, index, (void *)(IPlist->getIP()));
		if (selectedIP == IPlist->getIP())
		{
			selectedIndex = index;
		}
		IPlist = IPlist->getNext();
	}
	if (selectedIndex >= 0)
	{
		GadgetComboBoxSetSelectedPos(comboBoxLANIP, selectedIndex);
	}
	else
	{
		GadgetComboBoxSetSelectedPos(comboBoxLANIP, 0);
		if (IPs.getAddresses())
		{
			pref->setLANIPAddress(IPs.getAddresses()->getIPstring());
		}
	}

	// And now the GameSpy one
	if (comboBoxOnlineIP)
	{
		UnsignedInt selectedIP = pref->getOnlineIPAddress();
		UnicodeString str;
		IPEnumeration IPs;
		EnumeratedIP *IPlist = IPs.getAddresses();
		Int index;
		Int selectedIndex = -1;
		Int count = 0;
		GadgetComboBoxReset(comboBoxOnlineIP);
		while (IPlist)
		{
			count++;
			str.translate(IPlist->getIPstring());
			index = GadgetComboBoxAddEntry(comboBoxOnlineIP, str, color);
			GadgetComboBoxSetItemData(comboBoxOnlineIP, index, (void *)(IPlist->getIP()));
			if (selectedIP == IPlist->getIP())
			{
				selectedIndex = index;
			}
			IPlist = IPlist->getNext();
		}
		if (selectedIndex >= 0)
		{
			GadgetComboBoxSetSelectedPos(comboBoxOnlineIP, selectedIndex);
		}
		else
		{
			GadgetComboBoxSetSelectedPos(comboBoxOnlineIP, 0);
			if (IPs.getAddresses())
			{
				pref->setOnlineIPAddress(IPs.getAddresses()->getIPstring());
			}
		}
	}

	// HTTP Proxy
	GameWindow *textEntryHTTPProxy = TheWindowManager->winGetWindowFromId(nullptr, NAMEKEY("OptionsMenu.wnd:TextEntryHTTPProxy"));
	if (textEntryHTTPProxy)
	{
		UnicodeString uStr;
		std::string proxy;
		GetStringFromRegistry("", "Proxy", proxy);
		uStr.translate(proxy.c_str());
		GadgetTextEntrySetText(textEntryHTTPProxy, uStr);
	}

	// Firewall Port Override
	GameWindow *textEntryFirewallPortOverride = TheWindowManager->winGetWindowFromId(nullptr, NAMEKEY("OptionsMenu.wnd:TextEntryFirewallPortOverride"));
	if (textEntryFirewallPortOverride)
	{
			UnicodeString uStr;
			if (TheGlobalData->m_firewallPortOverride != 0)
			{	AsciiString aStr;
				aStr.format("%d",TheGlobalData->m_firewallPortOverride);
				uStr.translate(aStr);
			}
			GadgetTextEntrySetText(textEntryFirewallPortOverride,uStr);
	}

	// populate anti aliasing modes
	AsciiString selectedAliasingMode = (*pref)["AntiAliasing"];
	GadgetComboBoxReset(comboBoxAntiAliasing);
	AsciiString temp;
	Int i=0;
#if defined(__ANDROID__)
	// Off / MSAA 2x / MSAA 4x / FXAA (saveOptions)
	GadgetComboBoxAddEntry( comboBoxAntiAliasing, TheGameText->FETCH_OR_SUBSTITUTE( "GUI:AntiAliasing0", L"Off" ), color );
	// named by method: the stock names for these ("Low", "High") say nothing next to FXAA
	GadgetComboBoxAddEntry( comboBoxAntiAliasing, UnicodeString( L"MSAA 2x" ), color );
	GadgetComboBoxAddEntry( comboBoxAntiAliasing, UnicodeString( L"MSAA 4x" ), color );
	GadgetComboBoxAddEntry( comboBoxAntiAliasing, UnicodeString( L"FXAA" ), color );
	{
		Int msaaSamples = 0;
		Bool fxaa = FALSE;
		pref->getMobileAntiAliasing( msaaSamples, fxaa );
		GadgetComboBoxSetSelectedPos( comboBoxAntiAliasing, fxaa ? 3 : msaaSamples >= 4 ? 2 : msaaSamples >= 2 ? 1 : 0 );
	}
#else
	for (; i < OptionPreferences::AntiAliasingMode_Count; ++i)
	{
		temp.format("GUI:AntiAliasing%d", i);
		str = TheGameText->fetch( temp );
		index = GadgetComboBoxAddEntry(comboBoxAntiAliasing, str, color);
	}
	Int val = atoi(selectedAliasingMode.str());
	Int pos = 0;

	// TheSuperHackers @info We are converting from human readable value to comboBox entry position
	val = highestBit(val);

	if (val == WW3D::MULTISAMPLE_MODE_NONE)
		pos = OptionPreferences::AntiAliasingMode_OFF;
	else if (val == WW3D::MULTISAMPLE_MODE_2X)
		pos = OptionPreferences::AntiAliasingMode_MSAA_2X;
	else if (val == WW3D::MULTISAMPLE_MODE_4X)
		pos = OptionPreferences::AntiAliasingMode_MSAA_4X;
	else if (val == WW3D::MULTISAMPLE_MODE_8X)
		pos = OptionPreferences::AntiAliasingMode_MSAA_8X;

	if (val < 0 || val > WW3D::MULTISAMPLE_MODE_8X)
	{
		TheWritableGlobalData->m_antiAliasLevel = pos = 0;
	}
	GadgetComboBoxSetSelectedPos(comboBoxAntiAliasing, pos);
#endif

	// get resolution from saved preferences file
	AsciiString selectedResolution = (*pref) ["Resolution"];
	Int selectedXRes=DEFAULT_DISPLAY_WIDTH;
	Int selectedYRes=DEFAULT_DISPLAY_HEIGHT;
	Int selectedResIndex=-1;
	if (!selectedResolution.isEmpty())
	{	//try to parse 2 integers out of string
		if (sscanf(selectedResolution.str(),"%d%d", &selectedXRes, &selectedYRes) != 2)
		{
			selectedXRes=DEFAULT_DISPLAY_WIDTH;
			selectedYRes=DEFAULT_DISPLAY_HEIGHT;
		}
	}

	// populate resolution modes
	GadgetComboBoxReset(comboBoxResolution);
	Int numResolutions = TheDisplay->getDisplayModeCount();
	UnsignedInt displayWidth = TheDisplay->getWidth();
	UnsignedInt displayHeight = TheDisplay->getHeight();

	for( i = 0; i < numResolutions; ++i )
	{	Int xres,yres,bitDepth;
		TheDisplay->getDisplayModeDescription(i,&xres,&yres,&bitDepth);
		str.format(L"%d x %d",xres,yres);
		GadgetComboBoxAddEntry( comboBoxResolution, str, color);
		// TheSuperHackers @bugfix xezon 12/06/2025 Now makes a selection with the active display resolution
		// instead of the resolution read from the Option Preferences, because the active display resolution
		// is the most relevant to make a selection with and the Option Preferences could be wrong.
		if ( xres == displayWidth && yres == displayHeight )
			selectedResIndex=i;
	}

	if (selectedResIndex == -1)
	{
		// TheSuperHackers @bugfix xezon 08/06/2025 Now adds the current resolution instead of defaulting to 800 x 600.
		// This avoids force changing the resolution when the user has set a custom resolution in the Option Preferences.
		Int xres = displayWidth;
		Int yres = displayHeight;
		str.format(L"%d x %d",xres,yres);
		GadgetComboBoxAddEntry( comboBoxResolution, str, color );
		selectedResIndex = GadgetComboBoxGetLength( comboBoxResolution ) - 1;
	}

	GadgetComboBoxSetSelectedPos( comboBoxResolution, selectedResIndex );

	// set the display detail
	// TheSuperHackers @tweak xezon 24/09/2025 The Detail Combo Box now has the same value order as StaticGameLODLevel for simplicity.
	// TheSuperHackers @feature xezon 24/09/2025 The Detail Combo Box now has a new options for "Very High".
	GadgetComboBoxReset(comboBoxDetail);
#if ENABLE_GUI_HACKS
	// TheSuperHackers @tweak xezon 24/09/2025 Show max 4 rows because with the original layout it cannot possibly show 5.
	GadgetComboBoxSetMaxDisplay(comboBoxDetail, 4);
#endif
	GadgetComboBoxAddEntry(comboBoxDetail, TheGameText->fetch("GUI:Low"), color);
	GadgetComboBoxAddEntry(comboBoxDetail, TheGameText->fetch("GUI:Medium"), color);
	GadgetComboBoxAddEntry(comboBoxDetail, TheGameText->fetch("GUI:High"), color);
	GadgetComboBoxAddEntry(comboBoxDetail, TheGameText->FETCH_OR_SUBSTITUTE("GUI:VeryHigh", L"Very High"), color);
	GadgetComboBoxAddEntry(comboBoxDetail, TheGameText->fetch("GUI:Custom"), color);
	static_assert(STATIC_GAME_LOD_COUNT == 5, "Wrong combo box count");

	//Check if level was never set and default to setting most suitable for system.
	if (TheGameLODManager->getStaticLODLevel() == STATIC_GAME_LOD_UNKNOWN)
	{
		TheGameLODManager->setStaticLODLevel(TheGameLODManager->getRecommendedStaticLODLevel());
	}

	GadgetComboBoxSetSelectedPos(comboBoxDetail, (Int)TheGameLODManager->getStaticLODLevel());

	GadgetSliderSetPosition( sliderTextureResolution, 2-WW3D::Get_Texture_Reduction());

	GadgetCheckBoxSetChecked( check3DShadows, TheGlobalData->m_useShadowVolumes);

	GadgetCheckBoxSetChecked( check2DShadows, TheGlobalData->m_useShadowDecals);

	GadgetCheckBoxSetChecked( checkCloudShadows, TheGlobalData->m_useCloudMap);

	GadgetCheckBoxSetChecked( checkGroundLighting, TheGlobalData->m_useLightMap);

	GadgetCheckBoxSetChecked( checkSmoothWater, TheGlobalData->m_showSoftWaterEdge);

	GadgetCheckBoxSetChecked( checkExtraAnimations, !TheGlobalData->m_useDrawModuleLOD);

	GadgetCheckBoxSetChecked( checkNoDynamicLod, !TheGlobalData->m_enableDynamicLOD);

	GadgetCheckBoxSetChecked( checkHeatEffects, TheGlobalData->m_useHeatEffects);

	GadgetCheckBoxSetChecked( checkUnlockFps, !TheGlobalData->m_useFpsLimit);

	GadgetCheckBoxSetChecked( checkBuildingOcclusion, TheGlobalData->m_enableBehindBuildingMarkers);

	GadgetCheckBoxSetChecked( checkProps, TheGlobalData->m_useTrees);
	//checkProps->winEnable(false);	//gray out the option for now.

	GadgetSliderSetPosition( sliderParticleCap, TheGlobalData->m_maxParticleCount );

	//set language filter
	AsciiString languageFilter = (*pref)["LanguageFilter"];
	if (languageFilter == "true" )
	{
		GadgetCheckBoxSetChecked( checkLanguageFilter, true);
		TheWritableGlobalData->m_languageFilterPref = true;
	}
	else
	{
		GadgetCheckBoxSetChecked( checkLanguageFilter, false);
		TheWritableGlobalData->m_languageFilterPref = false;
	}

	//set replay camera
	if (pref->saveCameraInReplays())
	{
		GadgetCheckBoxSetChecked( checkSaveCamera, true);
		TheWritableGlobalData->m_saveCameraInReplay = true;
	}
	else
	{
		GadgetCheckBoxSetChecked( checkSaveCamera, false);
		TheWritableGlobalData->m_saveCameraInReplay = false;
	}
	if (pref->useCameraInReplays())
	{
		GadgetCheckBoxSetChecked( checkUseCamera, true);
		TheWritableGlobalData->m_useCameraInReplay = true;
	}
	else
	{
		GadgetCheckBoxSetChecked( checkUseCamera, false);
		TheWritableGlobalData->m_useCameraInReplay = false;
	}

	//set scroll options
	AsciiString test = (*pref)["DrawScrollAnchor"];
	DEBUG_LOG(("DrawScrollAnchor == [%s]", test.str()));
	if (test == "yes" || (test.isEmpty() && TheInGameUI->getDrawRMBScrollAnchor()))
	{
		GadgetCheckBoxSetChecked( checkDrawAnchor, true);
		TheInGameUI->setDrawRMBScrollAnchor(true);
	}
	else
	{
		GadgetCheckBoxSetChecked( checkDrawAnchor, false);
		TheInGameUI->setDrawRMBScrollAnchor(false);
	}
	test = (*pref)["MoveScrollAnchor"];
	DEBUG_LOG(("MoveScrollAnchor == [%s]", test.str()));
	if (test == "yes" || (test.isEmpty() && TheInGameUI->getMoveRMBScrollAnchor()))
	{
		GadgetCheckBoxSetChecked( checkMoveAnchor, true);
		TheInGameUI->setMoveRMBScrollAnchor(true);
	}
	else
	{
		GadgetCheckBoxSetChecked( checkMoveAnchor, false);
		TheInGameUI->setMoveRMBScrollAnchor(false);
	}

//	// Audio Init shiznat
//	GadgetCheckBoxSetChecked(checkAudioHardware, TheAudio->getHardwareAccelerated());
//	GadgetCheckBoxSetChecked(checkAudioSurround, TheAudio->getSpeakerSurround());

	// set the mouse mode
	GadgetCheckBoxSetChecked(checkAlternateMouse, TheGlobalData->m_useAlternateMouse);
	GadgetCheckBoxSetChecked(checkRetaliation, TheGlobalData->m_clientRetaliationModeEnabled);
	GadgetCheckBoxSetChecked( checkDoubleClickAttackMove, TheGlobalData->m_doubleClickAttackMove );

	// set scroll speed slider
	// TheSuperHackers @tweak xezon 11/07/2025 No longer sets the slider position if the user setting
	// is set beyond the slider limits. This gives the user more freedom to customize the scroll
	// speed. The slider value remains 0.
	Int scrollPos = (Int)(TheGlobalData->m_keyboardScrollFactor*100.0f);
	Int scrollMin, scrollMax;
	GadgetSliderGetMinMax( sliderScrollSpeed, &scrollMin, &scrollMax );
	if (scrollPos >= scrollMin && scrollPos <= scrollMax)
	{
		GadgetSliderSetPosition( sliderScrollSpeed, scrollPos );
	}
	DEBUG_LOG(("Scroll Speed %d", scrollPos));

	// set the send delay check box
	GadgetCheckBoxSetChecked(checkSendDelay, TheGlobalData->m_firewallSendDelay);

 	// set volume sliders

	// set music volume slider
	GadgetSliderSetPosition( sliderMusicVolume, REAL_TO_INT(pref->getMusicVolume()) );

	//set SFX volume slider
	Real maxVolume = MAX( pref->getSoundVolume(), pref->get3DSoundVolume() );
	GadgetSliderSetPosition( sliderSFXVolume, REAL_TO_INT( maxVolume ) );

	//set voice volume slider
	GadgetSliderSetPosition( sliderVoiceVolume, REAL_TO_INT(pref->getSpeechVolume()) );

	// set the gamma slider
 	GadgetSliderSetPosition( sliderGamma, REAL_TO_INT(pref->getGammaValue()) );

	// show menu
	layout->hide( FALSE );

	// set keyboard focus to main parent
	NameKeyType parentID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:OptionsMenuParent" );
	GameWindow *parent = TheWindowManager->winGetWindowFromId( nullptr, parentID );
	TheWindowManager->winSetFocus( parent );

	if( (TheGameLogic->isInGame() && TheGameLogic->getGameMode() != GAME_SHELL) || TheGameSpyInfo )
	{
		// disable controls that you can't change the options for in game
		comboBoxLANIP->winEnable(FALSE);

		if (comboBoxOnlineIP)
			comboBoxOnlineIP->winEnable(FALSE);

		checkSendDelay->winEnable(FALSE);

		buttonFirewallRefresh->winEnable(FALSE);

		if (comboBoxDetail)
			comboBoxDetail->winEnable(FALSE);

		if (comboBoxResolution)
			comboBoxResolution->winEnable(FALSE);

		if (textEntryFirewallPortOverride)
			textEntryFirewallPortOverride->winEnable(FALSE);

		if (textEntryHTTPProxy)
			textEntryHTTPProxy->winEnable(FALSE);

//		if (checkAudioSurround)
//			checkAudioSurround->winEnable(FALSE);
//
//		if (checkAudioHardware)
//			checkAudioHardware->winEnable(FALSE);
	}


#if defined(__ANDROID__)
	layoutOptionsMenuForTouch();
#endif

	TheWindowManager->winSetModal(parent);
	ignoreSelected = FALSE;
}

//-------------------------------------------------------------------------------------------------
/** options menu shutdown method */
//-------------------------------------------------------------------------------------------------
void OptionsMenuShutdown( WindowLayout *layout, void *userData )
{
/* moved into the back button stuff
	if (pref)
	{
		pref->write();
		delete pref;
		pref = nullptr;
	}

	comboBoxIP = nullptr;

	// hide menu
	layout->hide( TRUE );

	// our shutdown is complete
	TheShell->shutdownComplete( layout );
*/

}

//-------------------------------------------------------------------------------------------------
/** options menu update method */
//-------------------------------------------------------------------------------------------------
void OptionsMenuUpdate( WindowLayout *layout, void *userData )
{

}

//-------------------------------------------------------------------------------------------------
/** Options menu input callback */
//-------------------------------------------------------------------------------------------------
WindowMsgHandledType OptionsMenuInput( GameWindow *window, UnsignedInt msg,
																			 WindowMsgData mData1, WindowMsgData mData2 )
{

	switch( msg )
	{

		// --------------------------------------------------------------------------------------------
		case GWM_CHAR:
		{
			UnsignedByte key = mData1;
			UnsignedByte state = mData2;

			switch( key )
			{

				// ----------------------------------------------------------------------------------------
				case KEY_ESC:
				{

					//
					// send a simulated selected event to the parent window of the
					// back/exit button
					//
					if( BitIsSet( state, KEY_STATE_UP ) )
					{
						NameKeyType buttonID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ButtonBack" );
						GameWindow *button = TheWindowManager->winGetWindowFromId( window, buttonID );

						TheWindowManager->winSendSystemMsg( window, GBM_SELECTED,
																								(WindowMsgData)button, buttonID );

					}

					// don't let key fall through anywhere else
					return MSG_HANDLED;

				}

			}

		}

	}

	return MSG_IGNORED;

}

//-------------------------------------------------------------------------------------------------
/** options menu window system callback */
//-------------------------------------------------------------------------------------------------
WindowMsgHandledType OptionsMenuSystem( GameWindow *window, UnsignedInt msg,
																				WindowMsgData mData1, WindowMsgData mData2 )
{
	static NameKeyType buttonBack = NAMEKEY_INVALID;
	static NameKeyType buttonDefaults = NAMEKEY_INVALID;
	static NameKeyType buttonAccept = NAMEKEY_INVALID;
	static NameKeyType buttonReplayMenu = NAMEKEY_INVALID;
	static NameKeyType buttonKeyboardOptionsMenu = NAMEKEY_INVALID;
	static NameKeyType buttonExtrasMenu = NAMEKEY_INVALID;

	switch( msg )
	{

		// --------------------------------------------------------------------------------------------
		case GWM_CREATE:
		{

			// get ids for our children controls
			buttonBack = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ButtonBack" );
			buttonDefaults = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ButtonDefaults" );
			buttonAccept = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ButtonAccept" );
			buttonKeyboardOptionsMenu = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ButtonKeyboardOptions" );

			// GeneralsX @feature fbraz3 08/06/2026 Create Extras button dynamically
			// (OptionsMenu.wnd in WindowZH.big has no ButtonExtras, so we add it at runtime)
			{
				GameWindow *backBtn = TheWindowManager->winGetWindowFromId(window, buttonBack);
				// GWM_CREATE arrives twice (the root and OptionsMenuParent both use this
				// callback): make the button only once. Its window comes from the repo's
				// GeneralsZH/Data, not the game archives: without the file pushing the
				// menu crashed (winCreateLayout returns null), so no file, no button.
				if (backBtn && TheFileSystem->doesFileExist("Window\\Menus\\ExtrasMenu.wnd") &&
						!TheWindowManager->winGetWindowFromId(backBtn->winGetParent(),
						TheNameKeyGenerator->nameToKey("OptionsMenu.wnd:ButtonExtras"))) {
					WinInstanceData instData;
					instData.init();
					BitSet(instData.m_style, GWS_PUSH_BUTTON | GWS_MOUSE_TRACK);
					instData.m_textLabelString = "Extras";

					GameWindow *extrasBtn = TheWindowManager->gogoGadgetPushButton(
						backBtn->winGetParent(),
						WIN_STATUS_ENABLED | WIN_STATUS_IMAGE,
						320, 528,
						145, 32,
						&instData, nullptr, TRUE);

					if (extrasBtn) {
						buttonExtrasMenu = TheNameKeyGenerator->nameToKey("OptionsMenu.wnd:ButtonExtras");
						extrasBtn->winSetWindowId(buttonExtrasMenu);
						extrasBtn->winSetSystemFunc(OptionsMenuSystem);
					}
				}
			}

			break;

		}

		//---------------------------------------------------------------------------------------------
		case GWM_DESTROY:
		{

			break;

		}

		// --------------------------------------------------------------------------------------------
		case GWM_INPUT_FOCUS:
		{

			// if we're givin the opportunity to take the keyboard focus we must say we want it
			if( mData1 == TRUE )
				*(Bool *)mData2 = TRUE;

			return MSG_HANDLED;

		}

		//---------------------------------------------------------------------------------------------
		case GCM_SELECTED:
			{
				if(ignoreSelected)
					break;
				GameWindow *control = (GameWindow *)mData1;
				Int controlID = control->winGetWindowId();

				if (controlID == comboBoxDetailID)
				{
					Int index;
					GadgetComboBoxGetSelectedPos( comboBoxDetail, &index );
					if(index != STATIC_GAME_LOD_CUSTOM)
						break;

					showAdvancedOptions();
				}
			break;
		}

		//---------------------------------------------------------------------------------------------
		case GBM_SELECTED:
		{
			if(ignoreSelected)
				break;
			GameWindow *control = (GameWindow *)mData1;
			Int controlID = control->winGetWindowId();

			if( controlID == buttonBack )
			{
				// go back one screen
				//TheShell->pop();

				delete pref;
				pref = nullptr;

				comboBoxLANIP = nullptr;
				comboBoxOnlineIP = nullptr;

				if(GameSpyIsOverlayOpen(GSOVERLAY_OPTIONS))
					GameSpyCloseOverlay(GSOVERLAY_OPTIONS);
				else
				{
					DestroyOptionsLayout();
				}

			}
			else if (controlID == buttonAccept )
			{
				saveOptions();

				if (pref)
				{
					pref->write();
					delete pref;
					pref = nullptr;
				}

				comboBoxLANIP = nullptr;
				comboBoxOnlineIP = nullptr;

				if(!TheGameLogic->isInGame() || TheGameLogic->isInShellGame())
					destroyQuitMenu(); // if we're in a game, the change res then enter the same kind of game, we nee the quit menu to be gone.


				if(GameSpyIsOverlayOpen(GSOVERLAY_OPTIONS))
					GameSpyCloseOverlay(GSOVERLAY_OPTIONS);
				else
				{
					DestroyOptionsLayout();
					if (dispChanged)
					{
						DoResolutionDialog();
					}
				}

			}
			else if (controlID == buttonDefaults )
			{
				setDefaults();
			}
			else if (controlID == ButtonAdvancedAcceptID )
			{
				acceptAdvancedOptions();

			}
			else if (controlID == ButtonAdvancedCancelID )
			{
				cancelAdvancedOptions();
			}
			else if ( controlID == buttonKeyboardOptionsMenu )
			{
				TheShell->push( "Menus/KeyboardOptionsMenu.wnd" );
			}
			else if ( controlID == buttonExtrasMenu )
			{
				TheShell->push( "Menus/ExtrasMenu.wnd" );
			}
#if defined(__ANDROID__)
			else if ( handleOptionsTabClick( controlID ) )
			{
			}
#endif
			else if(controlID == checkDrawAnchorID )
      {
        if( GadgetCheckBoxIsChecked( control ) )
        {
          	TheInGameUI->setDrawRMBScrollAnchor(true);
          	(*pref)["DrawScrollAnchor"] = "yes";
        }
				else
        {
          	TheInGameUI->setDrawRMBScrollAnchor(false);
          	(*pref)["DrawScrollAnchor"] = "no";
        }
      }
			else if(controlID == checkMoveAnchorID )
      {
        if( GadgetCheckBoxIsChecked( control ) )
        {
          	TheInGameUI->setMoveRMBScrollAnchor(true);
          	(*pref)["MoveScrollAnchor"] = "yes";
        }
				else
        {
          	TheInGameUI->setMoveRMBScrollAnchor(false);
          	(*pref)["MoveScrollAnchor"] = "no";
        }
      }
			else if(controlID == checkSaveCameraID )
      {
        if( GadgetCheckBoxIsChecked( control ) )
        {
          	TheWritableGlobalData->m_saveCameraInReplay = true;
          	(*pref)["SaveCameraInReplays"] = "yes";
        }
				else
        {
          	TheWritableGlobalData->m_saveCameraInReplay = false;
          	(*pref)["SaveCameraInReplays"] = "no";
        }
      }
			else if(controlID == checkUseCameraID )
      {
        if( GadgetCheckBoxIsChecked( control ) )
        {
          	TheWritableGlobalData->m_useCameraInReplay = true;
          	(*pref)["UseCameraInReplays"] = "yes";
        }
				else
        {
          	TheWritableGlobalData->m_useCameraInReplay = false;
          	(*pref)["UseCameraInReplays"] = "no";
        }
      }
			else if (controlID == buttonFirewallRefreshID)
			{
				// setting the behavior to unknown will force the firewall helper to detect the firewall behavior
				// the next time we log into gamespy/WOL/whatever.
				char num[16];
				num[0] = 0;
				TheWritableGlobalData->m_firewallBehavior = FirewallHelperClass::FIREWALL_TYPE_UNKNOWN;
				itoa(TheGlobalData->m_firewallBehavior, num, 10);
				AsciiString numstr;
				numstr = num;
				(*pref)["FirewallBehavior"] = numstr;
			}
			break;

		}

		default:
			return MSG_IGNORED;

	}

	return MSG_HANDLED;

}
