# Gamba Farm Sim

A first-person, single-player homestead game for Unreal Engine 5.9 on Windows. One economy, one run at a time. Reach $1,000,000 in cash to trigger extraction. A new run resets your inventory and story. There is no save file.

## Play

From a source checkout, double-click **Play.cmd** to build and launch the game with Unreal Engine 5.9. The internal project and executable names remain LastAcre. For a packaged Windows copy, extract the entire archive and open **LastAcre.exe** alongside the Engine and LastAcre folders.

## Developer setup

Play.cmd is the optional editor launcher. It looks for UE 5.9 under the user profile and Program Files. Set UE_ROOT for another path. For a clean checkout or after changing C++ code, install Visual Studio 2022 Build Tools with Desktop development with C++, MSVC v143 and a Windows SDK. Close running copies and use the following from a terminal in this folder.

```bat
.\Play.cmd build
```

For editor work, open LastAcre.uproject and choose Play in Standalone Game. The engine Entry map starts empty. AcreMode spawns the farm at runtime. The editor viewport before Play will be empty. Alt+F4 closes the game at any time.

## First harvest

1. Click Start playing. Walk with WASD, turn with the mouse and hold Shift to run. Your shovel stays equipped.
2. Aim at a brown tile. Press E or left mouse to dig, then press again to plant. Holding the button performs both actions. Growth starts immediately. When the current seeds run out, the next stocked crop in market order is selected automatically, wrapping back to the first crop as needed. The blue strips are flowing irrigation channels.
3. Potatoes take 24 seconds from planting. Aim at a plant to see its countdown. A yellow glint marks ripe produce. Tap E to harvest, or keep holding to start the next planting.
4. Press P or use the garage terminal. Choose Vegetables or Fruits. Select any of the 20 illustrated crops on that tab, buy one or ten seeds, sell stock, sell everything or expand the fence. All 40 seeds are available from day one. You can buy any seed if you have its listed price. The market leaves time running. Press P or Escape to close it.
5. Keep food before selling. Q eats the selected crop and F feeds your wife from that crop. At zero hunger, remaining health drains over ten seconds. Each second brings a red screen flash and a slap sound. Eating before health reaches zero stops that person’s drain. Either spouse dying ends the run. Both can also eat through the market.
6. Use the bed inside the narrow doorway to skip to morning. Day lasts 7 minutes and night lasts 2. Sleep advances to dawn without simulating skipped crop growth or hunger. Outdoors, looking directly at the Bellwether starts its lethal charge. Its golden variant triggers extraction instead.

## Story and events

A visitor appears at a random time and location outside the fence during the day. Her arrival has no message, marker or sound. Use gaps in the fence to meet her. Approach her after reaching $100,000 to marry. She sits across from the bed. At $500,000 the family scene plays. Cash spent after reaching either milestone does not undo the milestone. The million-dollar flight takes whoever is in the family at that point. A rare early win can therefore extract the farmer alone.

An egg replaces a planting with probability 1 in 1,000,000. Other plantings roll for golden vegetables at 1 in 10,000 or golden fruit at 1 in 50,000. Those sell for $100,000 and $500,000. A golden vegetable sale brings the unmarried visitor outside immediately during daylight. Each night rolls once for the golden encounter at 1 in 100,000. Selling an egg, including via Sell all, overrides extraction and begins the 10-second strike countdown. Retry starts a fresh farm.

## Developer menu

Press F1 during a run. The simulation pauses while this menu is open. Use the on-screen keypad, then apply the value to a control. The tabs cover cash, story, endings, drops, threats, survival, land, time and weather. Zero disables a roll, one guarantees it. Force places rare produce in inventory for sale. The golden encounter still requires looking at it. Plot shrinking discards outer cells. Reset family lowers peak and current wealth below marriage eligibility. The $1B shortcut, setting or adding cash to reach a billion, and selling the egg all trigger the nuclear strike. $1 million triggers extraction when you resume.

## Sound and speech

Speech plays from local 24 kHz PCM files alongside captions. Walking, sprinting, planting and growth are silent. Effects include digging, harvesting, trading, weather, hunger, story beats, helicopter and strike sounds. The mixer lowers background levels during dialogue. Regenerate effects with node Tools/soundbank.mjs and node Tools/slap.mjs or speech with Tools/Voices.ps1 using Windows PowerShell and the Microsoft Zira and David voices.

## Source and data

| File | Responsibility |
|---|---|
| [Crops.csv](Content/Data/Crops.csv) | 20 vegetables and 20 fruits, costs, sale prices, timers and colors |
| [Rules.csv](Content/Data/Rules.csv) | Rare denominators, rewards, milestones, starting gear, needs and land costs |
| [FarmSim.h](Source/LastAcre/FarmSim.h) and [FarmSim.inl](Source/LastAcre/FarmSim.inl) | Run state, inventory, plots, weather, time, RNG and economy |
| [Land.cpp](Source/LastAcre/Land.cpp) and [Interaction.cpp](Source/LastAcre/Interaction.cpp) | Engine setup, input, movement, interaction and audio triggers |
| [AcreAudio.cpp](Source/LastAcre/AcreAudio.cpp) | PCM mixer, ambient loops, effects and speech |
| [Story.cpp](Source/LastAcre/Story.cpp) and [Cast.cpp](Source/LastAcre/Cast.cpp) | Encounters, characters, camera and ending sequences |
| [Rendering.cpp](Source/LastAcre/Rendering.cpp) and [Scenery.inl](Source/LastAcre/Scenery.inl) | Instanced meshes, lighting, crops and landscape |
| [AcreHUD.cpp](Source/LastAcre/AcreHUD.cpp) | Menus, HUD and buttons |

## Verification

[Simulation checks](Tests/README.md) describe the portable test build and the 92.9-minute benchmark for a strategy that buys the highest-value crop affordable for a full batch. Actual time depends on player speed, trading strategy and luck.

To run the accelerated visual tour, launch UnrealEditor.exe with the full path to LastAcre.uproject as its first argument followed by `-game -AcreSmoke -unattended -RenderOffscreen -windowed -ResX=1280 -ResY=720 -NoSound`. It exits automatically. Inspect Saved/Screenshots/WindowsEditor and search Saved/Logs/LastAcre.log for "Gamba Farm Sim tour". This test advances selected states directly and does not play three hours of live input.
