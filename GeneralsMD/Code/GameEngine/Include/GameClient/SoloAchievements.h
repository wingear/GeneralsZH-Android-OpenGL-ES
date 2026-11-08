#pragma once

// GeneralsX @feature Codex 03/11/2026 Standalone solo statistics and battle honors.
#include "Common/UnicodeString.h"
class GameWindow;
class WindowLayout;
void SoloAchievementsInit( WindowLayout *layout, void *userData );
void SoloAchievementsUpdate( WindowLayout *layout, void *userData );
void SoloAchievementsShutdown( WindowLayout *layout, void *userData );

UnicodeString GetBattleHonorDescription( int battleHonor, int extraValue );
namespace SoloAchievements
{
void createButton( GameWindow *parent );
void shutdown();
bool handleButton( int id );
}
