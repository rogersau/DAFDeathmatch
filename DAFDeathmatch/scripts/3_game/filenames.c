class DAFDMFilenames
{
	static const string NAMALSK_ROSTER_JSON = "DAFDeathmatch/arenas/namalsk/rotation.json";
	static const string NAMALSK_A3_JSON = "DAFDeathmatch/arenas/namalsk/A3.json";

	static bool IsNamalsk()
	{
		string world = GetGame().GetWorldName();
		world.ToLower();
		return world == "namalsk";
	}

	static const string DIRECTORY = "$profile:DAFDeathmatch";
	static const string SETTINGS_JSON = "$profile:DAFDeathmatch/settings.json";
	static const string ARENAS_JSON = "$profile:DAFDeathmatch/arenas.json";
	static const string LOADOUTS_JSON = "$profile:DAFDeathmatch/loadouts.json";
	static const string SEASON_JSON = "$profile:DAFDeathmatch/season.json";
	static const string ARENA_TELEMETRY_JSON = "$profile:DAFDeathmatch/arena-telemetry.json";
	static const string AUTO_RESPAWN_JSON = "$profile:DAFDeathmatch/auto-respawn.json";
}
