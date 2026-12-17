# Building Gamba Farm Sim from source

For Windows development, install Unreal Engine 5.9, Visual Studio 2022 Build Tools with Desktop development with C++, MSVC v143 and a Windows SDK. Right-click LastAcre.uproject and generate Visual Studio project files. Build LastAcreEditor in Development Editor for Win64. Open LastAcre.uproject and choose Play in Standalone Game. The Entry map is empty until AcreMode generates the farm at runtime.

## Sound and speech

Speech plays from local 24 kHz PCM files alongside captions. Walking, sprinting, planting and growth are silent. Effects include digging, harvesting, trading, weather, hunger, story beats, helicopter and strike sounds. The mixer lowers background levels during dialogue. Regenerate effects with node Tools/soundbank.mjs and node Tools/slap.mjs or speech with the [voice generation instructions](Voices.md) using Windows PowerShell and the Microsoft Zira and David voices.

## Source and data

| File | Responsibility |
|---|---|
| [Crops.csv](../Content/Data/Crops.csv) | 20 vegetables and 20 fruits, costs, sale prices, timers and colors |
| [Rules.csv](../Content/Data/Rules.csv) | Rare denominators, rewards, milestones, starting gear, needs and land costs |
| [FarmSim.h](../Source/LastAcre/FarmSim.h) and [FarmSim.inl](../Source/LastAcre/FarmSim.inl) | Run state, inventory, plots, weather, time, RNG and economy |
| [Land.cpp](../Source/LastAcre/Land.cpp) and [Interaction.cpp](../Source/LastAcre/Interaction.cpp) | Engine setup, input, movement, interaction and audio triggers |
| [AcreAudio.cpp](../Source/LastAcre/AcreAudio.cpp) | PCM mixer, ambient loops, effects and speech |
| [Story.cpp](../Source/LastAcre/Story.cpp) and [Cast.cpp](../Source/LastAcre/Cast.cpp) | Encounters, characters, camera and ending sequences |
| [Rendering.cpp](../Source/LastAcre/Rendering.cpp) and [Scenery.inl](../Source/LastAcre/Scenery.inl) | Instanced meshes, lighting, crops and landscape |
| [AcreHUD.cpp](../Source/LastAcre/AcreHUD.cpp) | Menus, HUD and buttons |

## Verification

[Simulation checks](../Tests/README.md) describe the portable test build and the 92.9-minute benchmark for a strategy that buys the highest-value crop affordable for a full batch. Actual time depends on player speed, trading strategy and luck.

To run the accelerated visual tour, launch UnrealEditor.exe with the full path to LastAcre.uproject as its first argument followed by `-game -AcreSmoke -unattended -RenderOffscreen -windowed -ResX=1280 -ResY=720 -NoSound`. It exits automatically. Inspect Saved/Screenshots/WindowsEditor and search Saved/Logs/LastAcre.log for "Gamba Farm Sim tour". This test advances selected states directly and does not play three hours of live input.
