# DAF Deathmatch

A standalone DayZ deathmatch mod. Fight through free-for-all, team deathmatch, Gun Game and timed duels. Namalsk ships with 34 arena definitions and 31 in the default rotation, including Oilrig and the underground A3 complex. The arena atlas shows the spawns and proposed smaller layouts. [Arena atlas and designs](docs/arena-design/README.md)

## Install

1. Download the signed mod ZIP from Releases and extract `@DAFDeathmatch` to both the server and each client. Copy its public key from `Keys` into the server’s `keys` folder. [Releases](https://github.com/rogersau/DAFDeathmatch/releases)
2. Install Namalsk Island through Steam on both sides. Start from the official Namalsk mission data. For the island-only deathmatch setup, use the supplied `init.c` in your own mission folder and disable unwanted gas zones or survival events in that mission. [Namalsk Island](https://steamcommunity.com/sharedfiles/filedetails/?id=2289456201) · [Official mission files](https://github.com/SumrakDZN/Namalsk-Server) · [Deathmatch mission entry point](mpmissions/deathmatch.namalsk/init.c)
3. Load Namalsk Island and `@DAFDeathmatch` with `-mod` on both server and client. Select your Namalsk mission in the server config. Start the server with a fresh profile for the bundled rotation.
4. The first boot writes `DAFDeathmatch/settings.json`, `arenas.json` and `loadouts.json` inside the server profile. Existing profiles keep their settings and spawns. Back up custom files before replacing an arena rotation.

## Match settings

| Setting in `settings.json` | What it does |
|---|---|
| `autoStartDuels` | Starts duels automatically when eligible. Enabled on a fresh profile. |
| `duelTimeLimitMinutes` | Sets the duel clock. Defaults to 5 minutes. Use 0 for untimed duels. |
| `arenaBelowMinimumGraceSeconds` | Seconds an arena can stay below its minimum player count before its round clock is shortened. Defaults to 180. |
| `arenaBelowMinimumFinishSeconds` | Time left after shortening. Defaults to 60 seconds. |
| `excludedArenas` | Keeps named arenas out of rotation. Lantia, Vorkuta and Sebjan Mine start in reserve. |

Type `@status` or `@score` in local chat to check the match. The optional Editor Loader tree edit removes about a quarter of the standing trees across the active rotation. [Tree edit and installation](docs/arena-design/README.md#tree-cover)

## Build and test

On Windows with PowerShell 7, install DayZ Tools, DayZ Server and Namalsk Island through Steam. Run from the repository directory. Set the mission path to your own copy of the official server files.

```powershell
.\Build.ps1
.\Test-Namalsk.ps1 -NamalskMission 'D:\Namalsk-Server\Mission Files\regular.namalsk'
```

The builder writes the mod under `dist/@DAFDeathmatch`. Pass `-SigningKey` with your local BI private key to sign it. The smoke test launches a password-protected server with a fresh mission and profile, checks the 34-arena roster and waits for a round to start. Logs stay under `build`. [Credits](CREDITS.md)

