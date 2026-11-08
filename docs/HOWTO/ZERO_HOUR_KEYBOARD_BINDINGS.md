# Zero Hour keyboard bindings (installed Android data)

Extracted from the installed INIZH.big and EnglishZH.big archives, 2026-11-02. These are data bindings, not a claim that every command is enabled in the current build. Button accelerators are context-sensitive and come from the ampersand in the localized TextLabel. Debug mappings require a debug-enabled build.

## Global command mappings

| Keys | Action | Internal command |
|---|---|---|
| SHIFT+CTRL+BACKSPACE | DEMO_INSTANT_QUIT | `DEMO_INSTANT_QUIT` |
| CTRL+F1 | Set view bookmark map position 1 | `SAVE_VIEW1` |
| CTRL+F2 | Set view bookmark map position 2 | `SAVE_VIEW2` |
| CTRL+F3 | Set view bookmark map position 3 | `SAVE_VIEW3` |
| CTRL+F4 | Set view bookmark map position 4 | `SAVE_VIEW4` |
| CTRL+F5 | SAVE_VIEW5 | `SAVE_VIEW5` |
| CTRL+F6 | SAVE_VIEW6 | `SAVE_VIEW6` |
| CTRL+F7 | SAVE_VIEW7 | `SAVE_VIEW7` |
| CTRL+F8 | SAVE_VIEW8 | `SAVE_VIEW8` |
| F1 | View bookmarked map position 1 | `VIEW_VIEW1` |
| F2 | View bookmarked map position 2 | `VIEW_VIEW2` |
| F3 | View bookmarked map position 3 | `VIEW_VIEW3` |
| F4 | View bookmarked map position 4 | `VIEW_VIEW4` |
| F5 | VIEW_VIEW5 | `VIEW_VIEW5` |
| F6 | VIEW_VIEW6 | `VIEW_VIEW6` |
| F7 | VIEW_VIEW7 | `VIEW_VIEW7` |
| F8 | VIEW_VIEW8 | `VIEW_VIEW8` |
| CTRL+0 | Creates team 0 from currently selected units | `CREATE_TEAM0` |
| CTRL+1 | Creates team 1 from currently selected units | `CREATE_TEAM1` |
| CTRL+2 | Creates team 2 from currently selected units | `CREATE_TEAM2` |
| CTRL+3 | Creates team 3 from currently selected units | `CREATE_TEAM3` |
| CTRL+4 | Creates team 4 from currently selected units | `CREATE_TEAM4` |
| CTRL+5 | Creates team 5 from currently selected units | `CREATE_TEAM5` |
| CTRL+6 | Creates team 6 from currently selected units | `CREATE_TEAM6` |
| CTRL+7 | Creates team 7 from currently selected units | `CREATE_TEAM7` |
| CTRL+8 | Creates team 8 from currently selected units | `CREATE_TEAM8` |
| CTRL+9 | Creates team 9 from currently selected units | `CREATE_TEAM9` |
| 0 | Select members of team 0 | `SELECT_TEAM0` |
| 1 | Select members of team 1 | `SELECT_TEAM1` |
| 2 | Select members of team 2 | `SELECT_TEAM2` |
| 3 | Select members of team 3 | `SELECT_TEAM3` |
| 4 | Select members of team 4 | `SELECT_TEAM4` |
| 5 | Select members of team 5 | `SELECT_TEAM5` |
| 6 | Select members of team 6 | `SELECT_TEAM6` |
| 7 | Select members of team 7 | `SELECT_TEAM7` |
| 8 | Select members of team 8 | `SELECT_TEAM8` |
| 9 | Select members of team 9 | `SELECT_TEAM9` |
| SHIFT+0 | ADD_TEAM0 | `ADD_TEAM0` |
| SHIFT+1 | ADD_TEAM1 | `ADD_TEAM1` |
| SHIFT+2 | ADD_TEAM2 | `ADD_TEAM2` |
| SHIFT+3 | ADD_TEAM3 | `ADD_TEAM3` |
| SHIFT+4 | ADD_TEAM4 | `ADD_TEAM4` |
| SHIFT+5 | ADD_TEAM5 | `ADD_TEAM5` |
| SHIFT+6 | ADD_TEAM6 | `ADD_TEAM6` |
| SHIFT+7 | ADD_TEAM7 | `ADD_TEAM7` |
| SHIFT+8 | ADD_TEAM8 | `ADD_TEAM8` |
| SHIFT+9 | ADD_TEAM9 | `ADD_TEAM9` |
| ALT+0 | Center Team 0 | `VIEW_TEAM0` |
| ALT+1 | Center Team 1 | `VIEW_TEAM1` |
| ALT+2 | Center Team 2 | `VIEW_TEAM2` |
| ALT+3 | Center Team 3 | `VIEW_TEAM3` |
| ALT+4 | Center Team 4 | `VIEW_TEAM4` |
| ALT+5 | Center Team 5 | `VIEW_TEAM5` |
| ALT+6 | Center Team 6 | `VIEW_TEAM6` |
| ALT+7 | Center Team 7 | `VIEW_TEAM7` |
| ALT+8 | Center Team 8 | `VIEW_TEAM8` |
| ALT+9 | Center Team 9 | `VIEW_TEAM9` |
| E | Selects units by type. Double left click a unit to select all of the same type | `SELECT_MATCHING_UNITS` |
| CTRL+RIGHT | Select the next object | `SELECT_NEXT_UNIT` |
| CTRL+LEFT | Select the previous unit | `SELECT_PREV_UNIT` |
| CTRL+DOWN | Select the previous unit | `SELECT_PREV_WORKER` |
| CTRL+UP | Select the next object | `SELECT_NEXT_WORKER` |
| CTRL+H | SELECT_HERO | `SELECT_HERO` |
| H | Center the view about the player's base | `VIEW_COMMAND_CENTER` |
| SPACE | Center the tactical view on the last radar event | `VIEW_LAST_RADAR_EVENT` |
| X | Select all eligible combat units (stock description is stale) | `SELECT_ALL` |
| S | Stop the selected object(s) | `STOP` |
| CTRL+F | Create a formation of the selected units and they will retain it as they move | `CREATE_FORMATION` |
| BACKSPACE | CHAT_ALLIES | `CHAT_ALLIES` |
| ENTER | CHAT_EVERYONE | `CHAT_EVERYONE` |
| TAB | DIPLOMACY | `DIPLOMACY` |
| CTRL+B | PLACE_BEACON | `PLACE_BEACON` |
| DEL | DELETE_BEACON | `DELETE_BEACON` |
| ESC | Display Game Options Dialog | `OPTIONS` |
| F9 | Toggles the In Game Control Bar on/off | `TOGGLE_CONTROL_BAR` |
| CTRL | BEGIN_FORCEATTACK | `BEGIN_FORCEATTACK` |
| CTRL | END_FORCEATTACK | `END_FORCEATTACK` |
| ALT | BEGIN_WAYPOINTS | `BEGIN_WAYPOINTS` |
| ALT | END_WAYPOINTS | `END_WAYPOINTS` |
| SHIFT | BEGIN_PREFER_SELECTION | `BEGIN_PREFER_SELECTION` |
| SHIFT | END_PREFER_SELECTION | `END_PREFER_SELECTION` |
| F12 | Take a snapshot of the game screen | `TAKE_SCREENSHOT` |
| CTRL+C | Commands your forces to exult over your great deeds | `ALL_CHEER` |
| KP4 | BEGIN_CAMERA_ROTATE_LEFT | `BEGIN_CAMERA_ROTATE_LEFT` |
| KP4 | END_CAMERA_ROTATE_LEFT | `END_CAMERA_ROTATE_LEFT` |
| KP6 | BEGIN_CAMERA_ROTATE_RIGHT | `BEGIN_CAMERA_ROTATE_RIGHT` |
| KP6 | END_CAMERA_ROTATE_RIGHT | `END_CAMERA_ROTATE_RIGHT` |
| KP8 | BEGIN_CAMERA_ZOOM_IN | `BEGIN_CAMERA_ZOOM_IN` |
| KP8 | END_CAMERA_ZOOM_IN | `END_CAMERA_ZOOM_IN` |
| KP2 | BEGIN_CAMERA_ZOOM_OUT | `BEGIN_CAMERA_ZOOM_OUT` |
| KP2 | END_CAMERA_ZOOM_OUT | `END_CAMERA_ZOOM_OUT` |
| KP5 | CAMERA_RESET | `CAMERA_RESET` |
| SHIFT+ALT+CTRL+T | TOGGLE_CAMERA_TRACKING_DRAWABLE | `TOGGLE_CAMERA_TRACKING_DRAWABLE` |
| F | TOGGLE_FAST_FORWARD_REPLAY | `TOGGLE_FAST_FORWARD_REPLAY` |

## Context-sensitive command button accelerators

The same key can mean different things for different selected objects. Repeated command IDs are retained to include faction/general and campaign variants. A button without a marked accelerator is not assigned a key by this table.

| Key | Button label | Command button ID |
|---|---|---|
| B | Fuel Air Bomb | `Command_DaisyCutter` |
| B | Mother Of All Bombs | `Command_FAKECOMMAND_PurchaseScienceMOAB` |
| L | Leaflet Drop | `Early_Command_LeafletDrop` |
| L | Leaflet Drop | `Command_LeafletDrop` |
| P | Particle Cannon | `Command_FireParticleUplinkCannon` |
| N | Napalm Strike | `Command_NapalmStrike` |
| O | Paradrop | `Command_Paradrop` |
| I | Cluster Mines | `Command_ClusterMines` |
| U | EMP Pulse | `Command_EMPPulse` |
| A | A10 Missile Strike | `Command_A10ThunderboltMissileStrike` |
| G | Spectre Gunship | `Command_SpectreGunship` |
| T | Carpet Bomb | `Command_CarpetBomb` |
| T | Carpet Bomb | `Command_ChinaCarpetBomb` |
| T | Carpet Bomb | `Early_Command_ChinaCarpetBomb` |
| K | Nuke Bomber | `Nuke_Command_ChinaCarpetBomb` |
| N | Detonate Nuke | `Command_DetonateConvoyTruckNuke` |
| N | Nuclear Missile | `Command_NeutronMissile` |
| U | SCUD Storm | `Command_ScudStorm` |
| B | Artillery Barrage | `Command_ArtilleryBarrage` |
| Y | Frenzy | `Command_Frenzy` |
| Y | Frenzy | `Early_Command_Frenzy` |
| C | Cash Hack | `Command_CashHack` |
| S | Spy Satellite | `Command_SpySatelliteScan` |
| D | CommunicationsDownload | `Command_CommunicationsDownload` |
| D | CommunicationsDownload | `Command_CommunicationsDownloadFromShortcut` |
| Y | Spy Drone | `Command_SpyDrone` |
| C | Radar Scan | `Command_RadarVanScan` |
| N | Detonate Now! | `Command_DetonateFakeBuilding` |
| B | Become Real Command Center | `Command_BecomeRealGLACommandCenter` |
| B | Become Real Barracks | `Command_BecomeRealGLABarracks` |
| B | Become Real Supply Stash | `Command_BecomeRealGLASupplyStash` |
| B | Become Real Arms Dealer | `Command_BecomeRealGLAArmsDealer` |
| B | Become Real Black Market | `Command_BecomeRealGLABlackMarket` |
| E | Emergency Repair | `Command_EmergencyRepair` |
| E | Emergency Repair | `Early_Command_EmergencyRepair` |
| A | Ambush | `Command_Ambush` |
| G | GPS Scrambler | `Command_GPSScrambler` |
| B | Anthrax Bomb | `Command_AnthraxBomb` |
| C | Intelligence | `Command_CIAIntelligence` |
| P | Proximity Fuse | `Command_SetDemoTrapProximityDetonation` |
| M | Manual Control | `Command_SetDemoTrapManualDetonation` |
| D | Detonate! | `Command_DetonateDemoTrap` |
| L | Laser Missile Attack | `Command_AmericaMissileDefenderLaserGuidedMissiles` |
| D | Disable Building | `Command_AmericaTankMicrowaveDisableBuilding` |
| D | Disable Vehicle | `Command_ChinaTankECMDisableVehicle` |
| B | Bombardment Battle Plan | `Command_InitiateBattlePlanBombardment` |
| O | Hold The Line Battle Plan | `Command_InitiateBattlePlanHoldTheLine` |
| D | Search and Destroy Plan | `Command_InitiateBattlePlanSearchAndDestroy` |
| R | Rally Point | `Command_SetRallyPoint` |
| O | Overcharge | `Command_Overcharge` |
| M | Mother Of All Bombs | `Command_UpgradeAmericaMOAB` |
| U | Supply Lines | `Command_UpgradeAmericaSupplyLines` |
| N | Sentry Drone Gun | `Command_UpgradeAmericaSentryDroneGun` |
| A | Advanced Training | `Command_UpgradeAmericaAdvancedTraining` |
| R | Drone Armor | `Command_UpgradeAmericaDroneArmor` |
| C | Control Rods | `Command_UpgradeAmericaAdvancedControlRods` |
| F | Flash-Bang Grenades | `Command_UpgradeAmericaRangerFlashBangGrenade` |
| P | Composite Armor | `Command_UpgradeAmericaCompositeArmor` |
| I | Chemical Suits | `Command_UpgradeAmericaChemicalSuits` |
| C | Capture Building | `Command_UpgradeAmericaRangerCaptureBuilding` |
| I | TOW Missile | `Command_UpgradeAmericaTOWMissile` |
| P | Rocket Pods | `Command_UpgradeComancheRocketPods` |
| L | Laser Missiles | `Command_UpgradeAmericaLaserMissiles` |
| L | Laser Missiles | `AirF_Command_UpgradeAmericaLaserMissiles` |
| U | Bunker Busters | `Command_UpgradeAmericaBunkerBusters` |
| O | Countermeasures | `Command_UpgradeAmericaCountermeasures` |
| C | Capture Building | `Command_UpgradeChinaRedguardCaptureBuilding` |
| L | Land Mines | `Command_UpgradeChinaMines` |
| C | Gattling Cannon | `Command_UpgradeChinaOverlordGattlingCannon` |
| T | Propaganda Tower | `Command_UpgradeChinaOverlordPropagandaTower` |
| B | Battle Bunker | `Command_UpgradeChinaOverlordBattleBunker` |
| A | Radar | `Command_UpgradeChinaRadar` |
| S | Satellite Hack I | `Command_UpgradeChinaSatelliteHackOne` |
| S | Satellite Hack II | `Command_UpgradeChinaSatelliteHackTwo` |
| N | Nationalism | `Command_UpgradeChinaNationalism` |
| P | Patriotism | `Command_UpgradeChinaFanaticism` |
| A | MiG Armor | `Command_UpgradeChinaAircraftArmor` |
| N | Black Napalm | `Command_UpgradeChinaBlackNapalm` |
| C | Chain Guns | `Command_UpgradeChinaChainGuns` |
| B | Subliminal Messaging | `Command_UpgradeChinaSubliminalMessaging` |
| U | Uranium Shells | `Command_UpgradeChinaUraniumShells` |
| S | Neutron Shells | `Command_UpgradeChinaNeutronShells` |
| M | Neutron Mines | `Command_UpgradeEMPMines` |
| T | Nuclear Tanks | `Command_UpgradeChinaNuclearTanks` |
| U | Uranium Shells | `Tank_Command_UpgradeChinaUraniumShells` |
| T | Nuclear Tanks | `Tank_Command_UpgradeChinaNuclearTanks` |
| D | Disguise as Vehicle | `Command_DisguiseAsVehicle` |
| N | Detonate Now! | `Command_BombTruckDetonateNow` |
| F | Switch to Fake Structures | `Command_UpgradeGLAWorkerFakeCommandSet` |
| R | Switch to Real Structures | `Command_UpgradeGLAWorkerRealCommandSet` |
| B | BioBombs | `Command_UpgradeGLABombTruckBioBomb` |
| O | High Explosive Bomb | `Command_UpgradeGLABombTruckHighExplosiveBomb` |
| N | Camo Netting | `Command_UpgradeGLACamoNetting` |
| C | Radar Scan | `Command_UpgradeGLARadarVanScan` |
| K | Scorpion Rocket | `Command_UpgradeGLAScorpionRocket` |
| O | Booby Trap | `Command_UpgradeGLAInfantryRebelBoobyTrapAttack` |
| E | Fortified Structure | `Command_UpgradeGLAFortifiedStructure` |
| A | Buggy Ammo | `Command_UpgradeGLABuggyAmmo` |
| R | AP Rockets | `Command_UpgradeGLAAPRockets` |
| T | Toxin Shells | `Command_UpgradeGLAToxinShells` |
| S | Worker Shoes | `Command_UpgradeGLAWorkerShoes` |
| A | Anthrax Beta | `Command_UpgradeGLAAnthraxBeta` |
| B | AP Bullets | `Command_UpgradeGLAAPBullets` |
| J | Junk Repair | `Command_UpgradeGLAJunkRepair` |
| C | Camouflage | `Command_UpgradeGLACamouflage` |
| M | Arm the Mob | `Command_UpgradeGLAArmTheMob` |
| C | Capture Building | `Command_UpgradeGLARebelCaptureBuilding` |
| V | Evacuate | `Command_ScuttleCombatBike` |
| V | Evacuate | `Command_Evacuate` |
| V | Evacuate | `Command_TunnelEvacuate` |
| V | Evacuate | `Command_EmptyCrawler` |
| V | Evacuate | `Command_ChinookUnload` |
| C | Combat Drop | `Command_CombatDrop` |
| G | Guard | `Command_Guard` |
| C | Guard Close | `Command_GuardWithoutPursuit` |
| R | Guard Air | `Command_GuardFlyingUnitsOnly` |
| A | Attack Move | `Command_AttackMove` |
| S | Stop | `Command_Stop` |
| S | Stop | `Command_StrategyCenter_Stop` |
| L | Clear Mines | `Command_DisarmMinesAtPosition` |
| C | Capture Building | `Command_AmericaRangerCaptureBuilding` |
| M | Machine Gun | `Command_AmericaRangerSwitchToMachineGun` |
| F | Flash-Bang Grenade | `Command_AmericaRangerSwitchToFlagBangGrenades` |
| R | Fire Rockets | `Command_AmericaVehicleComancheFireRocketPods` |
| N | Nuclear Shell | `Command_ChinaNukeWarhead` |
| E | Neutron Shells | `Command_ChinaNeutronWarhead` |
| P | Explosive Warhead | `Command_GLAExplosiveWarhead` |
| N | Anthrax Warhead | `Command_GLAAnthraxWarhead` |
| C | Contaminate | `Command_GLAToxinTractorContaminateGround` |
| C | Capture Building | `Command_GLAInfantryRebelCaptureBuilding` |
| C | Car Bomb | `Command_GLAInfantryTerroristMakeCarBomb` |
| B | Sabotage Building | `Command_SabotageBuilding` |
| J | Hijack | `Command_GLAInfantryHijack` |
| N | Sniper Attack | `Command_GLAInfantryJarmenKellSnipeVehicleAttack` |
| N | Fire Napalm | `Command_ChinaJetMIGFireNapalmMissile` |
| C | Capture Building | `Command_ChinaInfantryRedGuardCaptureBuilding` |
| C | Capture Building | `Command_ChinaInfantryBlackLotusCaptureHack` |
| V | Vehicle Hack | `Command_ChinaInfantryBlackLotusVehicleHack` |
| K | Cash Hack | `Command_ChinaInfantryBlackLotusCashHack` |
| I | Hack Internet | `Command_ChinaInfantryHackerInternetHack` |
| D | Disable Building | `Command_ChinaInfantryHackerDisableBuilding` |
| V | Vehicle Hack | `Infa_Command_ChinaInfantryHackerVehicleHack` |
| F | Fire Wall | `Command_ChinaDragonTankFireWall` |
| T | TNT Attack | `Command_ChinaInfantryTankHunterTNTAttack` |
| B | Booby Trap Attack | `Command_GLAInfantryRebelBoobyTrapAttack` |
| K | Knife Attack | `Command_ColonelBurtonKnifeAttack` |
| T | Timed Demo Charge | `Command_ColonelBurtonTimedDemoCharge` |
| R | Remote Demo Charge | `Command_ColonelBurtonRemoteDemoCharge` |
| D | Detonate Charges | `Command_ColonelBurtonDetonateCharges` |
| T | Timed Demo Charge | `Command_CIAAgentTimedDemoCharge` |
| R | Remote Demo Charge | `Command_CIAAgentRemoteDemoCharge` |
| D | Detonate Charges | `Command_CIAAgentDetonateCharges` |
| C | Clean Toxins | `Command_AmbulanceCleanupArea` |
| C | Cancel Build | `Command_CancelConstruction` |
| C | Command Center | `Command_ConstructAmericaCommandCenter` |
| R | Cold Fusion Reactor | `Command_ConstructAmericaPowerPlant` |
| B | Barracks | `Command_ConstructAmericaBarracks` |
| U | Supply Center | `Command_ConstructAmericaSupplyCenter` |
| F | Security Fence | `Command_ConstructAmericaWall` |
| A | War Factory | `Command_ConstructAmericaWarFactory` |
| M | Patriot Missile System | `Command_ConstructAmericaPatriotBattery` |
| I | Fire Base | `Command_ConstructAmericaFireBase` |
| F | Air Field | `Command_ConstructAmericaAirfield` |
| P | Particle Cannon | `Command_ConstructAmericaParticleCannonUplink` |
| Y | Strategy Center | `Command_ConstructAmericaStrategyCenter` |
| Z | Supply Drop Zone | `Command_ConstructAmericaSupplyDropZone` |
| C | Command Center | `Command_ConstructGLACommandCenter` |
| C | Fake Command Center | `Command_ConstructFakeGLACommandCenter` |
| D | Demo Trap | `Command_ConstructGLADemoTrap` |
| B | Barracks | `Command_ConstructGLABarracks` |
| B | Fake Barracks | `Command_ConstructFakeGLABarracks` |
| U | Supply Stash | `Command_ConstructGLASupplyStash` |
| U | Fake Supply Stash | `Command_ConstructFakeGLASupplyStash` |
| B | Burning Barricade | `Command_ConstructGLABurningBarricade` |
| A | Arms Dealer | `Command_ConstructGLAArmsDealer` |
| A | Fake Arms Dealer | `Command_ConstructFakeGLAArmsDealer` |
| C | Command Center | `Command_ConstructChinaCommandCenter` |
| I | Internet Center | `Command_ConstructChinaInternetCenter` |
| R | Nuclear Reactor | `Command_ConstructChinaPowerPlant` |
| B | Barracks | `Command_ConstructChinaBarracks` |
| U | Supply Center | `Command_ConstructChinaSupplyCenter` |
| L | Concrete Wall | `Command_ConstructChinaConcreteWall` |
| A | War Factory | `Command_ConstructChinaWarFactory` |
| K | Bunker | `Command_ConstructChinaBunker` |
| P | Propaganda Center | `Command_ConstructChinaPropagandaCenter` |
| F | Air Field | `Command_ConstructChinaAirfield` |
| G | Tactical Nuke MiG | `Command_UpgradeChinaTacticalNukeMig` |
| G | Gattling Cannon | `Command_ConstructChinaGattlingCannon` |
| M | Nuclear Missile | `Command_ConstructChinaNuclearMissileLauncher` |
| T | Speaker Tower | `Command_ConstructChinaSpeakerTower` |
| N | Tunnel Network | `Command_ConstructGLATunnelNetwork` |
| P | Palace | `Command_ConstructGLAPalace` |
| M | Black Market | `Command_ConstructGLABlackMarket` |
| M | Fake Black Market | `Command_ConstructFakeGLABlackMarket` |
| T | Stinger Site | `Command_ConstructGLAStingerSite` |
| O | SCUD Storm | `Command_ConstructGLAScudStorm` |
| G | Ranger | `Command_ConstructAmericaInfantryRanger` |
| D | Construction Dozer | `Command_ConstructAmericaDozer` |
| K | Worker | `Command_ConstructGLAWorker` |
| D | Construction Dozer | `Command_ConstructChinaDozer` |
| S | Scorpion | `Command_ConstructGLATankScorpion` |
| B | Rocket Buggy | `Command_ConstructGLAVehicleRocketBuggy` |
| Y | Combat Cycle | `Command_ConstructGLAVehicleCombatBike` |
| Y | Combat Cycle | `Command_ConstructGLAVehicleCombatBikeRocket` |
| Y | Combat Cycle | `Command_ConstructGLAVehicleCombatBikeTerrorist` |
| V | Radar Van | `Command_ConstructGLAVehicleRadarVan` |
| O | Overlord | `Command_ConstructChinaTankOverlord` |
| G | Gattling Tank | `Command_ConstructChinaTankGattling` |
| B | Rebel | `Command_ConstructGLAInfantryRebel` |
| S | Saboteur | `Command_ConstructGLAInfantrySaboteur` |
| G | Red Guard | `Command_ConstructChinaInfantryRedguard` |
| A | Hacker | `Command_ConstructChinaInfantryHacker` |
| C | Chinook | `Command_ConstructAmericaVehicleChinook` |
| T | Supply Truck | `Command_ConstructChinaVehicleSupplyTruck` |
| C | Crusader | `Command_ConstructAmericaTankCrusader` |
| P | Paladin | `Command_ConstructAmericaVehiclePaladin` |
| G | Avenger | `Command_ConstructAmericaVehicleAvenger` |
| M | Microwave Tank | `Command_ConstructAmericaVehicleMicrowave` |
| T | Raptor | `Command_ConstructAmericaJetRaptor` |
| B | Aurora Bomber | `Command_ConstructAmericaJetAurora` |
| F | Stealth Fighter | `Command_ConstructAmericaJetStealthFighter` |
| C | Comanche | `Command_ConstructAmericaVehicleComanche` |
| M | Missile Defender | `Command_ConstructAmericaInfantryMissileDefender` |
| P | Pathfinder | `Command_ConstructAmericaInfantryPathfinder` |
| N | Colonel Burton | `Command_ConstructAmericaInfantryColonelBurton` |
| T | Tomahawk | `Command_ConstructAmericaVehicleTomahawk` |
| V | Humvee | `Command_ConstructAmericaVehicleHumvee` |
| S | Sentry Drone | `Command_ConstructAmericaVehicleSentryDrone` |
| A | Ambulance | `Command_ConstructAmericaVehicleMedic` |
| D | Scout Drone | `Command_ConstructAmericaVehicleScoutDrone` |
| B | Battle Drone | `Command_ConstructAmericaVehicleBattleDrone` |
| F | Hellfire Drone | `Command_ConstructAmericaVehicleHellfireDrone` |
| X | Helix | `Command_ConstructChinaVehicleHelix` |
| C | Gattling Cannon | `Command_UpgradeChinaHelixGattlingCannon` |
| T | Propaganda Tower | `Command_UpgradeChinaHelixPropagandaTower` |
| B | Battle Bunker | `Command_UpgradeChinaHelixBattleBunker` |
| N | Napalm Bomb | `Command_UpgradeChinaHelixNapalmBomb` |
| D | Drop a Napalm Bomb | `Command_ChinaHelixDropNapalmBomb` |
| G | MiG | `Command_ConstructChinaJetMIG` |
| B | Black Lotus | `Command_ConstructChinaInfantryBlackLotus` |
| T | Tank Hunter | `Command_ConstructChinaInfantryTankHunter` |
| I | Inferno Cannon | `Command_ConstructChinaVehicleInfernoCannon` |
| U | Nuke Cannon | `Command_ConstructChinaVehicleNukeLauncher` |
| T | Troop Crawler | `Command_ConstructChinaVehicleTroopCrawler` |
| S | Listening Outpost | `Command_ConstructChinaVehicleListeningOutpost` |
| D | Dragon Tank | `Command_ConstructChinaTankDragon` |
| T | Terrorist | `Command_ConstructGLAInfantryTerrorist` |
| G | RPG Trooper | `Command_ConstructGLAInfantryRPGTrooper` |
| Y | Angry Mob | `Command_ConstructGLAInfantryAngryMob` |
| I | Hijacker | `Command_ConstructGLAInfantryHijacker` |
| J | Jarmen Kell | `Command_ConstructGLAInfantryJarmenKell` |
| A | Toxin Tractor | `Command_ConstructGLAVehicleToxinTruck` |
| B | Battlemaster | `Command_ConstructChinaTankBattleMaster` |
| E | ECM | `Command_ConstructChinaTankECM` |
| M | Marauder Tank | `Command_ConstructGLATankMarauder` |
| T | Technical | `Command_ConstructGLAVehicleTechnical` |
| U | Quad Cannon | `Command_ConstructGLAVehicleQuadCannon` |
| O | Bomb Truck | `Command_ConstructGLAVehicleBombTruck` |
| E | Battle Bus | `Command_ConstructGLAVehicleBattleBus` |
| L | SCUD Launcher | `Command_ConstructGLAVehicleScudLauncher` |
| B | Fuel Air Bomb | `Command_PurchaseScienceDaisyCutter` |
| T | Sneak Attack | `Command_SneakAttack` |
| C | Gattling Cannon | `Tank_Command_UpgradeChinaOverlordGattlingCannon` |
| T | Troop Crawler | `Tank_Command_ConstructChinaVehicleTroopCrawler` |
| D | Construction Dozer | `Tank_Command_ConstructChinaDozer` |
| B | Battlemaster | `Tank_Command_ConstructChinaTankBattleMaster` |
| O | Emperor Overlord | `Tank_Command_ConstructChinaTankEmperor` |
| P | Propaganda Center | `Tank_Command_ConstructChinaPropagandaCenter` |
| A | War Factory | `Tank_Command_ConstructChinaWarFactory` |
| C | Command Center | `Tank_Command_ConstructChinaCommandCenter` |
| G | Gattling Tank | `Tank_Command_ConstructChinaTankGattling` |
| E | ECM | `Tank_Command_ConstructChinaTankECM` |
| B | Barracks | `Tank_Command_ConstructChinaBarracks` |
| A | Hacker | `Tank_Command_ConstructChinaInfantryHacker` |
| B | Black Lotus | `Tank_Command_ConstructChinaInfantryBlackLotus` |
| G | Red Guard | `Tank_Command_ConstructChinaInfantryRedguard` |
| M | Nuclear Missile | `Tank_Command_ConstructChinaNuclearMissileLauncher` |
| A | Autoloader | `Tank_Command_UpgradeChinaAutoLoader` |
| T | Speaker Tower | `Tank_Command_ConstructChinaSpeakerTower` |
| P | Tank Drop | `Tank_Command_TankParadrop` |
| C | Command Center | `GC_Slth_Command_ConstructGLACommandCenter` |
| U | Supply Stash | `GC_Slth_Command_ConstructGLASupplyStash` |
| N | Camo Netting | `Command_UpgradeCamoNetting` |
| B | Barracks | `GC_Slth_Command_ConstructGLABarracks` |
| T | Stinger Site | `GC_Slth_Command_ConstructGLAStingerSite` |
| N | Tunnel Network | `GC_Slth_Command_ConstructGLATunnelNetwork` |
| A | Arms Dealer | `GC_Slth_Command_ConstructGLAArmsDealer` |
| D | Demo Trap | `GC_Slth_Command_ConstructGLADemoTrap` |
| P | Palace | `GC_Slth_Command_ConstructGLAPalace` |
| M | Black Market | `GC_Slth_Command_ConstructGLABlackMarket` |
| O | SCUD Storm | `GC_Slth_Command_ConstructGLAScudStorm` |
| K | Worker | `GC_Slth_Command_ConstructGLAWorker` |
| G | RPG Trooper | `GC_Slth_Command_ConstructGLAInfantryRPGTrooper` |
| J | Jarmen Kell | `GC_Slth_Command_ConstructGLAInfantryJarmenKell` |
| S | Sniper | `GC_Slth_Command_ConstructGLAInfantrySniper` |
| T | Terrorist | `GC_Slth_Command_ConstructGLAInfantryTerrorist` |
| B | Rebel | `GC_Slth_Command_ConstructGLAInfantryRebel` |
| I | Hijacker | `GC_Slth_Command_ConstructGLAInfantryHijacker` |
| V | Radar Van | `GC_Slth_Command_ConstructGLAVehicleRadarVan` |
| T | Technical | `GC_Slth_Command_ConstructGLAVehicleTechnical` |
| E | Battle Bus | `GC_Slth_Command_ConstructGLAVehicleBattleBus` |
| Y | Combat Cycle | `GC_Slth_Command_ConstructGLAVehicleCombatBike` |
| Y | Combat Cycle | `GC_Slth_Command_ConstructGLAVehicleCombatBikeRocket` |
| Y | Combat Cycle | `GC_Slth_Command_ConstructGLAVehicleCombatBikeTerrorist` |
| U | Quad Cannon | `GC_Slth_Command_ConstructGLAVehicleQuadCannon` |
| C | Quan Cannon Sniping | `GC_Slth_Command_UpgradeGLAQuadCannonSnipeGun` |
| D | Disguise as Vehicle | `GC_Slth_Command_DisguiseAsVehicle` |
| N | Sentry Drone Gun | `AirF_Command_UpgradeAmericaSentryDroneGun` |
| S | Stealth Upgrade | `AirF_Command_UpgradeStealthComanche` |
| L | Laser Missile Attack | `AirF_Command_AmericaMissileDefenderLaserGuidedMissiles` |
| P | Pathfinder | `AirF_Command_ConstructAmericaInfantryPathfinder` |
| C | Command Center | `AirF_Command_ConstructAmericaCommandCenter` |
| B | Barracks | `AirF_Command_ConstructAmericaBarracks` |
| Y | Strategy Center | `AirF_Command_ConstructAmericaStrategyCenter` |
| I | Fire Base | `AirF_Command_ConstructAmericaFireBase` |
| M | Patriot Missile System | `AirF_Command_ConstructAmericaPatriotBattery` |
| Z | Supply Drop Zone | `AirF_Command_ConstructAmericaSupplyDropZone` |
| P | Particle Cannon | `AirF_Command_ConstructAmericaParticleCannonUplink` |
| F | Air Field | `AirF_Command_ConstructAmericaAirfield` |
| D | Construction Dozer | `AirF_Command_ConstructAmericaDozer` |
| G | Ranger | `AirF_Command_ConstructAmericaInfantryRanger` |
| N | Colonel Burton | `AirF_Command_ConstructAmericaInfantryColonelBurton` |
| F | Stealth Fighter | `AirF_Command_ConstructAmericaJetStealthFighter` |
| C | Comanche | `AirF_Command_ConstructAmericaVehicleComanche` |
| M | Missile Defender | `AirF_Command_ConstructAmericaInfantryMissileDefender` |
| T | King Raptor | `AirF_Command_ConstructAmericaJetRaptor` |
| C | Chinook | `AirF_Command_ConstructAFGChinook` |
| T | Combat Chinook | `AirF_Command_ConstructAmericaVehicleChinook` |
| B | Aurora Bomber | `AirF_Command_ConstructAmericaJetAurora` |
| U | Supply Center | `AirF_Command_ConstructAmericaSupplyCenter` |
| T | Carpet Bomb | `AirF_Command_CarpetBomb` |
| B | Fuel Air Bomb | `AirF_Command_DaisyCutter` |
| A | A10 Missile Strike | `AirF_Command_A10ThunderboltMissileStrike` |
| G | Spectre Gunship | `AirF_Command_SpectreGunship` |
| R | Cold Fusion Reactor | `AirF_Command_ConstructAmericaPowerPlant` |
| A | War Factory | `AirF_Command_ConstructAmericaWarFactory` |
| T | Tomahawk | `AirF_Command_ConstructAmericaVehicleTomahawk` |
| V | Humvee | `AirF_Command_ConstructAmericaVehicleHumvee` |
| S | Sentry Drone | `AirF_Command_ConstructAmericaVehicleSentryDrone` |
| A | Ambulance | `AirF_Command_ConstructAmericaVehicleMedic` |
| G | Avenger | `AirF_Command_ConstructAmericaVehicleAvenger` |
| M | Microwave Tank | `AirF_Command_ConstructAmericaVehicleMicrowave` |
| B | Rocket Buggy | `Demo_Command_ConstructGLAVehicleRocketBuggy` |
| T | Technical | `Demo_Command_ConstructGLAVehicleTechnical` |
| A | Toxin Tractor | `Demo_Command_ConstructGLAVehicleToxinTruck` |
| M | Marauder Tank | `Demo_Command_ConstructGLATankMarauder` |
| M | Fake Black Market | `Demo_Command_ConstructFakeGLABlackMarket` |
| A | Fake Arms Dealer | `Demo_Command_ConstructFakeGLAArmsDealer` |
| U | Fake Supply Stash | `Demo_Command_ConstructFakeGLASupplyStash` |
| B | Fake Barracks | `Demo_Command_ConstructFakeGLABarracks` |
| C | Fake Command Center | `Demo_Command_ConstructFakeGLACommandCenter` |
| D | Demolitions Ability | `Demo_UpgradeSuicideBomb` |
| I | Suicide | `Demo_Command_TertiarySuicide` |
| K | Worker | `Demo_Command_ConstructGLAWorker` |
| U | Supply Stash | `Demo_Command_ConstructGLASupplyStash` |
| P | Palace | `Demo_Command_ConstructGLAPalace` |
| B | Barracks | `Demo_Command_ConstructGLABarracks` |
| M | Black Market | `Demo_Command_ConstructGLABlackMarket` |
| T | Stinger Site | `Demo_Command_ConstructGLAStingerSite` |
| O | SCUD Storm | `Demo_Command_ConstructGLAScudStorm` |
| N | Tunnel Network | `Demo_Command_ConstructGLATunnelNetwork` |
| A | Arms Dealer | `Demo_Command_ConstructGLAArmsDealer` |
| C | Command Center | `Demo_Command_ConstructGLACommandCenter` |
| D | Advanced Demo Trap | `Demo_Command_ConstructGLADemoTrap` |
| B | Rebel | `Demo_Command_ConstructGLAInfantryRebel` |
| I | Hijacker | `Demo_Command_ConstructGLAInfantryHijacker` |
| G | RPG Trooper | `Demo_Command_ConstructGLAInfantryRPGTrooper` |
| T | Terrorist | `Demo_Command_ConstructGLAInfantryTerrorist` |
| Y | Angry Mob | `Demo_Command_ConstructGLAInfantryAngryMob` |
| J | Jarmen Kell | `Demo_Command_ConstructGLAInfantryJarmenKell` |
| V | Radar Van | `Demo_Command_ConstructGLAVehicleRadarVan` |
| U | Quad Cannon | `Demo_Command_ConstructGLAVehicleQuadCannon` |
| S | Scorpion | `Demo_Command_ConsturctGLATankScorpion` |
| O | Bomb Truck | `Demo_Command_ConstructGLAVehicleBombTruck` |
| Y | Combat Cycle | `Demo_Command_ConstructGLAVehicleCombatBike` |
| T | Timed Demo Charge | `Demo_Command_RebelTimedDemoCharge` |
| T | Timed Demo Charge | `Demo_Command_KellTimedDemoCharge` |
| R | Remote Demo Charge | `Demo_Command_KellRemoteDemoCharge` |
| D | Detonate Charges | `Demo_Command_KellDetonateCharges` |
| D | High Explosive Demo Traps | `Demo_Command_UpgradeGLADemoTrapHighExplosiveBomb` |
| E | Battle Bus | `Demo_Command_ConstructGLAVehicleBattleBus` |
| L | SCUD Launcher | `Demo_Command_ConstructGLAVehicleScudLauncher` |
| T | Technical | `Slth_Command_ConstructGLAVehicleTechnical` |
| A | Toxin Tractor | `Slth_Command_ConstructGLAVehicleToxinTruck` |
| G | GPS Scrambler | `Slth_Command_GPSScrambler` |
| K | Worker | `Slth_Command_ConstructGLAWorker` |
| S | Saboteur | `Slth_Command_ConstructGLAInfantrySaboteur` |
| U | Supply Stash | `Slth_Command_ConstructGLASupplyStash` |
| P | Palace | `Slth_Command_ConstructGLAPalace` |
| B | Barracks | `Slth_Command_ConstructGLABarracks` |
| M | Black Market | `Slth_Command_ConstructGLABlackMarket` |
| T | Stinger Site | `Slth_Command_ConstructGLAStingerSite` |
| O | SCUD Storm | `Slth_Command_ConstructGLAScudStorm` |
| N | Tunnel Network | `Slth_Command_ConstructGLATunnelNetwork` |
| A | Arms Dealer | `Slth_Command_ConstructGLAArmsDealer` |
| C | Command Center | `Slth_Command_ConstructGLACommandCenter` |
| B | Stealth Rebel | `Slth_Command_ConstructGLAInfantryRebel` |
| D | Demo Trap | `Slth_Command_ConstructGLADemoTrap` |
| I | Hijacker | `Slth_Command_ConstructGLAInfantryHijacker` |
| G | RPG Trooper | `Slth_Command_ConstructGLAInfantryRPGTrooper` |
| T | Terrorist | `Slth_Command_ConstructGLAInfantryTerrorist` |
| Y | Angry Mob | `Slth_Command_ConstructGLAInfantryAngryMob` |
| J | Jarmen Kell | `Slth_Command_ConstructGLAInfantryJarmenKell` |
| V | Radar Van | `Slth_Command_ConstructGLAVehicleRadarVan` |
| U | Quad Cannon | `Slth_Command_ConstructGLAVehicleQuadCannon` |
| O | Bomb Truck | `Slth_Command_ConstructGLAVehicleBombTruck` |
| Y | Combat Cycle | `Slth_Command_ConstructGLAVehicleCombatBike` |
| E | Battle Bus | `Slth_Command_ConstructGLAVehicleBattleBus` |
| B | Rocket Buggy | `Slth_Command_ConstructGLAVehicleRocketBuggy` |
| L | SCUD Launcher | `Slth_Command_ConstructGLAVehicleScudLauncher` |
| D | Disguise as Vehicle | `Slth_Command_DisguiseAsVehicle` |
| M | Fake Black Market | `Slth_Command_ConstructFakeGLABlackMarket` |
| A | Fake Arms Dealer | `Slth_Command_ConstructFakeGLAArmsDealer` |
| U | Fake Supply Stash | `Slth_Command_ConstructFakeGLASupplyStash` |
| B | Fake Barracks | `Slth_Command_ConstructFakeGLABarracks` |
| C | Fake Command Center | `Slth_Command_ConstructFakeGLACommandCenter` |
| C | Fake Command Center | `Chem_Command_ConstructFakeGLACommandCenter` |
| B | Fake Barracks | `Chem_Command_ConstructFakeGLABarracks` |
| U | Fake Supply Stash | `Chem_Command_ConstructFakeGLASupplyStash` |
| A | Fake Arms Dealer | `Chem_Command_ConstructFakeGLAArmsDealer` |
| M | Fake Black Market | `Chem_Command_ConstructFakeGLABlackMarket` |
| B | AP Bullets | `Chem_Command_UpgradeGLAAPBullets` |
| E | Battle Bus | `Chem_Command_ConstructGLAVehicleBattleBus` |
| Y | Combat Cycle | `Chem_Command_ConstructGLAVehicleCombatBike` |
| A | Ambush | `Chem_Command_Ambush` |
| B | Toxin Rebel | `Chem_Command_ConstructGLAInfantryRebel` |
| Y | Angry Mob | `Chem_Command_ConstructGLAInfantryAngryMob` |
| G | RPG Trooper | `Chem_Command_ConstructGLAInfantryRPGTrooper` |
| X | Anthrax Gamma | `Chem_Command_UpgradeGLAAnthraxGamma` |
| K | Worker | `Chem_Command_ConstructGLAWorker` |
| T | Stinger Site | `Chem_Command_ConstructGLAStingerSite` |
| N | Toxin Network | `Chem_Command_ConstructGLATunnelNetwork` |
| D | Demo Trap | `Chem_Command_ConstructGLADemoTrap` |
| C | Command Center | `Chem_Command_ConstructGLACommandCenter` |
| P | Palace | `Chem_Command_ConstructGLAPalace` |
| A | Arms Dealer | `Chem_Command_ConstructGLAArmsDealer` |
| B | Barracks | `Chem_Command_ConstructGLABarracks` |
| U | Supply Stash | `Chem_Command_ConstructGLASupplyStash` |
| M | Black Market | `Chem_Command_ConstructGLABlackMarket` |
| A | Toxin Tractor | `Chem_Command_ConstructGLAVehicleToxinTruck` |
| O | SCUD Storm | `Chem_Command_ConstructGLAScudStorm` |
| S | Scorpion | `Chem_Command_ConstructGLATankScorpion` |
| O | Bomb Truck | `Chem_Command_ConstructGLAVehicleBombTruck` |
| V | Radar Van | `Chem_Command_ConstructGLAVehicleRadarVan` |
| U | Quad Cannon | `Chem_Command_ConstructGLAVehicleQuadCannon` |
| L | SCUD Launcher | `Chem_Command_ConstructGLAVehicleScudLauncher` |
| J | Jarmen Kell | `Chem_Command_ConstructGLAInfantryJarmenKell` |
| T | Toxin Terrorist | `Chem_Command_ConstructGLAInfantryTerrorist` |
| B | Rocket Buggy | `Chem_Command_ConstructGLAVehicleRocketBuggy` |
| T | Technical | `Chem_Command_ConstructGLAVehicleTechnical` |
| M | Marauder Tank | `Chem_Command_ConstructGLATankMarauder` |
| A | Ambush | `GC_Chem_Command_Ambush` |
| B | Rebel | `GC_Chem_Command_ConstructGLAInfantryRebel` |
| G | RPG Trooper | `GC_Chem_Command_ConstructGLAInfantryRPGTrooper` |
| X | Anthrax Gamma | `GC_Chem_Command_UpgradeGLAAnthraxGamma` |
| K | Worker | `GC_Chem_Command_ConstructGLAWorker` |
| T | Stinger Site | `GC_Chem_Command_ConstructGLAStingerSite` |
| N | Tunnel Network | `GC_Chem_Command_ConstructGLATunnelNetwork` |
| D | Demo Trap | `GC_Chem_Command_ConstructGLADemoTrap` |
| C | Command Center | `GC_Chem_Command_ConstructGLACommandCenter` |
| P | Palace | `GC_Chem_Command_ConstructGLAPalace` |
| A | Arms Dealer | `GC_Chem_Command_ConstructGLAArmsDealer` |
| B | Barracks | `GC_Chem_Command_ConstructGLABarracks` |
| U | Supply Stash | `GC_Chem_Command_ConstructGLASupplyStash` |
| M | Black Market | `GC_Chem_Command_ConstructGLABlackMarket` |
| A | Toxin Tractor | `GC_Chem_Command_ConstructGLAVehicleToxinTruck` |
| O | SCUD Storm | `GC_Chem_Command_ConstructGLAScudStorm` |
| S | Scorpion | `GC_Chem_Command_ConstructGLATankScorpion` |
| O | Bomb Truck | `GC_Chem_Command_ConstructGLAVehicleBombTruck` |
| V | Radar Van | `GC_Chem_Command_ConstructGLAVehicleRadarVan` |
| U | Quad Cannon | `GC_Chem_Command_ConstructGLAVehicleQuadCannon` |
| L | SCUD Launcher | `GC_Chem_Command_ConstructGLAVehicleScudLauncher` |
| I | Hijacker | `GC_Chem_Command_ConstructGLAInfantryHijacker` |
| J | Jarmen Kell | `GC_Chem_Command_ConstructGLAInfantryJarmenKell` |
| T | Terrorist | `GC_Chem_Command_ConstructGLAInfantryTerrorist` |
| S | Listening Outpost | `Nuke_Command_ConstructChinaVehicleListeningOutpost` |
| I | Inferno Cannon | `Nuke_Command_ConstructChinaVehicleInfernoCannon` |
| T | Troop Crawler | `Nuke_Command_ConstructChinaVehicleTroopCrawler` |
| E | ECM | `Nuke_Command_ConstructChinaTankECM` |
| D | Dragon Tank | `Nuke_Command_ConstructChinaTankDragon` |
| R | Advanced Nuclear Reactor | `Nuke_Command_ConstructChinaPowerPlant` |
| T | Supply Truck | `Nuke_Command_ConstructChinaVehicleSupplyTruck` |
| D | Construction Dozer | `Nuke_Command_ConstructChinaDozer` |
| B | Battlemaster | `Nuke_Command_ConstructChinaTankBattleMaster` |
| O | Overlord | `Nuke_Command_ConstructChinaTankOverlord` |
| P | Propaganda Center | `Nuke_Command_ConstructChinaPropagandaCenter` |
| A | War Factory | `Nuke_Command_ConstructChinaWarFactory` |
| U | Supply Center | `Nuke_Command_ConstructChinaSupplyCenter` |
| G | Gattling Cannon | `Nuke_Command_ConstructChinaGattlingCannon` |
| C | Command Center | `Nuke_Command_ConstructChinaCommandCenter` |
| G | Gattling Tank | `Nuke_Command_ConstructChinaTankGattling` |
| B | Barracks | `Nuke_Command_ConstructChinaBarracks` |
| A | Hacker | `Nuke_Command_ConstructChinaInfantryHacker` |
| B | Black Lotus | `Nuke_Command_ConstructChinaInfantryBlackLotus` |
| G | Red Guard | `Nuke_Command_ConstructChinaInfantryRedguard` |
| M | Nuclear Missile | `Nuke_Command_ConstructChinaNuclearMissileLauncher` |
| T | Speaker Tower | `Nuke_Command_ConstructChinaSpeakerTower` |
| K | Bunker | `Nuke_Command_ConstructChinaBunker` |
| F | Air Field | `Nuke_Command_ConstructChinaAirfield` |
| I | Internet Center | `Nuke_Command_ConstructChinaInternetCenter` |
| T | Tank Hunter | `Nuke_Command_ConstructChinaInfantryTankHunter` |
| X | Helix | `Nuke_Command_ConstructChinaVehicleHelix` |
| U | Nuke Cannon | `Nuke_Command_ConstructChinaVehicleNukeLauncher` |
| U | Weapons Grade Uranium Shells | `Nuke_Command_UpgradeChinaWGUraniumShells` |
| F | Fusion Reactors | `Nuke_Command_UpgradeChinaFusionReactors` |
| N | Nuke Bomb | `Nuke_Command_UpgradeChinaHelixNukeBomb` |
| D | Drop a Nuke Bomb | `Nuke_Command_ChinaHelixDropNukeBomb` |
| U | Nuke Drop | `Nuke_Command_NukeDrop` |
| N | Nuclear Missile | `Nuke_Command_NeutronMissile` |
| I | Isotope Stability | `Nuke_Command_UpgradeChinaIsotopeStability` |
| G | MiG | `Nuke_Command_ConstructChinaJetMIG` |
| F | Stealth Fighter | `SupW_Command_ConstructAmericaJetStealthFighter` |
| T | Raptor | `SupW_Command_ConstructAmericaJetRaptor` |
| D | Scout Drone | `SupW_Command_ConstructAmericaVehicleScoutDrone` |
| B | Battle Drone | `SupW_Command_ConstructAmericaVehicleBattleDrone` |
| F | Hellfire Drone | `SupW_Command_ConstructAmericaVehicleHellfireDrone` |
| V | Humvee | `SupW_Command_ConstructAmericaVehicleHumvee` |
| P | Pathfinder | `SupW_Command_ConstructAmericaInfantryPathfinder` |
| N | Colonel Burton | `SupW_Command_ConstructAmericaInfantryColonelBurton` |
| M | Missile Defender | `SupW_Command_ConstructAmericaInfantryMissileDefender` |
| G | Ranger | `SupW_Command_ConstructAmericaInfantryRanger` |
| M | Microwave Tank | `SupW_Command_ConstructAmericaVehicleMicrowave` |
| P | Paladin | `SupW_Command_ConstructAmericaTankPaladin` |
| C | Crusader | `SupW_Command_ConstructAmericaTankCrusader` |
| T | Tomahawk | `SupW_Command_ConstructAmericaVehicleTomahawk` |
| C | Command Center | `SupW_Command_ConstructAmericaCommandCenter` |
| D | Construction Dozer | `SupW_Command_ConstructAmericaDozer` |
| B | Barracks | `SupW_Command_ConstructAmericaBarracks` |
| P | Point Defense Drone | `SupW_Command_ConstructAmericaVehiclePointDefenseDrone` |
| M | EMP Patriot System | `SupW_Command_ConstructAmericaPatriotBattery` |
| R | Cold Fusion Reactor | `SupW_Command_ConstructAmericaPowerPlant` |
| U | Supply Center | `SupW_Command_ConstructAmericaSupplyCenter` |
| C | Chinook | `SupW_Command_ConstructAmericaVehicleChinook` |
| A | War Factory | `SupW_Command_ConstructAmericaWarFactory` |
| S | Sentry Drone | `SupW_Command_ConstructAmericaVehicleSentryDrone` |
| G | Avenger | `SupW_Command_ConstructAmericaVehicleAvenger` |
| A | Ambulance | `SupW_Command_ConstructAmericaVehicleMedic` |
| Y | Strategy Center | `SupW_Command_ConstructAmericaStrategyCenter` |
| F | Air Field | `SupW_Command_ConstructAmericaAirfield` |
| B | Aurora Alpha Bomber | `SupW_Command_ConstructAmericaJetAurora` |
| C | Comanche | `SupW_Command_ConstructAmericaVehicleComanche` |
| Z | Supply Drop Zone | `SupW_Command_ConstructAmericaSupplyDropZone` |
| I | Fire Base | `SupW_Command_ConstructAmericaFireBase` |
| I | ICBM | `SupW_Command_ConstructAmericaNuclearMissileLauncher` |
| I | ICBM | `SupW_Command_ConstructAmericaCruiseMissileLauncher` |
| P | Particle Cannon | `SupW_Command_ConstructAmericaParticleCannonUplink` |
| I | ICBM | `SupW_Command_NeutronMissile` |
| I | ICBM | `SupW_Command_CruiseMissile` |
| C | Advanced Control Rods | `SupW_Command_UpgradeAmericaAdvancedControlRods` |
| P | Particle Cannon | `SupW_Command_FireParticleUplinkCannon` |
| C | Capture Building | `Infa_Command_UpgradeChinaRedguardCaptureBuilding` |
| U | Nuke Cannon | `Infa_Command_ConstructChinaVehicleNukeLauncher` |
| I | Inferno Cannon | `Infa_Command_ConstructChinaVehicleInfernoCannon` |
| E | ECM | `Infa_Command_ConstructChinaTankECM` |
| D | Dragon Tank | `Infa_Command_ConstructChinaTankDragon` |
| D | Construction Dozer | `Infa_Command_ConstructChinaDozer` |
| T | Supply Truck | `Infa_Command_ConstructChinaVehicleSupplyTruck` |
| C | Command Center | `Infa_Command_ConstructChinaCommandCenter` |
| O | Paradrop | `Infa_Command_Paradrop` |
| T | Tank Hunter | `Infa_Command_ConstructChinaInfantryTankHunter` |
| G | Gattling Cannon | `Infa_Command_ConstructChinaGattlingCannon` |
| U | Supply Center | `Infa_Command_ConstructChinaSupplyCenter` |
| B | Barracks | `Infa_Command_ConstructChinaBarracks` |
| I | Mini-Gunner | `Infa_Command_ConstructChinaInfantryMiniGunner` |
| A | War Factory | `Infa_Command_ConstructChinaWarFactory` |
| A | Super Hacker | `Infa_Command_ConstructChinaInfantryHacker` |
| S | Super Lotus | `Infa_Command_ConstructChinaInfantryBlackLotus` |
| P | Propaganda Center | `Infa_Command_ConstructChinaPropagandaCenter` |
| T | Speaker Tower | `Infa_Command_ConstructChinaSpeakerTower` |
| I | Internet Center | `Infa_Command_ConstructChinaInternetCenter` |
| F | Air Field | `Infa_Command_ConstructChinaAirfield` |
| M | Nuclear Missile | `Infa_Command_ConstructChinaNuclearMissileLauncher` |
| K | Fortified Bunker | `Infa_Command_ConstructChinaBunker` |
| A | Assault Troop Transport | `Infa_Command_ConstructChinaVehicleTroopCrawler` |
| G | Gattling Tank | `Infa_Command_ConstructChinaTankGattling` |
| O | Attack Outpost | `Infa_Command_ConstructChinaVehicleListeningOutpost` |
| G | MiG | `Infa_Command_ConstructChinaJetMig` |
| A | MiG Armor | `Infa_Command_UpgradeChinaAircraftArmor` |
| X | Assault Helix | `Infa_Command_ConstructChinaVehicleHelix` |
| R | Nuclear Reactor | `Infa_Command_ConstructChinaPowerPlant` |
| B | Battle Bunker | `Infa_Command_UpgradeChinaHelixBattleBunker` |
| B | Aurora Bomber | `Lazr_Command_ConstructAmericaJetAurora` |
| T | Raptor | `Lazr_Command_ConstructAmericaJetRaptor` |
| M | Microwave Tank | `Lazr_Command_ConstructAmericaVehicleMicrowave` |
| P | Particle Cannon | `Lazr_Command_FireLaserCannon` |
| D | Scout Drone | `Lazr_Command_ConstructAmericaVehicleScoutDrone` |
| B | Battle Drone | `Lazr_Command_ConstructAmericaVehicleBattleDrone` |
| F | Hellfire Drone | `Lazr_Command_ConstructAmericaVehicleHellfireDrone` |
| C | Chinook | `Lazr_Command_ConstructAmericaVehicleChinook` |
| P | Pathfinder | `Lazr_Command_ConstructAmericaInfantryPathfinder` |
| M | Missile Defender | `Lazr_Command_ConstructAmericaInfantryMissileDefender` |
| C | Command Center | `Lazr_Command_ConstructAmericaCommandCenter` |
| B | Barracks | `Lazr_Command_ConstructAmericaBarracks` |
| A | War Factory | `Lazr_Command_ConstructAmericaWarFactory` |
| Y | Strategy Center | `Lazr_Command_ConstructAmericaStrategyCenter` |
| I | Fire Base | `Lazr_Command_ConstructAmericaFireBase` |
| T | Laser Defense Turret | `Lazr_Command_ConstructAmericaPatriotBattery` |
| Z | Supply Drop Zone | `Lazr_Command_ConstructAmericaSupplyDropZone` |
| P | Particle Cannon | `Lazr_Command_ConstructAmericaParticleCannonUplink` |
| F | Air Field | `Lazr_Command_ConstructAmericaAirfield` |
| D | Construction Dozer | `Lazr_Command_ConstructAmericaDozer` |
| V | Humvee | `Lazr_Command_ConstructAmericaVehicleHumvee` |
| T | Laser Tank | `Lazr_Command_ConstructAmericaTankCrusader` |
| G | Ranger | `Lazr_Command_ConstructAmericaInfantryRanger` |
| P | Paladin | `Lazr_Command_ConstructAmericaVehiclePaladin` |
| S | Sentry Drone | `Lazr_Command_ConstructAmericaVehicleSentryDrone` |
| N | Colonel Burton | `Lazr_Command_ConstructAmericaInfantryColonelBurton` |
| F | Stealth Fighter | `Lazr_Command_ConstructAmericaJetStealthFighter` |
| C | Comanche | `Lazr_Command_ConstructAmericaVehicleComanche` |
| L | Laser Missile Attack | `Lazr_Command_AmericaLaserGuidedHowitzer` |
| G | Avenger | `Lazr_Command_ConstructAmericaVehicleAvenger` |
| A | Ambulance | `Lazr_Command_ConstructAmericaVehicleMedic` |
| R | Cold Fusion Reactor | `Lazr_Command_ConstructAmericaPowerPlant` |
| U | Supply Center | `Lazr_Command_ConstructAmericaSupplyCenter` |
| T | Tank Hunter | `Tank_Command_ConstructChinaInfantryTankHunter` |
| K | Bunker | `Tank_Command_ConstructChinaBunker` |
| T | Supply Truck | `Tank_Command_ConstructChinaVehicleSupplyTruck` |
| X | Helix | `Tank_Command_ConstructChinaVehicleHelix` |
| G | MiG | `Tank_Command_ConstructChinaJetMIG` |
| S | Listening Outpost | `Tank_Command_ConstructChinaVehicleListeningOutpost` |
| F | Air Field | `Tank_Command_ConstructChinaAirfield` |
| D | Dragon Tank | `Tank_Command_ConstructChinaTankDragon` |
| R | Nuclear Reactor | `Tank_Command_ConstructChinaPowerPlant` |
| U | Supply Center | `Tank_Command_ConstructChinaSupplyCenter` |
| I | Internet Center | `Tank_Command_ConstructChinaInternetCenter` |
| G | Gattling Cannon | `Tank_Command_ConstructChinaGattlingCannon` |
| N | Nationalism | `Boss_Command_UpgradeChinaNationalism` |
| C | Command Center | `Boss_Command_ConstructChinaCommandCenter` |
| R | Cold Fusion Reactor | `Boss_Command_ConstructAmericaPowerPlant` |
| P | Particle Cannon | `Boss_Command_ConstructAmericaParticleCannonUplink` |
| F | Air Field | `Boss_Command_ConstructChinaAirfield` |
| O | SCUD Storm | `Boss_Command_ConstructGLAScudStorm` |
| M | Nuclear Missile | `Boss_Command_ConstructChinaNuclearMissileLauncher` |
| T | Speaker Tower | `Boss_Command_ConstructChinaSpeakerTower` |
| N | Tunnel Network | `Boss_Command_ConstructGLATunnelNetwork` |
| U | Supply Center | `Boss_Command_ConstructChinaSupplyCenter` |
| B | Barracks | `Boss_Command_ConstructChinaBarracks` |
| A | War Factory | `Boss_Command_ConstructChinaWarFactory` |
| M | Patriot Missile System | `Boss_Command_ConstructAmericaPatriotBattery` |
| K | Bunker | `Boss_Command_ConstructChinaBunker` |
| G | Gattling Cannon | `Boss_Command_ConstructChinaGattlingCannon` |
| D | Construction Dozer | `Boss_Command_ConstructChinaDozer` |
| T | Supply Truck | `Boss_Command_ConstructChinaVehicleSupplyTruck` |
| B | Aurora Bomber | `Boss_Command_ConstructAmericaJetAurora` |
| X | Helix | `Boss_Command_ConstructChinaVehicleHelix` |
| G | MiG | `Boss_Command_ConstructChinaJetMIG` |
| T | King Raptor | `Boss_Command_ConstructAmericaJetRaptor` |
| N | Colonel Burton | `Boss_Command_ConstructAmericaInfantryColonelBurton` |
| G | Ranger | `Boss_Command_ConstructAmericaInfantryRanger` |
| P | Pathfinder | `Boss_Command_ConstructAmericaInfantryPathfinder` |
| B | Black Lotus | `Boss_Command_ConstructChinaInfantryBlackLotus` |
| T | Tank Hunter | `Boss_Command_ConstructChinaInfantryTankHunter` |
| A | Hacker | `Boss_Command_ConstructChinaInfantryHacker` |
| J | Jarmen Kell | `Boss_Command_ConstructGLAInfantryJarmenKell` |
| Y | Angry Mob | `Boss_Command_ConstructGLAInfantryAngryMob` |
| T | Tomahawk | `Boss_Command_ConstructAmericaVehicleTomahawk` |
| P | Paladin | `Boss_Command_ConstructAmericaVehiclePaladin` |
| S | Sentry Drone | `Boss_Command_ConstructAmericaVehicleSentryDrone` |
| G | Avenger | `Boss_Command_ConstructAmericaVehicleAvenger` |
| O | Overlord | `Boss_Command_ConstructChinaTankOverlord` |
| D | Dragon Tank | `Boss_Command_ConstructChinaTankDragon` |
| G | Gattling Tank | `Boss_Command_ConstructChinaTankGattling` |
| B | Rocket Buggy | `Boss_Command_ConstructGLAVehicleRocketBuggy` |
| Y | Combat Cycle | `Boss_Command_ConstructGLAVehicleCombatBikeTerrorist` |

## Debug-only mappings

| Keys | Internal command |
|---|---|
| SHIFT+ALT+CTRL+Q | `DEBUG_OBJECT_ID_PERFORMANCE` |
| SHIFT+ALT+CTRL+A | `DEBUG_DRAWABLE_ID_PERFORMANCE` |
| SHIFT+ALT+CTRL+W | `DEBUG_SLEEPY_UPDATE_PERFORMANCE` |
| CTRL+W | `DEMO_WIN` |
| CTRL+Q | `DEMO_TOGGLE_DEBUG_STATS` |
| F11 | `DEMO_TOGGLE_BEHIND_BUILDINGS` |
| CTRL+F10 | `DEMO_TOGGLE_BW_VIEW` |
| CTRL+F11 | `DEMO_TOGGLE_RED_VIEW` |
| CTRL+F12 | `DEMO_TOGGLE_GREEN_VIEW` |
| CTRL+F9 | `DEMO_TOGGLE_MOTION_BLUR_ZOOM` |
| SHIFT+CTRL+SPACE | `DEMO_SWITCH_TEAMS` |
| CTRL+T | `DEMO_SWITCH_TEAMS_CHINA_USA` |
| CTRL+L | `DEMO_TOGGLE_METRICS` |
| SHIFT+CTRL+A | `DEMO_DUMP_ASSETS` |
| SHIFT+ALT+V | `DEMO_TOGGLE_VISIONDEBUG` |
| SHIFT+CTRL+B | `DEMO_TOGGLE_PROJECTILEDEBUG` |
| CTRL+P | `DEMO_TOGGLE_PARTICLEDEBUG` |
| CTRL+O | `DEMO_TOGGLE_CASHMAPDEBUG` |
| SHIFT+CTRL+Q | `DEMO_TOGGLE_GRAPHICALFRAMERATEBAR` |
| SHIFT+CTRL+O | `DEMO_TOGGLE_THREATDEBUG` |
| SHIFT+CTRL+P | `DEMO_GIVE_SCIENCEPURCHASEPOINTS` |
| SHIFT+ALT+CTRL+K | `DEMO_GIVE_ALL_SCIENCES` |
| CTRL+K | `DEMO_GIVE_RANKLEVEL` |
| SHIFT+CTRL+K | `DEMO_TAKE_RANKLEVEL` |
| MINUS | `DEMO_LOD_DECREASE` |
| EQUAL | `DEMO_LOD_INCREASE` |
| SHIFT+J | `DEMO_CYCLE_LOD_LEVEL` |
| SHIFT+ALT+F | `DEMO_TOGGLE_FOGOFWAR` |
| ALT+F | `DEMO_INSTANT_BUILD` |
| SHIFT+CTRL+KPSLASH | `DEMO_KILL_ALL_ENEMIES` |
| SHIFT+CTRL+X | `DEMO_KILL_SELECTION` |
| CTRL+X | `DEMO_TOGGLE_HURT_ME_MODE` |
| ALT+G | `DEMO_TOGGLE_HAND_OF_GOD_MODE` |
| SHIFT+CTRL+L | `DEMO_LOCK_CAMERA_TO_SELECTION` |
| CTRL+D | `DEMO_DEBUG_SELECTION` |
| SHIFT+CTRL+S | `DEMO_TOGGLE_SOUND` |
| LBRACKET | `DEMO_TOGGLE_TRACKMARKS` |
| RBRACKET | `DEMO_TOGGLE_WATERPLANE` |
| SHIFT+CTRL+D | `DEMO_TIME_OF_DAY` |
| SHIFT+CTRL+M | `DEMO_TOGGLE_MUSIC` |
| SHIFT+M | `DEMO_MUSIC_NEXT_TRACK` |
| CTRL+M | `DEMO_MUSIC_PREV_TRACK` |
| SHIFT+CTRL+TAB | `DEMO_NEXT_OBJECTIVE_MOVIE` |
| COMMA | `DEMO_BEGIN_ADJUST_PITCH` |
| COMMA | `DEMO_END_ADJUST_PITCH` |
| PERIOD | `DEMO_BEGIN_ADJUST_FOV` |
| PERIOD | `DEMO_END_ADJUST_FOV` |
| SHIFT+CTRL+F1 | `DEMO_RUNSCRIPT1` |
| SHIFT+CTRL+F2 | `DEMO_RUNSCRIPT2` |
| SHIFT+CTRL+F3 | `DEMO_RUNSCRIPT3` |
| SHIFT+CTRL+F4 | `DEMO_RUNSCRIPT4` |
| SHIFT+CTRL+F5 | `DEMO_RUNSCRIPT5` |
| SHIFT+CTRL+F6 | `DEMO_RUNSCRIPT6` |
| SHIFT+CTRL+F7 | `DEMO_RUNSCRIPT7` |
| SHIFT+CTRL+F8 | `DEMO_RUNSCRIPT8` |
| SHIFT+CTRL+F9 | `DEMO_RUNSCRIPT9` |
| CTRL+BACKSLASH | `DEMO_TOGGLE_RENDER` |
| CTRL+EQUAL | `DEMO_ADDCASH` |
| CTRL+E | `DEMO_SHOW_EXTENTS` |
| ALT+H | `DEMO_SHOW_HEALTH` |
| CTRL+V | `DEMO_GIVE_VETERANCY` |
| SHIFT+CTRL+V | `DEMO_TAKE_VETERANCY` |
| SHIFT+CTRL+R | `DEMO_ENSHROUD` |
| CTRL+R | `DEMO_DESHROUD` |
| CTRL+A | `DEMO_TOGGLE_AI_DEBUG` |
| SHIFT+ALT+CTRL+S | `DEMO_TOGGLE_SUPPLY_CENTER_PLACEMENT` |
| SHIFT+CTRL+C | `DEMO_TOGGLE_CAMERA_DEBUG` |
| SLASH | `DEMO_TOGGLE_NO_DRAW` |
| SHIFT+ALT+CTRL+C | `DEMO_TOGGLE_ZOOM_LOCK` |
| CTRL+S | `DEMO_TOGGLE_SPECIAL_POWER_DELAYS` |
| ALT+T | `DEMO_TOGGLE_MESSAGE_TEXT` |
| SHIFT+B | `DEMO_BATTLE_CRY` |
| CTRL+G | `DEMO_VTUNE_ON` |
| SHIFT+CTRL+G | `DEMO_VTUNE_OFF` |
| ALT+W | `DEMO_TOGGLE_FEATHER_WATER` |
| CTRL+J | `DEMO_INCR_ANIM_SKATE_SPEED` |
| SHIFT+CTRL+J | `DEMO_DECR_ANIM_SKATE_SPEED` |
| SHIFT+F11 | `DEMO_TOGGLE_AVI` |
| SHIFT+ALT+CTRL+N | `DEMO_TOGGLE_NETWORK` |
| ALT+O | `DEBUG_DUMP_PLAYER_OBJECTS` |
| SHIFT+ALT+O | `DEBUG_DUMP_ALL_PLAYER_OBJECTS` |
| SHIFT+ALT+A | `DEMO_SHOW_AUDIO_LOCATIONS` |
| SHIFT+A | `DEMO_TOGGLE_AUDIODEBUG` |
| ALT+Q | `DEMO_PERFORM_STATISTICAL_DUMP` |

## Additional engine defaults

Assigned by MetaMap::generateMetaMap when the data has no binding. The final three debug commands require RTS_DEBUG.

| Keys | Internal command |
|---|---|
| CTRL+KPPLUS | `INCREASE_MAX_RENDER_FPS` |
| CTRL+KPMINUS | `DECREASE_MAX_RENDER_FPS` |
| SHIFT+CTRL+KPPLUS | `INCREASE_LOGIC_TIME_SCALE` |
| SHIFT+CTRL+KPMINUS | `DECREASE_LOGIC_TIME_SCALE` |
| M | `TOGGLE_PLAYER_OBSERVER` |
| F | `TOGGLE_FAST_FORWARD_REPLAY` |
| P | `TOGGLE_PAUSE` |
| SHIFT+P | `TOGGLE_PAUSE_ALT` |
| O | `STEP_FRAME` |
| SHIFT+O | `STEP_FRAME_ALT` |
| CTRL+I | `SELECT_NEXT_IDLE_WORKER` |
| CTRL+KP4 | `ALT_CAMERA_ROTATE_LEFT` |
| CTRL+KP6 | `ALT_CAMERA_ROTATE_RIGHT` |
| ALT+P | `DEMO_REMOVE_PREREQ` |
| ALT+B | `DEMO_FREE_BUILD` |
| CTRL+COMMA | `DEMO_BEGIN_ADJUST_DEFAULTPITCH` |
| CTRL+COMMA | `DEMO_END_ADJUST_DEFAULTPITCH` |

## Code-verified behavior and caveats

- `X` selects all eligible combat units, excluding builders, harvesters and units marked to ignore select-all. The stock English description incorrectly says Scatter; the implementation is SELECT_ALL.
- `E` expands the selected type on screen; when there are no additional matches there, it expands across the map.
- Double-press a group number to center the camera on it. Shift+number adds that group's units to the current selection; it does not add selected units to the saved group.
- Alt+0 is mapped but the VIEW_TEAM handler rejects group index 0 in this source revision. Alt+1 through Alt+9 have the expected camera handler.
- Arrow keys also scroll the camera (LookAtXlat.cpp). Numpad camera keys are distinct from the top numeric row.
- Shift+click adjusts selection. Ctrl+click forces attack. Alt+click supplies waypoint orders. Alt+double-click selects matching units across the map.
- Ctrl+Numpad4/6 rotates the camera by 45 degrees per press.
- Shift+P toggles pause and Shift+O advances one simulation frame outside multiplayer. P/O are the observer variants.
- Ctrl+Numpad+/- adjusts the render FPS limit. Ctrl+Shift+Numpad+/- adjusts simulation speed when networking is inactive.
- Android Back is translated to Escape by SDL3GameEngine.cpp.
- Button shortcuts depend on localization and active command set. This report uses the English table extracted from the installed archives. Individual shortcuts have not been runtime-tested.

## Optional release-cheat mappings

Loaded only with _ALLOW_DEBUG_CHEATS_IN_RELEASE; not ordinary player bindings.

| Keys | Internal command |
|---|---|
| SHIFT+CTRL+F1 | `CHEAT_RUNSCRIPT1` |
| SHIFT+CTRL+F2 | `CHEAT_RUNSCRIPT2` |
| SHIFT+CTRL+F3 | `CHEAT_RUNSCRIPT3` |
| SHIFT+CTRL+F4 | `CHEAT_RUNSCRIPT4` |
| SHIFT+CTRL+F5 | `CHEAT_RUNSCRIPT5` |
| SHIFT+CTRL+F6 | `CHEAT_RUNSCRIPT6` |
| SHIFT+CTRL+F7 | `CHEAT_RUNSCRIPT7` |
| SHIFT+CTRL+F8 | `CHEAT_RUNSCRIPT8` |
| SHIFT+CTRL+F9 | `CHEAT_RUNSCRIPT9` |
| CTRL+S | `CHEAT_TOGGLE_SPECIAL_POWER_DELAYS` |
| SHIFT+CTRL+SPACE | `CHEAT_SWITCH_TEAMS` |
| SHIFT+CTRL+X | `CHEAT_KILL_SELECTION` |
| ALT+G | `CHEAT_TOGGLE_HAND_OF_GOD_MODE` |
| ALT+F | `CHEAT_INSTANT_BUILD` |
| CTRL+R | `CHEAT_DESHROUD` |
| CTRL+EQUAL | `CHEAT_ADD_CASH` |
| SHIFT+ALT+CTRL+K | `CHEAT_GIVE_ALL_SCIENCES` |
| SHIFT+CTRL+P | `CHEAT_GIVE_SCIENCEPURCHASEPOINTS` |
| ALT+H | `CHEAT_SHOW_HEALTH` |
| ALT+T | `CHEAT_TOGGLE_MESSAGE_TEXT` |
