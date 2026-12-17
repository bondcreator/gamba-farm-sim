# Gamba Farm Sim

Grow 40 kinds of fruits and vegetables, survive the night, and earn a million dollars on an isolated Texas farm.

## [Click here to download for Windows](https://github.com/bondcreator/gamba-farm-sim/releases/latest/download/Gamba-Farm-Sim-Windows.zip)

**Windows x64 · 356 MB** · [All downloads](https://github.com/bondcreator/gamba-farm-sim/releases)

Right-click the downloaded ZIP and choose **Extract All**. Open the extracted folder and double-click **LastAcre.exe**. Keep the **Engine** and **LastAcre** folders beside it. No Unreal Editor, Blender, or terminal required.

![Harvesting potatoes beside the irrigation channels](Docs/farm.png)

## Playing

This is a single-player game. Each new run starts fresh. There is no save file. The screen flashes red once per second when hunger reaches zero.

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

## Development

[Building from source, project files and tests](Docs/Development.md)
