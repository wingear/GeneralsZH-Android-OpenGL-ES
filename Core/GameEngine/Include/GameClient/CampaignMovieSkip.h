#pragma once

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if RTS_ZEROHOUR && (defined(__ANDROID__) || (defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE))
#define GX_CAMPAIGN_MOVIE_SKIP 1

namespace CampaignMovieSkip
{
	void setEnabled( Bool enabled );
	Bool isEnabled();
	void setTouchHeld( Bool held );
	Bool consumeRequest();
	void updateScriptedScene();
	Bool trySkipScriptedScene();
	Bool isFastForwarding();
	Bool shouldOmitSceneRender();
	void drawHint();
	void drawTransition( Bool canReveal );
}
#endif
