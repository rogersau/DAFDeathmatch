# Namalsk arena layouts

All 34 arenas in the local standalone Namalsk roster were reviewed. Eleven of the 31 arenas in rotation get smaller layouts. Twenty keep their current boundaries. The three excluded arenas were reviewed separately.

Open the [arena atlas](namalsk-atlas.html) to pick any arena, switch layouts, or zoom out to see where a fight sits on the full map. It works offline. The [coordinate file](namalsk-layouts.json) holds the proposed boundaries, spawns, routes and openings in DayZ world metres. These are designs for playtesting. The server does not load this file.

## Tree cover

The optional edit removes 874 of 3,494 standing trees in the active rotation (25.0%). It leaves every conifer sapling and protects trees within 14 m of full-arena and proposed stage spawns. The atlas marks the cuts. Counts account for overlaps between arenas. [Tree counts](namalsk-tree-counts.csv)

### Play the thinned version locally

Load CF, Dabs Framework and DayZ Editor Loader on the server and clients. Copy the [terrain edit](../../mpmissions/deathmatch.namalsk/EditorFiles/DAF-ArenaTrees.dze) into the active Namalsk mission’s `EditorFiles` folder and restart. [Editor Loader instructions](https://steamcommunity.com/sharedfiles/filedetails/?id=2276010135)

## Proposed layouts for active arenas

| Arena | Small fight | Next area to open | Full arena |
|---|---|---|---|
| Airfield | 2–5 · Control apron | 6–11 · Fuel road | 12+ |
| Athena Research | 2–5 · Research courtyards | 6–11 · Entrance yard | 12+ |
| Tara Harbor | 2–6 · Twin halls | 7–13 · Dispatch quay | 14–30 |
| Jalovisko | 2–5 · Dairy yard | 6–11 · Barn circuit | 12+ |
| Norinsk | 2–5 · West works | 6–11 · Factory street | 12–20 |
| Uranium | 2–5 · West workshops | 6–11 · Processing yard | 12–20 |
| Sebjan Dam | 2–5 · South works | — | 6–10 |
| Sebjan Factory | 2–6 · Factory courts | — | 7–12 |
| Brensk Railway Station | 2–6 · Freight yard | — | 7–12 |
| BK-L16 | 2–5 · Barracks lane | — | 6–9 |
| Sawmill | 2–6 · Mill yard | — | 7–12 |

Each small fight has a landmark both sides can find and two approaches between their primary starts. On Airfield, players can push the hangar or wrap around the control building. At Tara Harbor, both approaches stay on land. At Sebjan Dam, players fight around the southern works until the bridge and far bank can open together.

### Fixed and reserve arenas

The atlas gives a reason for each fixed arena. Keep Oilrig's decks and ladders connected. At School, both sides need the outside wrap past the entrance. Keep A3 whole until players can demonstrate two independent ways back between floors. Its atlas floor selector shows five expedition starts, three office starts and eight lower starts.

Keep Vorkuta and Sebjan Mine out of rotation. Both have reserve layouts if wanted later. Vorkuta grows from the school block at 2 players to the apartment blocks at 7, then the city at 14. Sebjan Mine grows from the east works at 2 to the rail yard at 7, then the full mine at 14. This gives the mine a different opening fight from Uranium’s west workshops. Keep Lantia excluded and preserve its elevated starts.

## Changing size during a round

- Count connected players. Under two, use the existing warm-up. Let a scaled arena enter the vote at its new small-layout minimum and keep its existing player cap. Give it a single slot on the ballot.
- Open the next area as soon as the threshold is met. Enable its spawns once the openings are clear. Living players carry on where they are.
- After 60 seconds below a threshold, stop spawning players in the outgoing area and give a 30-second warning. Cancel the shrink if the numbers recover.
- At closure, keep everyone already inside in place. Move anyone still outside to an uncontested retained spawn with their health, gear and score intact. If the landing or closing gate is occupied, hold it open and retry. A resize never awards a kill or costs a life.
- Lock the chosen duel layout for the whole set, including Winner Stays. People joining the queue should never move a wall halfway through a point.

## What the server checked

Full-arena ground starts use a dry, slope-checked, body-clear terrain grid. Oilrig, School and Athena-2 use a separate floor and standing-clearance survey. A3 retains its multi-floor survey. Proposed smaller layouts use candidates with navigation and clearance checks. Their routes and gate positions still need live player testing, particularly where a boundary crosses a building or a route was tested with an older mission prop layout.

## First player matches

1. **Airfield, 2 players.** Play the Control apron from both ends. Try the hangar door, outside wrap and tower window. If the tower can cover both exits of a spawn pocket, move the pocket. Record time from spawn to first contact and each death before the player reaches cover.
2. **Tara Harbor, 6 → 7 → 6.** Open Dispatch quay with players on both approaches. Leave one player beyond the small boundary for the shrink and one in a closing gate. Verify the warning, safe return, occupancy retry and unchanged score. Repeat with population recovering during the warning.
3. **Sebjan Dam, 2v2.** Trade sides after five points. Run both sides of the works and check the bank for an exit on foot. At six players, verify both bridge approaches open together. A forced swim or a spawn held from the same angle twice warrants a layout change.

Use these sessions to tune the population thresholds. The engine survey establishes candidate routes and starts. Player movement, high-angle sightlines, barrier placement and match balance still need live testing.
