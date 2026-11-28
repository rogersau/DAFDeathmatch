class DAFDMWeaponConfig
{
	string weapon;
	ref TStringArray attachments = new TStringArray();
	ref TStringArray magazines = new TStringArray();
}

class DAFDMRoundTypeConfig
{
	string name;
	string displayName;
	string gameMode = "ffa";
	int weight = 1;
	int roundMinutes = 0;
	int scoreLimit = 0;
	string loadoutPool;
	ref TStringArray arenaNames = new TStringArray();
}

class DAFDMTeamAssignmentConfig
{
	string playerId;
	string team;
}

class DAFDMSettings
{
	private static ref DAFDMSettings s_Settings;

	int roundMinutes = 20;
	bool enableDuels = true;
	bool autoStartDuels = false;
	int duelTimeLimitMinutes = 0;
	bool enableFightRecaps = true;
	int respawnSeconds = 3;
	int roundTransitionSeconds = 10;
	int arenaBelowMinimumGraceSeconds = 180;
	int arenaBelowMinimumFinishSeconds = 60;
	int ffaScoreLimit = 25;
	int tdmScoreLimit = 50;
	int overtimeSeconds = 60;
	bool autoRespawn = true;
	string commandCharacter = "@";
	string version = "DAFDeathmatch 1.0";
	bool spawnArenaWalls = true;
	string arenaWallType = "Land_Castle_Wall1_20";
	bool enableArenaBoundaryEnforcement = true;
	float arenaBoundaryKillDistance = 70;
	float arenaBoundaryDamage = 33;
	int arenaBoundaryCheckSeconds = 10;
	int roundEndCountdownSeconds = 10;
	int roundEndCountdownIntervalSeconds = 5;
	bool enableRoundEndArtillerySound = true;
	float roundEndArtilleryDistance = 500;
	int corpseCleanupSeconds = 5;
	int deathDropCleanupSeconds = 60;
	bool enableUnconsciousness = true;
	bool enableAdminTestCommands = false;
	bool enablePlayerRespawnCommand = false;
	bool enableDiscordKillfeed = false;
	string discordKillfeedWebhookUrl = "";
	bool enableDiscordServerEvents = false;
	string discordServerEventsWebhookUrl = "";
	bool enableDiscordSeasonSummary = false;
	string discordSeasonSummaryWebhookUrl = "";
	string discordServerName = "";
	bool discordSuppressEmbeds = false;
	bool enableSeasonScoring = true;
	int seasonKillPoints = 3;
	int seasonHeadshotBonusPoints = 2;
	int seasonAssistPoints = 1;
	int seasonAssistWindowSeconds = 20;
	int seasonSummaryIntervalDays = 7;
	int seasonSummaryTopPlayers = 10;
	bool enableVoting = true;
	bool enableEndRoundVote = true;
	bool enableArenaVote = true;
	bool enableRoundTypeVote = true;
	int voteMinimumPlayers = 2;
	int voteDurationSeconds = 60;
	bool enableSpawnSafety = true;
	float spawnSafetyMinPlayerDistance = 12;
	float spawnSafetyMinEnemyDistance = 35;
	float spawnSafetyEnemyViewDistance = 120;
	float spawnSafetyEnemyViewAngleDegrees = 70;
	bool enableSpawnProtection = true;
	float spawnProtectionSeconds = 5.0;
	float spawnProtectionMovementThresholdMeters = 0.35;
	bool enableLowPopWarmup = true;
	int warmupPlayerThreshold = 1;
	int warmupActivateDelaySeconds = 30;
	int warmupTickSeconds = 1;
	int warmupInfectedTargetCount = 8;
	string warmupInfectedType = "ZmbM_CitizenASkinny_Brown";
	ref TStringArray warmupInfectedTypes = new TStringArray();
	float warmupInfectedMinSpawnDistance = 20;
	float warmupInfectedMaxSpawnDistance = 55;
	float warmupInfectedMovementSpeed = 1.0;
	float warmupStrafingLaneMeters = 8.0;
	float warmupStrafingSpeedMetersPerSecond = 2.0;
	bool warmupUnlimitedAmmo = true;
	bool forcePreferredWeaponFireMode = true;
	string teamAssignmentMode = "balancedRandom";
	bool enforceTDMTeamOutfits = true;
	bool enableTDMFriendlyFire = false;
	string tdmRedJacket = "TrackSuitJacket_Red";
	string tdmRedPants = "TrackSuitPants_Red";
	string tdmRedShoes = "JoggingShoes_Red";
	string tdmRedMask = "Bandana_RedPattern";
	string tdmRedArmband = "Armband_Red";
	string tdmBlueJacket = "TrackSuitJacket_Blue";
	string tdmBluePants = "TrackSuitPants_Blue";
	string tdmBlueShoes = "JoggingShoes_Blue";
	string tdmBlueMask = "Bandana_Blue";
	string tdmBlueArmband = "Armband_Blue";
	bool enableKillStreaks = true;
	int killStreakAnnouncementInterval = 5;
	int killStreakBountyThreshold = 5;
	int killStreakBountyPoints = 2;
	bool enableArenaTelemetry = true;
	int telemetrySpawnDeathSeconds = 5;
	ref TStringArray arenaRotation = new TStringArray();
	ref TStringArray excludedArenas = new TStringArray();
	ref TStringArray admins = new TStringArray();
	ref TStringArray teamNames = new TStringArray();
	ref array<ref DAFDMTeamAssignmentConfig> preassignedTeams = new array<ref DAFDMTeamAssignmentConfig>();
	ref array<ref DAFDMRoundTypeConfig> roundTypes = new array<ref DAFDMRoundTypeConfig>();
	ref array<ref DAFDMWeaponConfig> primaryWeapons = new array<ref DAFDMWeaponConfig>();
	ref array<ref DAFDMWeaponConfig> secondaryWeapons = new array<ref DAFDMWeaponConfig>();

	void DAFDMSettings()
	{
		if (!s_Settings)
			s_Settings = this;
	}

	static DAFDMSettings Instance()
	{
		return s_Settings;
	}

	static void Activate(DAFDMSettings settings)
	{
		s_Settings = settings;
	}

	bool Load()
	{
		bool loadedSuccessfully = true;
		if (!FileExist(DAFDMFilenames.DIRECTORY))
			MakeDirectory(DAFDMFilenames.DIRECTORY);

		if (FileExist(DAFDMFilenames.SETTINGS_JSON))
		{
			string previousData;
			string snapshotError;
			JsonFileLoader<ref DAFDMSettings>.MakeData(this, previousData, snapshotError, false);

			string loadError;
			if (!JsonFileLoader<ref DAFDMSettings>.LoadFile(DAFDMFilenames.SETTINGS_JSON, this, loadError))
			{
				loadedSuccessfully = false;
				string restoreError;
				JsonFileLoader<ref DAFDMSettings>.LoadData(previousData, this, restoreError);
				Print("DAFDeathmatch: settings reload failed; restored the last usable values. " + loadError);
			}
		}
		else
		{
			FillDefaults();
			JsonFileLoader<ref DAFDMSettings>.JsonSaveFile(DAFDMFilenames.SETTINGS_JSON, this);
		}

		if (GetGame().IsServer() && IsCLIParam("dafTestCommands"))
			enableAdminTestCommands = true;

		if (roundMinutes < 1)
			roundMinutes = 20;

		if (duelTimeLimitMinutes < 0)
			duelTimeLimitMinutes = 0;

		if (respawnSeconds < 0)
			respawnSeconds = 3;

		if (roundTransitionSeconds < 1)
			roundTransitionSeconds = 10;

		if (arenaBelowMinimumGraceSeconds < 0)
			arenaBelowMinimumGraceSeconds = 180;
		if (arenaBelowMinimumFinishSeconds < 1)
			arenaBelowMinimumFinishSeconds = 60;

		if (ffaScoreLimit < 1)
			ffaScoreLimit = 25;

		if (tdmScoreLimit < 1)
			tdmScoreLimit = 50;

		if (overtimeSeconds < 0)
			overtimeSeconds = 60;

		if (corpseCleanupSeconds < 0)
			corpseCleanupSeconds = 5;

		if (deathDropCleanupSeconds < 1)
			deathDropCleanupSeconds = 60;

		if (arenaBoundaryKillDistance < 0)
			arenaBoundaryKillDistance = 70;

		if (arenaBoundaryDamage < 0)
			arenaBoundaryDamage = 33;

		if (arenaBoundaryCheckSeconds < 1)
			arenaBoundaryCheckSeconds = 10;

		if (roundEndCountdownSeconds < 0)
			roundEndCountdownSeconds = 10;

		if (roundEndCountdownIntervalSeconds < 1)
			roundEndCountdownIntervalSeconds = 5;

		if (roundEndArtilleryDistance < 0)
			roundEndArtilleryDistance = 500;

		if (seasonKillPoints < 0)
			seasonKillPoints = 3;

		if (seasonHeadshotBonusPoints < 0)
			seasonHeadshotBonusPoints = 2;

		if (seasonAssistPoints < 0)
			seasonAssistPoints = 1;

		if (seasonAssistWindowSeconds < 1)
			seasonAssistWindowSeconds = 20;

		if (seasonSummaryIntervalDays < 1)
			seasonSummaryIntervalDays = 7;

		if (seasonSummaryTopPlayers < 1)
			seasonSummaryTopPlayers = 10;

		if (voteMinimumPlayers < 1)
			voteMinimumPlayers = 2;

		if (voteDurationSeconds < 1)
			voteDurationSeconds = 60;

		if (spawnSafetyMinPlayerDistance < 0)
			spawnSafetyMinPlayerDistance = 0;

		if (spawnSafetyMinEnemyDistance < 0)
			spawnSafetyMinEnemyDistance = 0;

		if (spawnSafetyEnemyViewDistance < 0)
			spawnSafetyEnemyViewDistance = 0;

		if (spawnSafetyEnemyViewAngleDegrees < 1)
			spawnSafetyEnemyViewAngleDegrees = 70;

		if (spawnProtectionSeconds < 0)
			spawnProtectionSeconds = 5.0;

		if (spawnProtectionMovementThresholdMeters < 0.05)
			spawnProtectionMovementThresholdMeters = 0.35;

		if (warmupPlayerThreshold < 1)
			warmupPlayerThreshold = 1;

		if (warmupActivateDelaySeconds < 0)
			warmupActivateDelaySeconds = 30;

		if (warmupTickSeconds < 1)
			warmupTickSeconds = 1;

		if (warmupInfectedTargetCount < 0)
			warmupInfectedTargetCount = 0;

		if (warmupInfectedType == "")
			warmupInfectedType = "ZmbM_CitizenASkinny_Brown";

		if (!warmupInfectedTypes)
			warmupInfectedTypes = new TStringArray();

		if (warmupInfectedTypes.Count() == 0)
			warmupInfectedTypes.Insert(warmupInfectedType);

		if (warmupInfectedMinSpawnDistance < 5)
			warmupInfectedMinSpawnDistance = 5;

		if (warmupInfectedMaxSpawnDistance < warmupInfectedMinSpawnDistance)
			warmupInfectedMaxSpawnDistance = warmupInfectedMinSpawnDistance + 10;

		if (warmupInfectedMovementSpeed < 0.1)
			warmupInfectedMovementSpeed = 1.0;

		if (warmupStrafingLaneMeters < 1.0)
			warmupStrafingLaneMeters = 8.0;

		if (warmupStrafingSpeedMetersPerSecond < 0.1)
			warmupStrafingSpeedMetersPerSecond = 2.0;

		if (commandCharacter.Length() == 0)
			commandCharacter = "@";
		commandCharacter = commandCharacter.Substring(0, 1);

		if (killStreakAnnouncementInterval < 1)
			killStreakAnnouncementInterval = 5;

		if (killStreakBountyThreshold < 1)
			killStreakBountyThreshold = 5;

		if (killStreakBountyPoints < 0)
			killStreakBountyPoints = 0;

		if (telemetrySpawnDeathSeconds < 1)
			telemetrySpawnDeathSeconds = 5;

		EnsureCollections();

		if (roundTypes.Count() == 0)
			FillDefaultRoundTypes();

		if (teamNames.Count() < 2)
			FillDefaultTeams();

		if (primaryWeapons.Count() == 0 || secondaryWeapons.Count() == 0)
			FillDefaultWeapons();

		PrintFormat("DAFDeathmatch: settings loaded. roundMinutes=%1 respawnSeconds=%2 autoRespawn=%3 enableDuels=%4 autoStartDuels=%5 duelTimeLimitMinutes=%6", roundMinutes, respawnSeconds, autoRespawn, enableDuels, autoStartDuels, duelTimeLimitMinutes);
		return loadedSuccessfully;
	}

	private void EnsureCollections()
	{
		if (!warmupInfectedTypes)
			warmupInfectedTypes = new TStringArray();
		if (!arenaRotation)
			arenaRotation = new TStringArray();
		if (!excludedArenas)
			excludedArenas = new TStringArray();
		if (!admins)
			admins = new TStringArray();
		if (!teamNames)
			teamNames = new TStringArray();
		if (!preassignedTeams)
			preassignedTeams = new array<ref DAFDMTeamAssignmentConfig>();
		if (!roundTypes)
			roundTypes = new array<ref DAFDMRoundTypeConfig>();
		if (!primaryWeapons)
			primaryWeapons = new array<ref DAFDMWeaponConfig>();
		if (!secondaryWeapons)
			secondaryWeapons = new array<ref DAFDMWeaponConfig>();
	}

	bool IsAdmin(PlayerIdentity identity)
	{
		if (!identity)
			return false;

		return admins.Find(identity.GetId()) >= 0;
	}

	private void FillDefaults()
	{
		autoStartDuels = true;
		duelTimeLimitMinutes = 5;
		if (DAFDMFilenames.IsNamalsk())
		{
			excludedArenas.Insert("Lantia");
			excludedArenas.Insert("Vorkuta");
			excludedArenas.Insert("SebjanMine");
		}
		else
			arenaRotation.Insert("default");
		FillDefaultRoundTypes();
		FillDefaultTeams();
		FillDefaultWeapons();
	}

	private void FillDefaultRoundTypes()
	{
		roundTypes.Clear();
		AddRoundType("normal", "Normal", 65, "normal");
		AddRoundType("snipers", "Snipers", 10, "snipers");
		AddRoundType("freshies", "Freshies", 10, "freshies");
		AddRoundType("juiced", "Juiced", 10, "juiced");
		AddRoundType("gungame", "Gun Game", 5, "gungame", "gungame");
	}

	private void AddRoundType(string name, string displayName, int weight, string loadoutPool, string gameMode = "ffa")
	{
		DAFDMRoundTypeConfig roundType = new DAFDMRoundTypeConfig();
		roundType.name = name;
		roundType.displayName = displayName;
		roundType.weight = weight;
		roundType.loadoutPool = loadoutPool;
		roundType.gameMode = gameMode;
		roundTypes.Insert(roundType);
	}

	private void FillDefaultTeams()
	{
		teamNames.Clear();
		teamNames.Insert("red");
		teamNames.Insert("blue");
	}

	private void FillDefaultWeapons()
	{
		primaryWeapons.Clear();
		secondaryWeapons.Clear();

		DAFDMWeaponConfig primary = new DAFDMWeaponConfig();
		primary.weapon = "M4A1";
		primary.attachments.Insert("M4_RISHndgrd");
		primary.attachments.Insert("M4_MPBttstck");
		primary.attachments.Insert("ACOGOptic");
		primary.magazines.Insert("Mag_STANAG_30Rnd");
		primary.magazines.Insert("Mag_STANAG_30Rnd");
		primaryWeapons.Insert(primary);

		DAFDMWeaponConfig secondary = new DAFDMWeaponConfig();
		secondary.weapon = "Glock19";
		secondary.magazines.Insert("Mag_Glock_15Rnd");
		secondary.magazines.Insert("Mag_Glock_15Rnd");
		secondaryWeapons.Insert(secondary);
	}
}
