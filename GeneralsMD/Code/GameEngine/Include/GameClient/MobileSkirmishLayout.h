#pragma once

// GeneralsX @feature Codex 08/11/2026 Phone skirmish cards reuse the retail gadgets.
class GameWindow;
namespace MobileSkirmishLayout
{
void init( GameWindow *root );
void shutdown();
void constrainSlots();
void refresh();
bool addPlayer( int controlID );
}
