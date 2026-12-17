# Simulation checks

From the repository root in an x64 Visual Studio Developer Command Prompt, run

```bat
cl /std:c++17 /EHsc /W4 /WX /Fo:Tests\Simulation.obj /Fe:Tests\Simulation.exe Tests\Simulation.cpp
Tests\Simulation.exe
```

Keep assertions enabled. The executable reads the same CSV files and uses the same simulation functions as the game. It checks the day boundary, night spawn, ten starvation pulses over ten seconds at normal and accelerated farm speeds, recovery after eating, starvation of each spouse, exact-price, insufficient cash and ten-seed purchases for all crops, plot bounds, non-plantable channels, all 40 growth cycles, forced rare drops, special sale priority, reset, recovery seeds and the time multiplier.

## Balance assumptions

The benchmark grows three full soil columns per batch, starting with 15 plants and finishing at 90. It upgrades when the cash balance exceeds 1.5 times the next price. It buys the most valuable crop affordable for a full batch. Each batch gets 20 seconds for other activity. The player plants and harvests in the same order, waiting for individual plants where necessary. The script eats down harvested stock to keep each person's hunger above 65% before selling the rest. It assumes prompt marriage and sleep at night, with no luck rewards or deaths. It charges no separate time for visiting the house. It models active play and does not measure real movement, camera handling, input speed, menus, rendering or cutscenes.

| Seconds spent per plant across all interactions | Minutes to goal |
|---|---|
| 3 | 82.8 |
| 4 | 92.9 |
| 5 | 103.1 |

The reference strategy reaches the goal in 13 batches with 810 plantings. All three measurements use identical game rules.

## Data conventions

- Keep CSV files plain UTF-8 without a BOM, with one header row. Crop IDs are zero-based row positions. Keep the potato first and the twenty vegetables before the twenty fruits. Names are single tokens. Color is six hexadecimal digits in RGB order. Cost is the only cash requirement.
- Rules use positive integer values. Golden entries give the denominator for a uniform one-in-N draw. Eggs replace the crop first. The surviving plant then rolls for its own category. The night roll happens at dusk, before checking gaze. The tests use zero to suppress random outcomes.
- FarmSim.h defines run state. Cells use a fixed row stride of 30, even x for soil and odd x for channels. Runtime state resets per run. Shrinking the plot in the developer menu discards cells outside the new boundary.

## Packaged hunger test

Launch LastAcre.exe with -AcreHungerCheck -NonRealtimeAudio -UseFixedTimeStep -FPS=60 -RenderOffscreen -unattended. Look for ten Hunger pulse entries and Hunger check passed in the game log. The test records the game mix as HungerMix.wav under Saved/BouncedWavFiles and captures the sixth flash as HungerFlash.png under Saved/Screenshots/Windows. The initial second consumes the last food, followed by ten seconds of damage.
