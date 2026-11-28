class DAFDeathmatch
{
	private static const int COMMAND_HELP = 1;
	private static const int COMMAND_PLAYERS = 2;
	private static const int COMMAND_TIMELEFT = 3;
	private static const int COMMAND_SCORE = 4;
	private static const int COMMAND_STATUS = 5;
	private static const int COMMAND_TEAMS = 6;
	private static const int COMMAND_INSPECT = 7;
	private static const int COMMAND_SPAWNREPORT = 8;
	private static const int COMMAND_AUTORESPAWN = 9;
	private static const int COMMAND_ENDVOTE = 10;
	private static const int COMMAND_ARENAVOTE = 11;
	private static const int COMMAND_ROUNDVOTE = 12;
	private static const int COMMAND_VOTE = 13;
	private static const int COMMAND_RESPAWN = 14;
	private static const int COMMAND_VERSION = 15;
	private static const int COMMAND_ENDROUND = 16;
	private static const int COMMAND_FORCEROUND = 17;
	private static const int COMMAND_FORCEARENA = 18;
	private static const int COMMAND_FORCENEXT = 19;
	private static const int COMMAND_FORCETDM = 20;
	private static const int COMMAND_SHUFFLETEAMS = 21;
	private static const int COMMAND_SPAWNDUMMY = 22;
	private static const int COMMAND_CLEARDUMMIES = 23;
	private static const int COMMAND_TESTDROP = 24;
	private static const int COMMAND_RELOADCONFIG = 25;
	private static const int COMMAND_DISCORDTEST = 26;
	private static const int COMMAND_RANK = 27;
	private static const int COMMAND_STRAFING = 28;
	private static const int COMMAND_SPAWNCYCLE = 29;
	private static const int COMMAND_DUEL = 30;

	private ref DAFDMDuel m_Duel = new DAFDMDuel();
	private ref DAFDMWinnerStays m_Queue = new DAFDMWinnerStays();
	private bool m_QueuedSet;
	private ref DAFDMMapBallot m_Ballot = new DAFDMMapBallot();
	private string m_BallotRoundType;
	private string m_BallotWinner;
	private ref DAFDMTeamAssists m_Assists = new DAFDMTeamAssists();
	private ref DAFDMFightRecaps m_Fights = new DAFDMFightRecaps();

	private ref DAFDMSettings m_Settings;
	private ref DAFDMArenaRegistry m_Arenas;
	private ref DAFDMLoadoutRegistry m_Loadouts;
	private ref DAFDMSettings m_PendingSettings;
	private ref DAFDMArenaRegistry m_PendingArenas;
	private ref DAFDMLoadoutRegistry m_PendingLoadouts;
	private ref DAFDMScoreboard m_Scoreboard;
	private ref Timer m_RoundTimer;
	private DAFDMArena m_CurrentArena;
	private ref DAFDMRoundTypeConfig m_CurrentRoundType;
	private string m_CurrentGameMode;
	private string m_LastRoundTypeName;
	private string m_ForcedRoundTypeName;
	private string m_ForcedArenaName;
	private bool m_ForcedArenaRequiresEligibility;
	private string m_ForcedGameMode;
	private bool m_RoundActive;
	private ref DAFDMAutoRespawnPreferences m_AutoRespawnPreferences;
	private ref map<string, PlayerBase> m_PendingRespawns;
	private ref map<string, int> m_RespawnAttempts;
	private ref map<string, int> m_KillStreaks;
	private ref map<string, int> m_GunGameLevels;
	private ref map<string, int> m_SpawnCycleIndexes;
	private ref map<string, string> m_SpawnCycleArenas;
	private ref DAFDMLoadoutEngine m_LoadoutEngine;
	private ref DAFDMTeams m_Teams;
	private ref DAFDMSpawnSafety m_SpawnSafety;
	private ref DAFDMSpawnProtection m_SpawnProtection;
	private ref array<Object> m_RoundObjects;
	private ref array<PlayerBase> m_PendingTeleportLoadouts = new array<PlayerBase>();
	private ref array<PlayerBase> m_TestDummies;
	private ref DAFDMDeathFlow m_DeathFlow;
	private ref DAFDMLowPopWarmup m_Warmup;
	private ref DAFDMDiscord m_Discord;
	private ref DAFDMVoteManager m_Votes;
	private ref DAFDMSeason m_Season;
	private ref DAFDMArenaTelemetry m_ArenaTelemetry;
	private ref map<string, int> m_CommandRoutes;
	private bool m_VoteTickStarted;
	private bool m_SeasonSummaryTickStarted;
	private bool m_ArenaBoundaryTickStarted;
	private bool m_RoundEnding;
	private bool m_OvertimeActive;
	private float m_BelowMinimumSince = -1;
	private bool m_BelowMinimumFinish;
	private string m_PostMatchLabel;
	private bool m_Started;

	void DAFDeathmatch()
	{
		m_Settings = new DAFDMSettings();
		m_Settings.Load();
		DAFDMSettings.Activate(m_Settings);

		m_Arenas = new DAFDMArenaRegistry();
		m_Arenas.Load();

		m_Loadouts = new DAFDMLoadoutRegistry();
		m_Loadouts.Load();
		DAFDMConfigReport.PrintReport(m_Settings, m_Arenas, m_Loadouts, "startup");

		m_Scoreboard = new DAFDMScoreboard();
		m_RoundTimer = new Timer();
		m_CurrentGameMode = "ffa";
		m_ForcedRoundTypeName = "";
		m_ForcedArenaName = "";
		m_ForcedArenaRequiresEligibility = false;
		m_ForcedGameMode = "";
		m_AutoRespawnPreferences = new DAFDMAutoRespawnPreferences();
		m_AutoRespawnPreferences.Load();
		m_PendingRespawns = new map<string, PlayerBase>();
		m_RespawnAttempts = new map<string, int>();
		m_KillStreaks = new map<string, int>();
		m_GunGameLevels = new map<string, int>();
		m_SpawnCycleIndexes = new map<string, int>();
		m_SpawnCycleArenas = new map<string, string>();
		m_RoundObjects = new array<Object>();
		m_Teams = new DAFDMTeams(m_Settings);
		m_LoadoutEngine = new DAFDMLoadoutEngine(m_Settings, m_Loadouts, m_Teams, m_RoundObjects);
		m_SpawnSafety = new DAFDMSpawnSafety(m_Settings, m_Teams);
		m_SpawnProtection = new DAFDMSpawnProtection(m_Settings);
		m_TestDummies = new array<PlayerBase>();
		m_DeathFlow = new DAFDMDeathFlow(m_Settings.corpseCleanupSeconds, m_Settings.deathDropCleanupSeconds);
		m_Warmup = new DAFDMLowPopWarmup(m_Settings);
		m_Discord = new DAFDMDiscord();
		m_Votes = new DAFDMVoteManager();
		m_Season = new DAFDMSeason();
		m_Season.Load();
		m_ArenaTelemetry = new DAFDMArenaTelemetry(m_Settings);
		m_CommandRoutes = new map<string, int>();
		RegisterCommandRoutes();
		m_VoteTickStarted = false;
		m_SeasonSummaryTickStarted = false;
		m_ArenaBoundaryTickStarted = false;
		m_RoundEnding = false;
		m_OvertimeActive = false;
		m_PostMatchLabel = "";
		m_Started = false;
		ApplyWeaponFireModeSetting();
	}

	void Start()
	{
		if (m_Started)
			return;

		m_Started = true;
		DayZGame.Event_OnRPC.Insert(OnMapVoteRPC);
		EnsureRoundReady();
		m_Warmup.StartTick(this);
		StartVoteTick();
		StartSeasonSummaryTick();
		StartArenaBoundaryTick();
		DAFDMSurvivalNormalizer.StartTick();
		DAFDMBrokenLegRepair.StartTick();
		EvaluateWarmupState("start");
		m_Discord.PostServerReady(m_Settings);
		SeasonSummaryTick();
	}

	void Shutdown()
	{
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.CheckArenaMinimum);
		DayZGame.Event_OnRPC.Remove(OnMapVoteRPC);
		CancelDuelCallbacks();
		m_Started = false;
		m_RoundActive = false;
		m_RoundEnding = false;
		m_OvertimeActive = false;
		m_PostMatchLabel = "";
		m_RoundTimer.Stop();
		DAFDMRoundTimer.Stop();

		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.Start);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.StartRound);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.RefreshClientRoster);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.SendClientStateTo);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.RespawnIdentity);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.VoteTick);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.SeasonSummaryTick);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.ArenaBoundaryTick);

		m_Warmup.StopTick(this);
		m_SpawnProtection.StopAll();
		m_DeathFlow.CancelScheduledCallbacks();
		m_LoadoutEngine.CancelScheduledCallbacks();
		DAFDMSurvivalNormalizer.StopTick();
		DAFDMBrokenLegRepair.StopTick();
		CleanupRoundObjects();
		m_PendingRespawns.Clear();
		m_RespawnAttempts.Clear();
		m_Season.FlushSave();
		m_ArenaTelemetry.Save();

		m_VoteTickStarted = false;
		m_SeasonSummaryTickStarted = false;
		m_ArenaBoundaryTickStarted = false;
		Print("DAFDeathmatch: shutdown complete");
	}

	void StartRound()
	{
		// A transition callback can still be queued if an admin/reload started the
		// next round early. Never reset a live round from that stale callback.
		if (m_RoundActive)
			return;

		CleanupRoundObjects();
		ApplyPendingConfig();
		m_Fights = new DAFDMFightRecaps();
		m_Assists = new DAFDMTeamAssists();
		m_CurrentArena = null;
		UpdateDuelRoster();
		if (m_Settings.enableDuels && m_Duel.WantsToStart(m_Settings.autoStartDuels) && TryStartDuel())
		{
			m_CurrentRoundType = new DAFDMRoundTypeConfig();
			m_CurrentRoundType.name = "duel";
			m_CurrentRoundType.displayName = "Duel";
			m_CurrentRoundType.scoreLimit = 5;
			m_CurrentRoundType.loadoutPool = "normal";
			m_CurrentGameMode = "duel";
		}
		else
		{
			m_CurrentRoundType = PickRoundType();
			if (m_CurrentRoundType)
			{
				m_CurrentGameMode = PickGameMode(m_CurrentRoundType);
				if (m_ForcedArenaName == "" && m_BallotWinner != "")
				{
					m_ForcedArenaName = m_BallotWinner;
					m_ForcedArenaRequiresEligibility = true;
				}
				m_CurrentArena = PickForcedArena();
			}
		}
		m_BallotWinner = "";
		m_BallotRoundType = "";
		if (!m_CurrentRoundType)
		{
			Print("DAFDeathmatch: cannot start round because no enabled round type is playable at this population");
			return;
		}
		if (!m_CurrentArena)
			m_CurrentArena = m_Arenas.PickArenaForRound(m_Settings, m_CurrentRoundType, GetPlayerCount());

		if (!m_CurrentArena)
		{
			Print("DAFDeathmatch: cannot start round because no arena is configured");
			return;
		}

		m_RoundActive = true;
		m_BelowMinimumSince = -1;
		m_BelowMinimumFinish = false;
		m_RoundEnding = false;
		m_OvertimeActive = false;
		m_PostMatchLabel = "";
		m_Scoreboard.Reset();
		m_Season.ClearRoundDamage();
		m_KillStreaks.Clear();
		m_GunGameLevels.Clear();
		DAFRoundStats.Reset("DAFDeathmatch.StartRound");
		m_Teams.Reset();
		m_Discord.ResetRoundStats();
		m_ArenaTelemetry.BeginRound(m_CurrentArena.GetName(), GetRoundDisplayName(), GetPlayerCount());
		DAFRPC.SendKillfeedReset();
		BroadcastLeaderboard();
		PrintFormat("DAFDeathmatch: %1 round started in arena %2", GetRoundDisplayName(), m_CurrentArena.GetName());

		SpawnArenaWalls();
		int roundMinutes = GetRoundMinutes();
		StartRoundClock(roundMinutes);
		DAFDMChat.Announce("Round started: " + GetRoundDisplayName());
		m_Discord.PostRoundStart(m_Settings, GetRoundDisplayName(), m_CurrentArena.GetName(), m_CurrentGameMode, roundMinutes);

		BroadcastClientState();
		RespawnAllPlayers();
		if (m_Duel.active)
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.CheckDuelEquipment, 20000, false);
		EvaluateWarmupState("round started");
		if (!m_Duel.active && m_CurrentArena.GetMinimumPlayers() > 0 && m_Settings.arenaBelowMinimumGraceSeconds > 0)
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.CheckArenaMinimum, 1000, true);
		CheckArenaPlayerCapacity("round started");
	}

	private void StartRoundClock(int minutes)
	{
		m_RoundTimer.Stop();
		if (minutes == 0)
		{
			DAFDMRoundTimer.Stop();
			return;
		}
		DAFDMRoundTimer.Start(minutes, BuildRoundHudLabel());
		m_RoundTimer.Run(minutes * 60, this, "OnRoundTimeExpired");
	}

	void EndRound()
	{
		if (!m_RoundActive || m_RoundEnding)
			return;

		FinishRound(BuildCurrentResultLabel(), "round ended");
	}

	void OnRoundTimeExpired()
	{
		if (!m_RoundActive || m_RoundEnding)
			return;

		if (m_Duel.active)
		{
			FinishPlayedDuel("duel time limit");
			return;
		}

		if (m_BelowMinimumFinish)
		{
			FinishRound(BuildCurrentResultLabel(), "below arena minimum");
			return;
		}

		if (HasUniqueLeader())
		{
			FinishRound(BuildCurrentResultLabel(), "time limit");
			return;
		}

		if (m_Settings.overtimeSeconds > 0)
		{
			StartOvertime();
			return;
		}

		FinishRound("Draw", "time limit");
	}

	void StartOvertime()
	{
		m_OvertimeActive = true;
		m_RoundTimer.Stop();
		m_RoundTimer.Run(m_Settings.overtimeSeconds, this, "OnOvertimeExpired");
		DAFDMRoundTimer.StartSeconds(m_Settings.overtimeSeconds, BuildRoundHudLabel());
		DAFDMChat.Announce("Sudden death! Next decisive kill wins");
		BroadcastClientState();
	}

	void OnOvertimeExpired()
	{
		if (!m_RoundActive || m_RoundEnding)
			return;

		if (HasUniqueLeader())
			FinishRound(BuildCurrentResultLabel(), "overtime");
		else
			FinishRound("Draw", "overtime");
	}

	void FinishRound(string resultLabel, string reason)
	{
		if (!m_RoundActive || m_RoundEnding)
			return;

		CancelDuelCallbacks();
		m_RoundEnding = true;
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.CheckArenaMinimum);
		m_OvertimeActive = false;
		m_PostMatchLabel = resultLabel;
		m_RoundTimer.Stop();
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.RespawnIdentity);
		m_PendingRespawns.Clear();
		m_RespawnAttempts.Clear();
		string cancelledVote;
		m_Votes.Cancel(cancelledVote);
		if (cancelledVote != "")
			DAFDMChat.Announce(cancelledVote);
		PlayRoundEndWarningSound();
		DAFDMChat.Announce(resultLabel);
		PrintFormat("DAFDeathmatch: post-match started result=%1 reason=%2", resultLabel, reason);

		int postMatchSeconds = GetRoundEndCountdownSeconds();
		if (postMatchSeconds <= 0)
		{
			CompleteRoundEnd();
			return;
		}

		OpenMapBallot();
		DAFDMRoundTimer.StartSeconds(postMatchSeconds, resultLabel);
		m_RoundTimer.Run(postMatchSeconds, this, "CompleteRoundEnd");
		BroadcastClientState();
	}

	void CompleteRoundEnd()
	{
		if (!m_RoundActive)
			return;

		if (!m_RoundEnding)
			PlayRoundEndWarningSound();

		if (m_Ballot.arenas.Count() > 0)
		{
			if (m_ForcedArenaName == "" && GetPlayerCount() >= m_Settings.voteMinimumPlayers)
				m_BallotWinner = m_Ballot.Winner();
			if (m_BallotWinner != "")
				DAFDMChat.Announce("Map vote winner: " + m_BallotWinner);
			m_Ballot.Reset();
			BroadcastMapBallot();
		}
		m_QueuedSet = false;
		m_RoundActive = false;
		m_RoundEnding = false;
		m_OvertimeActive = false;
		m_RoundTimer.Stop();
		DAFDMRoundTimer.Stop();
		BroadcastClientState();
		m_Discord.PostRoundEnd(m_Settings, m_Scoreboard, m_Settings, GetRoundDisplayName(), m_CurrentGameMode, m_Settings.teamNames);
		m_ArenaTelemetry.EndRound();
		if (m_Duel.active)
		{
			if (m_Settings.autoStartDuels)
				m_Duel.CloseMatch();
			else
				m_Duel = new DAFDMDuel();
		}
		CleanupRoundObjects();
		Print("DAFDeathmatch: round ended");

		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.StartRound, m_Settings.roundTransitionSeconds * 1000, false);
	}

	void OnPlayerConnected(PlayerBase player)
	{
		if (!player)
			return;

		m_Teams.Assign(player.GetIdentity(), m_CurrentGameMode);
		PrintFormat("DAFDeathmatch: client connected type=%1", player.GetType());

		if (m_CurrentArena)
			m_CurrentArena.FaceCenter(player);

		if (m_Duel.active && player.GetIdentity() && !m_Duel.Contains(player.GetIdentity().GetId()))
		{
			player.ClearInventory();
			player.SetPosition(PickSafeSpawn(player.GetIdentity(), player));
			DAFDMChat.MessagePlayer(player, "Type " + m_Settings.commandCharacter + "duel queue to play Winner Stays. Otherwise normal rotation resumes after this point.");
		}
		EvaluateWarmupState("player connected");
		CheckArenaPlayerCapacity("player connected");
		if (player.GetIdentity())
		{
			m_Season.EnsurePlayer(player.GetIdentity());
			SendClientStateTo(player.GetIdentity());
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.RefreshClientRoster, 1000, false, "player connected delayed");
			BroadcastLeaderboard();
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.SendClientStateTo, 1000, false, player.GetIdentity());
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.SendClientStateTo, 3000, false, player.GetIdentity());
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.SendClientStateTo, 6000, false, player.GetIdentity());
		}
	}

	void ResetConnectedPlayer(PlayerIdentity identity)
	{
		if (!identity)
			return;

		// The scoreboard is round-scoped and keyed by identity. Preserve an
		// existing score across reconnects; Ensure initializes first-time joins.
		m_Scoreboard.Ensure(identity);
		DAFRoundStats.Ensure(identity);
		m_Season.EnsurePlayer(identity);
		m_Teams.Assign(identity, m_CurrentGameMode);
		EvaluateWarmupState("player reset");
		SendClientStateTo(identity);
		BroadcastLeaderboard();
	}

	void OnPlayerKilled(PlayerBase victim, PlayerBase killer, EntityAI weapon, bool headshot)
	{
		if (!victim)
			return;

		PlayerIdentity victimIdentity = victim.GetIdentity();
		bool wasTestDummy = IsTestDummy(victim);
		UntrackTestDummy(victim);
		m_DeathFlow.OnKilled(victim);
		if (wasTestDummy || IsTestDummy(killer))
		{
			m_Season.ClearDamageForVictim(victimIdentity);
			return;
		}

		string recap;
		if (victimIdentity)
		{
			if (m_Settings.enableFightRecaps && m_RoundActive && !m_RoundEnding && killer && killer != victim && killer.GetIdentity())
			{
				if (!IsTeamRound() || m_Teams.GetTeam(victimIdentity, m_CurrentGameMode) != m_Teams.GetTeam(killer.GetIdentity(), m_CurrentGameMode))
					recap = m_Fights.Recap(victimIdentity.GetId(), killer.GetIdentity().GetId(), GetGame().GetTime());
			}
			m_Fights.Forget(victimIdentity.GetId());
		}
		// Deaths can still arrive during the countdown or round transition. Clean
		// them up, but never score or queue an old-round respawn.
		if (!m_RoundActive || m_RoundEnding)
		{
			m_Season.ClearDamageForVictim(victimIdentity);
			return;
		}

		m_ArenaTelemetry.RegisterDeath(victim);
		if (m_Duel.active && victimIdentity)
		{
			FinishDuelPoint(victim, killer, weapon, headshot);
			SendDeathSummary(victim, recap);
			return;
		}
		DemoteGunGameOnDeath(victim);

		HandleKillScore(victim, killer, weapon, headshot);
		if (victimIdentity)
			m_Assists.Forget(victimIdentity.GetId());
		SendDeathSummary(victim, recap);
		m_Season.ClearDamageForVictim(victimIdentity);

		BroadcastClientState();
		BroadcastLeaderboard();

		if (!m_RoundEnding && victimIdentity && ShouldAutoRespawn(victimIdentity))
		{
			m_PendingRespawns.Set(victimIdentity.GetId(), victim);
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.RespawnIdentity, m_Settings.respawnSeconds * 1000, false, victimIdentity, victim);
		}
	}

	private void SendDeathSummary(PlayerBase victim, string recap)
	{
		if (m_PostMatchLabel != "")
		{
			if (recap != "")
				recap = m_PostMatchLabel + "\n" + recap;
			else
				recap = m_PostMatchLabel;
		}
		if (recap != "")
			DAFRPC.SendFightRecap(victim, recap);
	}

	void OnPlayerDamaged(PlayerBase victim, PlayerBase attacker, float healthDamage)
	{
		if (!m_RoundActive || m_RoundEnding)
			return;

		if (!victim || !attacker || victim == attacker)
			return;

		if (IsTestDummy(victim) || IsTestDummy(attacker))
			return;

		if (IsTeamRound())
		{
			string victimTeam = m_Teams.GetTeam(victim.GetIdentity(), m_CurrentGameMode);
			string attackerTeam = m_Teams.GetTeam(attacker.GetIdentity(), m_CurrentGameMode);
			if (victimTeam != "" && victimTeam == attackerTeam)
				return;
			if (victimTeam != "" && attackerTeam != "" && victim.GetIdentity() && attacker.GetIdentity())
				m_Assists.Hit(attacker.GetIdentity().GetId(), victim.GetIdentity().GetId(), healthDamage, GetGame().GetTime());
		}

		if (m_Settings.enableFightRecaps && victim.GetIdentity() && attacker.GetIdentity())
			m_Fights.Hit(attacker.GetIdentity().GetId(), victim.GetIdentity().GetId(), healthDamage, GetGame().GetTime());
		if (!m_Duel.active)
			m_Season.RegisterDamage(victim, attacker, m_Settings.seasonAssistWindowSeconds);
		m_ArenaTelemetry.RegisterDamage(victim);
	}

	void HandleKillScore(PlayerBase victim, PlayerBase killer, EntityAI weapon, bool headshot)
	{
		PlayerIdentity victimIdentity = victim.GetIdentity();
		PlayerIdentity killerIdentity;
		if (killer)
			killerIdentity = killer.GetIdentity();

		if (!killer || killer == victim)
		{
			m_Scoreboard.AddDeath(victimIdentity);
			ResetKillStreak(victimIdentity);
			return;
		}

		if (IsTeamRound())
		{
			string victimTeam = m_Teams.GetTeam(victimIdentity, m_CurrentGameMode);
			string killerTeam = m_Teams.GetTeam(killerIdentity, m_CurrentGameMode);
			if (victimTeam != "" && killerTeam != "" && victimTeam == killerTeam)
			{
				m_Scoreboard.AddDeath(victimIdentity);
				ResetKillStreak(victimIdentity);
				PrintFormat("DAFDeathmatch: friendly kill ignored for team score team=%1", killerTeam);
				return;
			}

			m_Scoreboard.AddKill(killerIdentity, victimIdentity);
			m_Scoreboard.AddTeamKill(killerTeam);
			if (killerTeam != "" && victimTeam != "" && killerIdentity && victimIdentity)
				AwardTeamAssist(victimIdentity.GetId(), victimIdentity.GetName(), killerIdentity.GetId(), killerTeam);
			RegisterKillStreak(victimIdentity, killerIdentity);
			OnScoredPvpKill(victim, killer, weapon, headshot);
			AwardSeasonPvpPoints(victimIdentity, killerIdentity, headshot);
			CheckForScoreWinner();
			return;
		}

		m_Scoreboard.AddKill(killerIdentity, victimIdentity);
		RegisterKillStreak(victimIdentity, killerIdentity);
		OnScoredPvpKill(victim, killer, weapon, headshot);
		AwardSeasonPvpPoints(victimIdentity, killerIdentity, headshot);
		if (IsGunGameRound())
		{
			AdvanceGunGame(killer, weapon);
			CheckForScoreWinner();
			return;
		}
		CheckForScoreWinner();
	}

	private void AwardTeamAssist(string victimId, string victimName, string killerId, string killerTeam)
	{
		array<PlayerIdentity> roster = new array<PlayerIdentity>();
		GetGame().GetPlayerIndentities(roster);
		TStringArray teammates = new TStringArray();
		foreach (PlayerIdentity member: roster)
		{
			if (member && m_Teams.GetTeam(member, m_CurrentGameMode) == killerTeam)
				teammates.Insert(member.GetId());
		}
		string id = m_Assists.Credit(victimId, killerId, teammates, GetGame().GetTime());
		if (id == "")
			return;
		PlayerIdentity helper = FindIdentityById(id);
		if (helper)
		{
			DAFDMScore score = m_Scoreboard.Ensure(helper);
			score.assists++;
			DAFDMChat.MessagePlayer(helper.GetPlayer(), "Kill assist on " + victimName);
		}
	}

	void AdvanceGunGame(PlayerBase killer, EntityAI weapon)
	{
		if (!killer || !killer.GetIdentity() || m_RoundEnding)
			return;

		string playerId = killer.GetIdentity().GetId();
		int level = GetGunGameLevel(killer.GetIdentity());
		DAFDMLoadoutWeaponConfig requiredWeapon = m_Loadouts.GetGunGameWeapon(GetRoundLoadoutPool(), level);
		if (!IsGunGameWeaponMatch(weapon, requiredWeapon))
		{
			if (requiredWeapon)
				DAFDMChat.MessagePlayer(killer, "Gun Game: use " + requiredWeapon.type + " to advance");
			return;
		}

		level++;
		m_GunGameLevels.Set(playerId, level);
		int weaponCount = m_Loadouts.GetGunGameWeaponCount(GetRoundLoadoutPool());
		if (weaponCount > 0 && level >= weaponCount)
		{
			FinishRound(killer.GetIdentity().GetName() + " wins Gun Game", "gun game completed");
			return;
		}

		DAFDMLoadoutWeaponConfig nextWeapon = m_Loadouts.GetGunGameWeapon(GetRoundLoadoutPool(), level);
		if (!nextWeapon)
			return;

		m_LoadoutEngine.EquipPlayer(killer, GetRoundLoadoutPool(), m_CurrentGameMode, nextWeapon, true);
		DAFDMSurvivalNormalizer.NormalizePlayer(killer);
		string tierText = string.Format("TIER %1/%2 - %3", level + 1, weaponCount, nextWeapon.type);
		DAFRPC.SendGunGameTier(killer.GetIdentity(), tierText, true);
		DAFDMChat.MessagePlayer(killer, "Gun Game: " + tierText);
		if (level == weaponCount - 1)
			DAFDMChat.Announce(killer.GetIdentity().GetName() + " has reached the FINAL WEAPON!");
		BroadcastClientState();
	}

	bool IsGunGameWeaponMatch(EntityAI weapon, DAFDMLoadoutWeaponConfig requiredWeapon)
	{
		if (!weapon || !requiredWeapon)
			return false;

		if (weapon.GetType() == requiredWeapon.type)
			return true;

		if (requiredWeapon.fallbackTypes && requiredWeapon.fallbackTypes.Find(weapon.GetType()) >= 0)
			return true;

		return false;
	}

	int GetGunGameLevel(PlayerIdentity identity)
	{
		if (!identity)
			return 0;

		int level = 0;
		m_GunGameLevels.Find(identity.GetId(), level);
		return level;
	}

	void DemoteGunGameOnDeath(PlayerBase victim)
	{
		if (!IsGunGameRound() || !victim || !victim.GetIdentity())
			return;

		int weaponCount = m_Loadouts.GetGunGameWeaponCount(GetRoundLoadoutPool());
		if (weaponCount < 2)
			return;

		int level = GetGunGameLevel(victim.GetIdentity());
		bool shouldDemote = IsHardcoreGunGameRound() && level > 0;
		if (!shouldDemote && level == weaponCount - 1)
			shouldDemote = true;

		if (!shouldDemote)
			return;

		m_GunGameLevels.Set(victim.GetIdentity().GetId(), level - 1);
		PrintFormat("DAFDeathmatch: Gun Game death demoted %1 to tier %2/%3", victim.GetIdentity().GetName(), level, weaponCount);
	}

	void RegisterKillStreak(PlayerIdentity victim, PlayerIdentity killer)
	{
		if (!victim || !killer)
			return;

		int endedStreak = 0;
		m_KillStreaks.Find(victim.GetId(), endedStreak);
		m_KillStreaks.Set(victim.GetId(), 0);

		int killerStreak = 0;
		m_KillStreaks.Find(killer.GetId(), killerStreak);
		killerStreak++;
		m_KillStreaks.Set(killer.GetId(), killerStreak);

		if (!m_Settings.enableKillStreaks)
			return;

		if (endedStreak >= m_Settings.killStreakBountyThreshold)
		{
			int awarded = m_Season.AwardBonus(killer, m_Settings.killStreakBountyPoints, m_Settings, "streak bounty");
			if (awarded > 0)
				SendSeasonPointsPopup(killer, "+" + awarded.ToString() + " BOUNTY");
			DAFDMChat.Announce(string.Format("%1 ended %2's %3 kill streak", killer.GetName(), victim.GetName(), endedStreak));
		}

		if ((killerStreak % m_Settings.killStreakAnnouncementInterval) == 0)
			DAFDMChat.Announce(string.Format("%1 is on a %2 kill streak", killer.GetName(), killerStreak));
	}

	void ResetKillStreak(PlayerIdentity identity)
	{
		if (identity)
			m_KillStreaks.Set(identity.GetId(), 0);
	}

	void AwardSeasonPvpPoints(PlayerIdentity victimIdentity, PlayerIdentity killerIdentity, bool headshot)
	{
		int killPoints = m_Season.AwardKill(killerIdentity, headshot, m_Settings);
		if (killPoints > 0)
			SendSeasonPointsPopup(killerIdentity, BuildKillPointsPopup(killPoints, headshot));

		TStringArray unconIds = new TStringArray();
		m_Season.AwardUncons(victimIdentity, killerIdentity, m_Settings, unconIds);
		SendUnconPointsPopups(unconIds);
	}

	string BuildKillPointsPopup(int points, bool headshot)
	{
		return string.Format("+%1", points);
	}

	void SendUnconPointsPopups(TStringArray unconIds)
	{
		if (!unconIds || m_Settings.seasonAssistPoints <= 0)
			return;

		foreach (string unconId: unconIds)
		{
			PlayerIdentity identity = FindIdentityById(unconId);
			if (identity)
				SendSeasonPointsPopup(identity, string.Format("+%1", m_Settings.seasonAssistPoints));
		}
	}

	void SendSeasonPointsPopup(PlayerIdentity identity, string text)
	{
		if (!identity || text == "")
			return;

		DAFRPC.SendSeasonPointsPopup(identity, text);
	}

	void OnScoredPvpKill(PlayerBase victim, PlayerBase killer, EntityAI weapon, bool headshot)
	{
		if (!victim || !killer)
			return;

		if (IsTestDummy(victim) || IsTestDummy(killer))
			return;

		m_Discord.RegisterPvpKill(m_Settings, victim, killer, weapon, headshot);
		m_Discord.PostKillfeedKill(m_Settings, victim, killer, weapon, headshot);
		m_ArenaTelemetry.RegisterPvpKill();
	}

	void OnPlayerPickedUpItem(PlayerBase player, EntityAI item)
	{
		m_DeathFlow.OnItemPickedUp(player, item);

		Weapon_Base weapon = Weapon_Base.Cast(item);
		if (weapon)
			DAFWeaponFireModeHelper.SetPreferredFireMode(weapon);
	}

	int GetRoundKills(PlayerIdentity identity)
	{
		return m_Scoreboard.GetKills(identity);
	}

	int GetRoundDeaths(PlayerIdentity identity)
	{
		return m_Scoreboard.GetDeaths(identity);
	}

	void OnEvent(EventType eventTypeId, Param params)
	{
		if (eventTypeId != ChatMessageEventTypeID)
			return;

		ChatMessageEventParams chatParams = ChatMessageEventParams.Cast(params);
		if (!chatParams)
			return;

		OnChat(chatParams.param2, chatParams.param3);
	}

	void OnChat(string playerName, string message)
	{
		string args;
		string command = ParseCommand(message, args);
		if (command == "")
			return;

		PlayerBase source = FindUniquePlayerByName(playerName);
		if (!source)
		{
			PrintFormat("DAFDeathmatch: command rejected because player name '%1' was missing or ambiguous", playerName);
			return;
		}

		HandleCommand(source, command, args);
	}

	string ParseCommand(string input, out string args)
	{
		args = "";
		int end = input.Length();
		if (end == 0 || input.Get(0) != m_Settings.commandCharacter)
			return "";

		string verb;
		for (int cursor = 1; cursor < end; cursor++)
		{
			string letter = input.Get(cursor);
			if (letter == " ")
			{
				int remaining = end - cursor - 1;
				if (remaining > 0)
					args = input.Substring(end - remaining, remaining);
				break;
			}
			verb += letter;
		}
		verb.ToLower();
		return verb;
	}

	void HandleCommand(PlayerBase source, string command, string args)
	{
		int route;
		if (!m_CommandRoutes.Find(command, route))
		{
			DAFDMChat.MessagePlayer(source, "Invalid command: " + command);
			return;
		}

		switch (route)
		{
		case COMMAND_DUEL:
			HandleDuelCommand(source, args);
			break;
		case COMMAND_HELP:
			SendHelp(source);
			break;
		case COMMAND_PLAYERS:
			DAFDMChat.MessagePlayer(source, string.Format("Players: %1", GetPlayerCount()));
			break;
		case COMMAND_TIMELEFT:
			if (m_Duel.active && !m_RoundEnding)
				DAFDMChat.MessagePlayer(source, "First to five | " + GetDuelStatus());
			else
				DAFDMChat.MessagePlayer(source, "Time remaining: " + DAFDMRoundTimer.GetRemainingText());
			break;
		case COMMAND_SCORE:
			SendScore(source);
			break;
		case COMMAND_RANK:
			SendRank(source);
			break;
		case COMMAND_STATUS:
			SendStatus(source);
			break;
		case COMMAND_TEAMS:
			SendTeams(source);
			break;
		case COMMAND_INSPECT:
			SendInspect(source);
			break;
		case COMMAND_SPAWNREPORT:
			if (!RequireAdmin(source))
				return;

			SendSpawnReport(source);
			break;
		case COMMAND_SPAWNCYCLE:
			if (!RequireAdminTestCommand(source))
				return;

			CycleConfiguredSpawn(source, args);
			break;
		case COMMAND_AUTORESPAWN:
			ToggleAutoRespawn(source);
			break;
		case COMMAND_ENDVOTE:
			StartEndRoundVote(source);
			break;
		case COMMAND_ARENAVOTE:
			StartArenaVote(source, args);
			break;
		case COMMAND_ROUNDVOTE:
			StartRoundTypeVote(source, args);
			break;
		case COMMAND_VOTE:
			CastVote(source, args);
			break;
		case COMMAND_RESPAWN:
			if (!CanUseRespawnCommand(source))
				return;

			RespawnFromCommand(source);
			break;
		case COMMAND_VERSION:
			DAFDMChat.MessagePlayer(source, m_Settings.version);
			break;
		case COMMAND_ENDROUND:
			if (!RequireAdmin(source))
				return;

			DAFDMChat.Announce("Admin ended the round");
			EndRound();
			break;
		case COMMAND_FORCEROUND:
			if (!RequireAdmin(source))
				return;

			ForceRound(source, args);
			break;
		case COMMAND_FORCEARENA:
			if (!RequireAdmin(source))
				return;

			ForceArena(source, args);
			break;
		case COMMAND_FORCENEXT:
			if (!RequireAdmin(source))
				return;

			ForceNext(source, args);
			break;
		case COMMAND_FORCETDM:
			if (!RequireAdmin(source))
				return;

			ForceTeamDeathmatch(source, args);
			break;
		case COMMAND_SHUFFLETEAMS:
			if (!RequireAdmin(source))
				return;

			ShuffleTeams(source);
			break;
		case COMMAND_SPAWNDUMMY:
			if (!RequireAdminTestCommand(source))
				return;

			SpawnTestDummies(source, args);
			break;
		case COMMAND_CLEARDUMMIES:
			if (!RequireAdminTestCommand(source))
				return;

			ClearTestDummies();
			DAFDMChat.MessagePlayer(source, "Cleared test dummies");
			break;
		case COMMAND_TESTDROP:
			if (!RequireAdminTestCommand(source))
				return;

			SpawnTestDrop(source, args);
			break;
		case COMMAND_RELOADCONFIG:
			if (!RequireAdmin(source))
				return;

			if (!QueueConfigReload())
			{
				DAFDMChat.MessagePlayer(source, "Config reload failed; current config remains active");
				return;
			}
			EnsureRoundReady();
			DAFDMChat.MessagePlayer(source, "Config reloaded for future rounds");
			break;
		case COMMAND_DISCORDTEST:
			if (!RequireAdmin(source))
				return;

			DiscordTest(source, args);
			break;
		case COMMAND_STRAFING:
			SetWarmupStrafing(source, args);
			break;
		default:
			DAFDMChat.MessagePlayer(source, "Invalid command: " + command);
		}
	}

	void RegisterCommandRoutes()
	{
		m_CommandRoutes.Set("help", COMMAND_HELP);
		m_CommandRoutes.Set("duel", COMMAND_DUEL);
		m_CommandRoutes.Set("players", COMMAND_PLAYERS);
		m_CommandRoutes.Set("timeleft", COMMAND_TIMELEFT);
		m_CommandRoutes.Set("score", COMMAND_SCORE);
		m_CommandRoutes.Set("rank", COMMAND_RANK);
		m_CommandRoutes.Set("status", COMMAND_STATUS);
		m_CommandRoutes.Set("teams", COMMAND_TEAMS);
		m_CommandRoutes.Set("inspect", COMMAND_INSPECT);
		m_CommandRoutes.Set("spawnreport", COMMAND_SPAWNREPORT);
		m_CommandRoutes.Set("spawncycle", COMMAND_SPAWNCYCLE);
		m_CommandRoutes.Set("autorespawn", COMMAND_AUTORESPAWN);
		m_CommandRoutes.Set("endvote", COMMAND_ENDVOTE);
		m_CommandRoutes.Set("arenavote", COMMAND_ARENAVOTE);
		m_CommandRoutes.Set("roundvote", COMMAND_ROUNDVOTE);
		m_CommandRoutes.Set("eventvote", COMMAND_ROUNDVOTE);
		m_CommandRoutes.Set("vote", COMMAND_VOTE);
		m_CommandRoutes.Set("respawn", COMMAND_RESPAWN);
		m_CommandRoutes.Set("version", COMMAND_VERSION);
		m_CommandRoutes.Set("endround", COMMAND_ENDROUND);
		m_CommandRoutes.Set("forceround", COMMAND_FORCEROUND);
		m_CommandRoutes.Set("forcearena", COMMAND_FORCEARENA);
		m_CommandRoutes.Set("forcenext", COMMAND_FORCENEXT);
		m_CommandRoutes.Set("forcetdm", COMMAND_FORCETDM);
		m_CommandRoutes.Set("shuffleteams", COMMAND_SHUFFLETEAMS);
		m_CommandRoutes.Set("spawndummy", COMMAND_SPAWNDUMMY);
		m_CommandRoutes.Set("cleardummies", COMMAND_CLEARDUMMIES);
		m_CommandRoutes.Set("testdrop", COMMAND_TESTDROP);
		m_CommandRoutes.Set("reloadconfig", COMMAND_RELOADCONFIG);
		m_CommandRoutes.Set("discordtest", COMMAND_DISCORDTEST);
		m_CommandRoutes.Set("strafing", COMMAND_STRAFING);
	}

	bool QueueConfigReload()
	{
		DAFDMSettings settings = new DAFDMSettings();
		DAFDMArenaRegistry arenas = new DAFDMArenaRegistry();
		DAFDMLoadoutRegistry loadouts = new DAFDMLoadoutRegistry();
		bool settingsLoaded = settings.Load();
		bool arenasLoaded = arenas.Load();
		bool loadoutsLoaded = loadouts.Load();
		if (!settingsLoaded || !arenasLoaded || !loadoutsLoaded)
			return false;

		CancelMapBallot();
		m_PendingSettings = settings;
		m_PendingArenas = arenas;
		m_PendingLoadouts = loadouts;
		DAFDMConfigReport.PrintReport(settings, arenas, loadouts, "pending reload");
		return true;
	}

	void ApplyPendingConfig()
	{
		if (!m_PendingSettings || !m_PendingArenas || !m_PendingLoadouts)
			return;

		m_Warmup.StopTick(this);
		m_LoadoutEngine.CancelScheduledCallbacks();
		m_DeathFlow.CancelScheduledCallbacks();
		m_Settings = m_PendingSettings;
		m_Arenas = m_PendingArenas;
		m_Loadouts = m_PendingLoadouts;
		m_PendingSettings = null;
		m_PendingArenas = null;
		m_PendingLoadouts = null;
		DAFDMSettings.Activate(m_Settings);

		m_Teams = new DAFDMTeams(m_Settings);
		m_LoadoutEngine = new DAFDMLoadoutEngine(m_Settings, m_Loadouts, m_Teams, m_RoundObjects);
		m_SpawnSafety = new DAFDMSpawnSafety(m_Settings, m_Teams);
		m_SpawnProtection = new DAFDMSpawnProtection(m_Settings);
		m_DeathFlow = new DAFDMDeathFlow(m_Settings.corpseCleanupSeconds, m_Settings.deathDropCleanupSeconds);
		m_Warmup = new DAFDMLowPopWarmup(m_Settings);
		m_Warmup.StartTick(this);
		m_ArenaTelemetry = new DAFDMArenaTelemetry(m_Settings);
		ApplyWeaponFireModeSetting();
		CancelVoteIfDisabled();
		Print("DAFDeathmatch: pending config activated for new round");
	}

	void SendScore(PlayerBase source)
	{
		PlayerIdentity identity = source.GetIdentity();
		if (IsTeamRound())
		{
			string team = m_Teams.GetTeam(identity, m_CurrentGameMode);
			DAFDMChat.MessagePlayer(source, string.Format("Score: %1 K / %2 D / %3 A | Team: %4 %5", m_Scoreboard.GetKills(identity), m_Scoreboard.GetDeaths(identity), m_Scoreboard.Ensure(identity).assists, team, m_Scoreboard.GetTeamScore(team)));
			SendRank(source);
			return;
		}

		DAFDMChat.MessagePlayer(source, string.Format("Score: %1 K / %2 D", m_Scoreboard.GetKills(identity), m_Scoreboard.GetDeaths(identity)));
		SendRank(source);
	}

	void SendRank(PlayerBase source)
	{
		if (!source || !source.GetIdentity())
			return;

		PlayerIdentity identity = source.GetIdentity();
		DAFDMChat.MessagePlayer(source, string.Format("Season: %1 pts | Rank #%2 of %3", m_Season.GetPoints(identity), m_Season.GetRank(identity), m_Season.GetPlayerCount()));
	}

	void SendHelp(PlayerBase source)
	{
		string leader = m_Settings.commandCharacter;
		DAFDMChat.MessagePlayer(source, "Available commands:");
		if (m_Settings.enableDuels)
			DAFDMChat.MessagePlayer(source, leader + "duel for 1v1, " + leader + "duel queue for Winner Stays (3+), " + leader + "duel leave to withdraw");
		DAFDMChat.MessagePlayer(source, leader + "help, " + leader + "players, " + leader + "timeleft");
		DAFDMChat.MessagePlayer(source, leader + "score, " + leader + "rank, " + leader + "status, " + leader + "teams, " + leader + "inspect, " + leader + "autorespawn, " + leader + "respawn");
		DAFDMChat.MessagePlayer(source, leader + "strafing on|off|status (solo warmup)");
		DAFDMChat.MessagePlayer(source, leader + "endvote, " + leader + "arenavote <arena>, " + leader + "roundvote <type>, " + leader + "eventvote <type>, " + leader + "vote 1|2");
		DAFDMChat.MessagePlayer(source, leader + "version, " + leader + "endround, " + leader + "forceround <type>");
		DAFDMChat.MessagePlayer(source, leader + "forcearena <arena>, " + leader + "forcenext <type> [arena], " + leader + "forcetdm <type> [arena], " + leader + "spawnreport, " + leader + "reloadconfig (admins)");
		DAFDMChat.MessagePlayer(source, leader + "shuffleteams (admins)");
		DAFDMChat.MessagePlayer(source, leader + "discordtest killfeed|events|season (admins)");
		DAFDMChat.MessagePlayer(source, leader + "spawncycle [next|prev|reset], " + leader + "spawndummy [1-9] [protected], " + leader + "cleardummies, " + leader + "testdrop [weapon] [bonus] (admin tests)");
	}

	bool RequireAdmin(PlayerBase source)
	{
		if (source && m_Settings.IsAdmin(source.GetIdentity()))
			return true;

		DAFDMChat.MessagePlayer(source, "Admin command");
		return false;
	}

	bool CanUseRespawnCommand(PlayerBase source)
	{
		if (m_Duel.active)
		{
			DAFDMChat.MessagePlayer(source, "Duel respawns happen between points");
			return false;
		}
		if (!source)
			return false;

		if (m_Settings.IsAdmin(source.GetIdentity()))
			return true;

		if (m_Settings.enablePlayerRespawnCommand)
			return true;

		DAFDMChat.MessagePlayer(source, "Respawn command is admin only");
		return false;
	}

	void RespawnFromCommand(PlayerBase source)
	{
		if (!source || !source.GetIdentity())
			return;

		if (source.IsAlive())
		{
			if (!m_Settings.IsAdmin(source.GetIdentity()))
			{
				DAFDMChat.MessagePlayer(source, "Respawn command is only available after death");
				return;
			}

			RespawnPlayer(source);
		}
		else
		{
			RespawnIdentity(source.GetIdentity(), source);
		}

		DAFDMChat.MessagePlayer(source, "Respawned");
	}

	bool RequireAdminTestCommand(PlayerBase source)
	{
		if (!RequireAdmin(source))
			return false;

		if (m_Settings.enableAdminTestCommands)
			return true;

		DAFDMChat.MessagePlayer(source, "Admin test commands are disabled");
		return false;
	}

	void ToggleAutoRespawn(PlayerBase source)
	{
		PlayerIdentity identity = source.GetIdentity();
		if (!identity)
			return;

		bool enabled = !ShouldAutoRespawn(identity);
		m_AutoRespawnPreferences.Set(identity.GetId(), enabled);
		SendClientStateTo(identity);

		if (enabled)
			DAFDMChat.MessagePlayer(source, "Auto-respawn enabled");
		else
			DAFDMChat.MessagePlayer(source, "Auto-respawn disabled");
	}

	void DiscordTest(PlayerBase source, string args)
	{
		string endpoint = args;
		endpoint.ToLower();
		if (endpoint == "")
		{
			DAFDMChat.MessagePlayer(source, "Usage: @discordtest killfeed|events|season");
			return;
		}

		bool killfeed = endpoint == "killfeed";
		bool events = endpoint == "events";
		bool season = endpoint == "season";
		if (!killfeed && !events && !season)
		{
			DAFDMChat.MessagePlayer(source, "Unknown endpoint: " + args);
			return;
		}

		bool enabled;
		if (killfeed)
			enabled = m_Settings.enableDiscordKillfeed;
		else if (events)
			enabled = m_Settings.enableDiscordServerEvents;
		else
			enabled = m_Settings.enableDiscordSeasonSummary;
		if (!enabled)
		{
			DAFDMChat.MessagePlayer(source, "Discord " + endpoint + " endpoint is disabled");
			return;
		}

		if (killfeed)
		{
			if (!m_Discord.WebhookReady(m_Settings.discordKillfeedWebhookUrl))
			{
				DAFDMChat.MessagePlayer(source, "Discord killfeed endpoint is enabled but the webhook URL is missing or invalid");
				return;
			}
		}
		else if (events)
		{
			if (!m_Discord.WebhookReady(m_Settings.discordServerEventsWebhookUrl))
			{
				DAFDMChat.MessagePlayer(source, "Discord events endpoint is enabled but the webhook URL is missing or invalid");
				return;
			}
		}
		else
		{
			if (!m_Discord.WebhookReady(m_Settings.discordSeasonSummaryWebhookUrl))
			{
				DAFDMChat.MessagePlayer(source, "Discord season endpoint is enabled but the webhook URL is missing or invalid");
				return;
			}
		}

		m_Discord.TestEndpoint(m_Settings, endpoint);
		DAFDMChat.MessagePlayer(source, "Discord " + endpoint + " test posted");
	}

	void SendStatus(PlayerBase source)
	{
		if (m_Duel.active)
		{
			DAFDMChat.MessagePlayer(source, "Duel in " + m_CurrentArena.GetName() + " | " + GetDuelStatus());
			return;
		}
		string roundName = GetRoundDisplayName();
		string arenaName = "none";
		if (m_CurrentArena)
			arenaName = m_CurrentArena.GetName();

		string warmup = "";
		if (m_Warmup.IsActive())
			warmup = " | Warmup Mode";

		if (IsTeamRound())
			DAFDMChat.MessagePlayer(source, string.Format("Round: %1 | Mode: TDM | Arena: %2 | Time: %3 | Players: %4%5", roundName, arenaName, DAFDMRoundTimer.GetRemainingText(), GetPlayerCount(), warmup));
		else
			DAFDMChat.MessagePlayer(source, string.Format("Round: %1 | Mode: FFA | Arena: %2 | Time: %3 | Players: %4%5", roundName, arenaName, DAFDMRoundTimer.GetRemainingText(), GetPlayerCount(), warmup));
	}

	void SendTeams(PlayerBase source)
	{
		if (!IsTeamRound())
		{
			DAFDMChat.MessagePlayer(source, "Teams inactive: current round is FFA");
			return;
		}

		string sourceTeam = m_Teams.GetTeam(source.GetIdentity(), m_CurrentGameMode);
		DAFDMChat.MessagePlayer(source, "Your team: " + sourceTeam);
		foreach (string team: m_Settings.teamNames)
		{
			if (team == "")
				continue;

			team.ToLower();
			DAFDMChat.MessagePlayer(source, string.Format("Team %1: players=%2 score=%3", team, m_Teams.CountAssigned(team), m_Scoreboard.GetTeamScore(team)));
		}
	}

	void SendInspect(PlayerBase source)
	{
		string arenaName = "none";
		if (m_CurrentArena)
			arenaName = m_CurrentArena.GetName();

		string playerId = "";
		if (source && source.GetIdentity())
			playerId = source.GetIdentity().GetId();

		string loadoutName = "none";
		if (playerId != "")
			loadoutName = m_LoadoutEngine.GetLastLoadoutName(playerId);

		string handsType = "none";
		if (source)
		{
			EntityAI inHands = source.GetHumanInventory().GetEntityInHands();
			if (inHands)
				handsType = inHands.GetType();
		}

		string mode = "ffa";
		string team = "";
		if (IsTeamRound())
		{
			mode = "tdm";
			team = m_Teams.GetTeam(source.GetIdentity(), m_CurrentGameMode);
		}

		DAFDMChat.MessagePlayer(source, string.Format("Inspect: round=%1 mode=%2 team=%3 arena=%4 pool=%5 loadout=%6 hands=%7", GetRoundDisplayName(), mode, team, arenaName, GetRoundLoadoutPool(), loadoutName, handsType));
		DAFDMChat.MessagePlayer(source, string.Format("Inspect: seasonPoints=%1 seasonRank=%2 seasonPlayers=%3", m_Season.GetPoints(source.GetIdentity()), m_Season.GetRank(source.GetIdentity()), m_Season.GetPlayerCount()));
		DAFDMChat.MessagePlayer(source, string.Format("Inspect: dummies=%1 drops=%2 corpses=%3 dropTtl=%4s corpseTtl=%5s", GetActiveTestDummyCount(), m_DeathFlow.GetActiveDeathDropCount(), m_DeathFlow.GetPendingCorpseCleanupCount(), m_Settings.deathDropCleanupSeconds, m_Settings.corpseCleanupSeconds));
		DAFDMChat.MessagePlayer(source, string.Format("Inspect: spawnSafety=%1 minPlayer=%2m minEnemy=%3m view=%4m angle=%5deg", m_Settings.enableSpawnSafety, m_Settings.spawnSafetyMinPlayerDistance, m_Settings.spawnSafetyMinEnemyDistance, m_Settings.spawnSafetyEnemyViewDistance, m_Settings.spawnSafetyEnemyViewAngleDegrees));
		DAFDMChat.MessagePlayer(source, string.Format("Inspect: warmup=%1 pending=%2 targets=%3 targetMode=%4 threshold=%5 delay=%6s", m_Warmup.IsActive(), m_Warmup.IsPending(), m_Warmup.GetActiveInfectedCount(), m_Warmup.GetTargetModeString(), m_Settings.warmupPlayerThreshold, m_Settings.warmupActivateDelaySeconds));
		DAFDMChat.MessagePlayer(source, "Inspect: " + m_Votes.GetActiveSummary());
	}

	void SetWarmupStrafing(PlayerBase source, string args)
	{
		args.TrimInPlace();
		args.ToLower();

		if (args == "" || args == "status")
		{
			DAFDMChat.MessagePlayer(source, "Warmup strafing targets: " + m_Warmup.GetTargetModeString());
			return;
		}

		if (args != "on" && args != "off")
		{
			DAFDMChat.MessagePlayer(source, "Usage: @strafing on|off|status");
			return;
		}

		if (!m_Settings.enableLowPopWarmup)
		{
			DAFDMChat.MessagePlayer(source, "Warmup is disabled");
			return;
		}

		if (GetPlayerCount() != 1)
		{
			DAFDMChat.MessagePlayer(source, "Strafing targets are only available when you are alone");
			return;
		}

		bool enabled = args == "on";
		m_Warmup.SetStrafingEnabled(enabled, m_CurrentArena, GetWarmupIgnorePlayerIds());
		EvaluateWarmupState("strafing command");

		if (enabled)
			DAFDMChat.MessagePlayer(source, "Warmup strafing targets enabled");
		else
			DAFDMChat.MessagePlayer(source, "Warmup strafing targets disabled");
	}

	private void OpenMapBallot()
	{
		int playerCount = GetPlayerCount();
		if (m_PendingSettings || !m_Settings.enableVoting || !m_Settings.enableArenaVote || playerCount < m_Settings.voteMinimumPlayers || m_ForcedArenaName != "")
			return;
		if ((!m_Duel.active && m_Duel.WantsToStart(m_Settings.autoStartDuels)) || (m_QueuedSet && !m_Duel.leaveAfterPoint && m_Queue.players.Count() >= 3))
			return;

		DAFDMRoundTypeConfig nextType = GetRoundTypeByName(m_ForcedRoundTypeName);
		if (!nextType)
			nextType = RollNextRoundType();
		if (!nextType)
			return;
		TStringArray eligible = new TStringArray();
		foreach (DAFDMArena arena: m_Arenas.GetAll())
		{
			if (!m_Arenas.IsArenaEligibleForRound(m_Settings, nextType, arena, playerCount))
				continue;
			if ((!nextType.arenaNames || nextType.arenaNames.Count() == 0) && m_Settings.arenaRotation.Count() > 0 && m_Settings.arenaRotation.Find(arena.GetName()) < 0)
				continue;
			if (eligible.Find(arena.GetName()) < 0)
				eligible.Insert(arena.GetName());
		}
		if (eligible.Count() < 2)
			return;
		m_BallotRoundType = nextType.name;
		m_Ballot.Open(eligible);
		BroadcastMapBallot();
	}

	private void CancelMapBallot()
	{
		m_BallotRoundType = "";
		m_BallotWinner = "";
		if (m_Ballot.arenas.Count() > 0)
		{
			m_Ballot.Reset();
			BroadcastMapBallot();
		}
	}

	private void BroadcastMapBallot()
	{
		array<PlayerIdentity> roster = new array<PlayerIdentity>();
		GetGame().GetPlayerIndentities(roster);
		foreach (PlayerIdentity identity: roster)
			DAFRPC.SendMapBallot(identity, m_Ballot);
	}

	private void OnMapVoteRPC(PlayerIdentity sender, Object target, int rpcType, ParamsReadContext ctx)
	{
		if (rpcType != DAFRPC.RPC_MAP_PICK || target || !sender || !m_RoundEnding || m_ForcedArenaName != "" || m_Ballot.arenas.Count() == 0)
			return;
		Param2<int, int> pick;
		if (ctx.Read(pick) && m_Ballot.RecordPick(sender.GetId(), pick.param1, pick.param2))
			BroadcastMapBallot();
	}

	void StartEndRoundVote(PlayerBase source)
	{
		if (!m_Settings.enableEndRoundVote)
		{
			DAFDMChat.MessagePlayer(source, "End-round voting is disabled");
			return;
		}

		StartVote(source, "endround", "", "end current round");
	}

	void StartArenaVote(PlayerBase source, string arenaName)
	{
		arenaName.TrimInPlace();
		if (!m_Settings.enableArenaVote)
		{
			DAFDMChat.MessagePlayer(source, "Arena voting is disabled");
			return;
		}

		if (arenaName == "")
		{
			DAFDMChat.MessagePlayer(source, "Usage: @arenavote <arena>");
			return;
		}

		DAFDMArena arena = m_Arenas.GetByName(arenaName);
		if (!arena)
		{
			DAFDMChat.MessagePlayer(source, "Unknown arena: " + arenaName);
			return;
		}

		if (m_Arenas.IsExcluded(m_Settings, arena.GetName()))
		{
			DAFDMChat.MessagePlayer(source, "Arena is excluded from active rotation: " + arena.GetName());
			return;
		}

		if (!arena.FitsPlayerCount(GetPlayerCount()))
		{
			DAFDMChat.MessagePlayer(source, "Arena does not fit the current player count: " + arena.GetName());
			return;
		}

		StartVote(source, "arena", arena.GetName(), "next arena: " + arena.GetName());
	}

	void StartRoundTypeVote(PlayerBase source, string roundTypeName)
	{
		roundTypeName.TrimInPlace();
		if (!m_Settings.enableRoundTypeVote)
		{
			DAFDMChat.MessagePlayer(source, "Round-type voting is disabled");
			return;
		}

		if (roundTypeName == "")
		{
			DAFDMChat.MessagePlayer(source, "Usage: @roundvote <round type>");
			return;
		}

		roundTypeName.ToLower();
		DAFDMRoundTypeConfig roundType = GetRoundTypeByName(roundTypeName);
		if (!roundType)
		{
			DAFDMChat.MessagePlayer(source, "Unknown round type: " + roundTypeName);
			return;
		}

		StartVote(source, "roundtype", roundType.name, "next round type: " + GetRoundTypeDisplayName(roundType));
	}

	void StartVote(PlayerBase source, string voteType, string target, string label)
	{
		if (!m_Settings.enableVoting)
		{
			DAFDMChat.MessagePlayer(source, "Voting is disabled");
			return;
		}

		if (!m_RoundActive || m_RoundEnding)
		{
			DAFDMChat.MessagePlayer(source, "Voting is unavailable between rounds");
			return;
		}

		if (GetPlayerCount() < m_Settings.voteMinimumPlayers)
		{
			DAFDMChat.MessagePlayer(source, string.Format("Voting requires at least %1 players", m_Settings.voteMinimumPlayers));
			return;
		}

		if (m_Votes.HasActiveVote())
		{
			DAFDMChat.MessagePlayer(source, m_Votes.GetActiveSummary());
			return;
		}

		PlayerIdentity identity = source.GetIdentity();
		if (!m_Votes.StartVote(identity, voteType, target, label, m_Settings.voteDurationSeconds))
		{
			DAFDMChat.MessagePlayer(source, "Could not start vote");
			return;
		}

		DAFDMChat.Announce(string.Format("%1 started a vote: %2. Use @vote 1 for yes or @vote 2 for no. Ends in %3s.", identity.GetName(), label, m_Settings.voteDurationSeconds));
	}

	void CastVote(PlayerBase source, string args)
	{
		args.TrimInPlace();
		if (args != "1" && args != "2")
		{
			DAFDMChat.MessagePlayer(source, "Usage: @vote 1 for yes, @vote 2 for no");
			return;
		}

		bool yes = args == "1";
		bool passed;
		string voteType;
		string target;
		string label;
		string message;
		bool finished = m_Votes.CastVote(source.GetIdentity(), yes, GetPlayerCount(), passed, voteType, target, label, message);

		if (finished)
		{
			if (message != "")
				DAFDMChat.Announce(message);

			ApplyVoteResult(passed, voteType, target, label);
		}
		else if (message != "")
		{
			if (message.IndexOf("Vote tally:") == 0)
				DAFDMChat.Announce(message);
			else
				DAFDMChat.MessagePlayer(source, message);
		}
	}

	void StartVoteTick()
	{
		if (m_VoteTickStarted)
			return;

		m_VoteTickStarted = true;
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.VoteTick, 1000, true);
	}

	void StartSeasonSummaryTick()
	{
		if (m_SeasonSummaryTickStarted)
			return;

		m_SeasonSummaryTickStarted = true;
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.SeasonSummaryTick, 3600000, true);
	}

	void SeasonSummaryTick()
	{
		m_Season.MaybePostWeeklySummary(m_Settings, m_Discord);
	}

	void VoteTick()
	{
		if (!m_Settings.enableVoting)
		{
			CancelVoteIfDisabled();
			return;
		}

		bool passed;
		string voteType;
		string target;
		string label;
		string message;
		bool finished = m_Votes.CheckExpiredOrMajority(GetPlayerCount(), passed, voteType, target, label, message);
		if (!finished)
			return;

		if (message != "")
			DAFDMChat.Announce(message);

		ApplyVoteResult(passed, voteType, target, label);
	}

	void CancelVoteIfDisabled()
	{
		if (m_Settings.enableVoting)
			return;

		string message;
		m_Votes.Cancel(message);
		if (message != "")
			DAFDMChat.Announce(message);
	}

	void ApplyVoteResult(bool passed, string voteType, string target, string label)
	{
		if (!passed)
			return;

		if (voteType == "endround")
		{
			DAFDMChat.Announce("Vote result applied: ending current round");
			EndRound();
			return;
		}

		if (voteType == "arena")
		{
			m_ForcedArenaName = target;
			m_ForcedArenaRequiresEligibility = true;
			DAFDMChat.Announce("Vote result applied: next arena will be " + target);
			return;
		}

		if (voteType == "roundtype")
		{
			m_ForcedRoundTypeName = target;
			m_ForcedGameMode = "";
			DAFDMChat.Announce("Vote result applied: next round type will be " + target);
		}
	}

	void SendSpawnReport(PlayerBase source)
	{
		EnsureRoundReady();

		if (!source || !m_CurrentArena)
		{
			DAFDMChat.MessagePlayer(source, "SpawnReport: no active arena");
			return;
		}

		DAFDMSpawnCandidate candidate = PickSpawnCandidate(source.GetIdentity(), source, false);
		if (!candidate)
		{
			DAFDMChat.MessagePlayer(source, "SpawnReport: no spawn candidate available");
			return;
		}

		string mode = "ffa";
		string team = "";
		if (IsTeamRound())
		{
			mode = "tdm";
			team = m_Teams.GetTeam(source.GetIdentity(), m_CurrentGameMode);
		}

		DAFDMChat.MessagePlayer(source, string.Format("SpawnReport: arena=%1 mode=%2 team=%3 source=%4 chosen=%5/%6 safe=%7 fallback=%8", m_CurrentArena.GetName(), mode, team, candidate.source, candidate.index, candidate.totalSpawns, !candidate.rejected, candidate.fallback));
		DAFDMChat.MessagePlayer(source, string.Format("SpawnReport: score=%1 pos=%2", candidate.score, candidate.position));
		DAFDMChat.MessagePlayer(source, string.Format("SpawnReport: reason=%1 players=%2 enemies=%3 friends=%4 closePlayers=%5 closeEnemies=%6 viewThreats=%7", candidate.reason, candidate.playerCount, candidate.enemyCount, candidate.friendlyCount, candidate.closePlayerCount, candidate.closeEnemyCount, candidate.viewThreatCount));
		DAFDMChat.MessagePlayer(source, string.Format("SpawnReport: nearestPlayer=%1m %2 nearestEnemy=%3m %4 thresholds player=%5m enemy=%6m view=%7m/%8deg", candidate.nearestPlayerDistance, candidate.nearestPlayerName, candidate.nearestEnemyDistance, candidate.nearestEnemyName, m_Settings.spawnSafetyMinPlayerDistance, m_Settings.spawnSafetyMinEnemyDistance, m_Settings.spawnSafetyEnemyViewDistance, m_Settings.spawnSafetyEnemyViewAngleDegrees));
	}

	private void PrepareAdminRoundOverride()
	{
		CancelMapBallot();
		if (m_Queue.players.Count() >= 3)
			m_Queue.players.Clear();
	}

	void ForceRound(PlayerBase source, string roundTypeName)
	{
		roundTypeName.TrimInPlace();
		roundTypeName.ToLower();
		DAFDMRoundTypeConfig roundType = GetRoundTypeByName(roundTypeName);
		if (!roundType)
		{
			DAFDMChat.MessagePlayer(source, "Unknown round type: " + roundTypeName);
			return;
		}

		PrepareAdminRoundOverride();
		m_ForcedRoundTypeName = roundType.name;
		DAFDMChat.Announce("Admin forced next round: " + GetRoundTypeDisplayName(roundType));

		if (m_RoundActive)
			EndRound();
		else
			StartRound();
	}

	void ForceArena(PlayerBase source, string arenaName)
	{
		arenaName.TrimInPlace();
		DAFDMArena arena = m_Arenas.GetByName(arenaName);
		if (!arena)
		{
			DAFDMChat.MessagePlayer(source, "Unknown arena: " + arenaName);
			return;
		}

		PrepareAdminRoundOverride();
		m_ForcedArenaName = arena.GetName();
		m_ForcedArenaRequiresEligibility = false;
		DAFDMChat.Announce("Admin forced next arena: " + arena.GetName());

		if (m_RoundActive)
			EndRound();
		else
			StartRound();
	}

	void ForceNext(PlayerBase source, string args)
	{
		ForceNextWithMode(source, args, "");
	}

	void ForceTeamDeathmatch(PlayerBase source, string args)
	{
		if (args == "")
			args = "normal";

		ForceNextWithMode(source, args, "tdm");
	}

	void ForceNextWithMode(PlayerBase source, string args, string gameMode)
	{
		args.TrimInPlace();
		int space = args.IndexOf(" ");
		string roundTypeName = args;
		string arenaName = "";
		if (space > 0)
		{
			roundTypeName = args.Substring(0, space);
			arenaName = args.Substring(space + 1, args.Length() - space - 1);
			arenaName.TrimInPlace();
		}

		roundTypeName.ToLower();
		DAFDMRoundTypeConfig roundType = GetRoundTypeByName(roundTypeName);
		if (!roundType)
		{
			DAFDMChat.MessagePlayer(source, "Unknown round type: " + roundTypeName);
			return;
		}

		if (arenaName != "")
		{
			DAFDMArena arena = m_Arenas.GetByName(arenaName);
			if (!arena)
			{
				DAFDMChat.MessagePlayer(source, "Unknown arena: " + arenaName);
				return;
			}

			m_ForcedArenaName = arena.GetName();
			m_ForcedArenaRequiresEligibility = false;
		}

		PrepareAdminRoundOverride();
		m_ForcedRoundTypeName = roundType.name;
		m_ForcedGameMode = gameMode;

		string modeText = "";
		if (gameMode != "")
			modeText = " (" + gameMode + ")";

		if (m_ForcedArenaName != "")
			DAFDMChat.Announce("Admin forced next round: " + GetRoundTypeDisplayName(roundType) + modeText + " in " + m_ForcedArenaName);
		else
			DAFDMChat.Announce("Admin forced next round: " + GetRoundTypeDisplayName(roundType) + modeText);

		if (m_RoundActive)
			EndRound();
		else
			StartRound();
	}

	void ShuffleTeams(PlayerBase source)
	{
		if (!IsTeamRound())
		{
			DAFDMChat.MessagePlayer(source, "Cannot shuffle teams during FFA");
			return;
		}

		m_Teams.Reset();
		m_Assists = new DAFDMTeamAssists();
		array<Man> players = new array<Man>();
		GetGame().GetWorld().GetPlayerList(players);
		foreach (Man man: players)
		{
			PlayerBase player = PlayerBase.Cast(man);
			if (player && player.GetIdentity() && player.IsAlive() && !IsTestDummy(player))
				m_Teams.Assign(player.GetIdentity(), m_CurrentGameMode);
		}

		DAFDMChat.Announce("Admin shuffled teams");
		RespawnAllPlayers();
	}

	bool ShouldAutoRespawn(PlayerIdentity identity)
	{
		if (!identity)
			return m_Settings.autoRespawn;

		bool enabled;
		if (m_AutoRespawnPreferences.Find(identity.GetId(), enabled))
			return enabled;

		return m_Settings.autoRespawn;
	}

	PlayerBase FindUniquePlayerByName(string playerName)
	{
		array<Man> players = new array<Man>();
		GetGame().GetPlayers(players);
		PlayerBase match;

		foreach (Man man: players)
		{
			PlayerBase player = PlayerBase.Cast(man);
			if (player && player.GetIdentity() && player.GetIdentity().GetName() == playerName)
			{
				if (match)
					return null;
				match = player;
			}
		}

		return match;
	}

	int GetPlayerCount()
	{
		array<PlayerIdentity> identities = new array<PlayerIdentity>();
		GetGame().GetPlayerIndentities(identities);
		return identities.Count();
	}

	void CycleConfiguredSpawn(PlayerBase source, string direction)
	{
		EnsureRoundReady();
		if (!source || !source.GetIdentity() || !m_CurrentArena)
		{
			DAFDMChat.MessagePlayer(source, "SpawnCycle: no active arena or player identity");
			return;
		}

		array<vector> spawns = m_CurrentArena.GetPlayerSpawns();
		if (!spawns || spawns.Count() == 0)
		{
			DAFDMChat.MessagePlayer(source, "SpawnCycle: this arena has no configured spawns");
			return;
		}

		direction.TrimInPlace();
		direction.ToLower();
		if (direction == "")
			direction = "next";
		if (direction != "next" && direction != "prev" && direction != "previous" && direction != "reset")
		{
			DAFDMChat.MessagePlayer(source, "Usage: " + m_Settings.commandCharacter + "spawncycle [next|prev|reset]");
			return;
		}

		string playerId = source.GetIdentity().GetId();
		string arenaName = m_CurrentArena.GetName();
		string previousArena;
		int index = -1;
		m_SpawnCycleArenas.Find(playerId, previousArena);
		m_SpawnCycleIndexes.Find(playerId, index);
		if (previousArena != arenaName || direction == "reset")
			index = -1;

		if (direction == "prev" || direction == "previous")
		{
			index--;
			if (index < 0)
				index = spawns.Count() - 1;
		}
		else
		{
			index++;
			if (index >= spawns.Count())
				index = 0;
		}

		m_SpawnCycleIndexes.Set(playerId, index);
		m_SpawnCycleArenas.Set(playerId, arenaName);
		vector position = DAFDMArena.PrepareConfiguredSpawn(spawns[index]);
		source.SetPosition(position);
		m_CurrentArena.FaceCenter(source);
		DAFDMChat.MessagePlayer(source, string.Format("SpawnCycle: arena=%1 spawn=%2/%3 pos=%4", arenaName, index + 1, spawns.Count(), position));
	}

	PlayerIdentity FindIdentityById(string playerId)
	{
		if (playerId == "")
			return null;

		array<PlayerIdentity> identities = new array<PlayerIdentity>();
		GetGame().GetPlayerIndentities(identities);
		foreach (PlayerIdentity identity: identities)
		{
			if (identity && identity.GetId() == playerId)
				return identity;
		}

		return null;
	}

	void RespawnAllPlayers()
	{
		array<PlayerIdentity> identities = new array<PlayerIdentity>();
		GetGame().GetPlayerIndentities(identities);

		foreach (PlayerIdentity identity: identities)
		{
			if (!identity)
				continue;

			PlayerBase player = PlayerBase.Cast(identity.GetPlayer());
			if (!player || IsTestDummy(player))
			{
				if (!player)
					RespawnIdentity(identity, null);
				continue;
			}

			if (player.IsAlive())
				RespawnPlayer(player);
			else
				RespawnIdentity(identity, player);
		}
	}

	void RespawnPlayer(PlayerBase player)
	{
		if (!player || !m_CurrentArena)
			return;

		m_Teams.Assign(player.GetIdentity(), m_CurrentGameMode);
		m_Season.ClearDamageForVictim(player.GetIdentity());
		if (player.GetIdentity())
		{
			m_Fights.Forget(player.GetIdentity().GetId());
			m_Assists.Forget(player.GetIdentity().GetId());
		}
		if (m_Duel.active)
			player.DAF_FullHealFromSaline();
		vector position = PickSafeSpawn(player.GetIdentity(), player);
		player.SetPosition(position);
		m_CurrentArena.FaceCenter(player);
		// Let the old inventory leave its slots and movement settle after teleport.
		player.ClearInventory();
		if (m_PendingTeleportLoadouts.Find(player) < 0)
		{
			m_PendingTeleportLoadouts.Insert(player);
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.EquipAfterTeleport, 250, false, player);
		}
		DAFDMSurvivalNormalizer.NormalizePlayer(player);
		DAFDMBrokenLegRepair.RepairPlayer(player);
		m_SpawnProtection.Protect(player);
		m_ArenaTelemetry.RegisterSpawn(player);
		SendClientStateTo(player.GetIdentity());
	}

	private void EquipAfterTeleport(PlayerBase player)
	{
		if (!m_RoundActive || m_RoundEnding || !player || !player.IsAlive() || !player.GetIdentity() || player.GetIdentity().GetPlayer() != player)
		{
			m_PendingTeleportLoadouts.RemoveItem(player);
			return;
		}
		if (player.GetInventory().IsInventoryLocked())
		{
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.EquipAfterTeleport, 500, false, player);
			return;
		}
		m_PendingTeleportLoadouts.RemoveItem(player);
		// Putting the server-issued weapon in hands invokes the same callback as a player's swap.
		bool wasProtected = m_SpawnProtection.IsProtected(player);
		EquipPlayer(player);
		if (wasProtected && !m_SpawnProtection.IsProtected(player))
			m_SpawnProtection.Protect(player);
	}

	void RespawnIdentity(PlayerIdentity identity, PlayerBase oldPlayer)
	{
		if (!identity || !m_CurrentArena || !m_RoundActive || m_RoundEnding)
		{
			if (identity)
			{
				m_PendingRespawns.Remove(identity.GetId());
				m_RespawnAttempts.Remove(identity.GetId());
			}
			return;
		}

		string playerId = identity.GetId();
		PlayerIdentity currentIdentity = FindIdentityById(playerId);
		if (!currentIdentity || currentIdentity != identity)
		{
			m_PendingRespawns.Remove(playerId);
			m_RespawnAttempts.Remove(playerId);
			return;
		}

		PlayerBase pendingPlayer;
		bool hasPendingRespawn = m_PendingRespawns.Find(playerId, pendingPlayer);
		if (hasPendingRespawn && pendingPlayer != oldPlayer)
			return;

		PlayerBase currentPlayer = PlayerBase.Cast(currentIdentity.GetPlayer());
		if (!hasPendingRespawn && currentPlayer != oldPlayer)
			return;

		if (currentPlayer && currentPlayer != oldPlayer)
		{
			m_PendingRespawns.Remove(playerId);
			m_RespawnAttempts.Remove(playerId);
			return;
		}

		if ((currentPlayer && currentPlayer.IsAlive()) || (oldPlayer && oldPlayer.IsAlive()))
			return;

		m_Teams.Assign(currentIdentity, m_CurrentGameMode);
		vector position = PickSafeSpawn(currentIdentity, oldPlayer);
		string characterType = GetGame().CreateRandomPlayer();

		PlayerBase player = PlayerBase.Cast(GetGame().CreatePlayer(currentIdentity, characterType, position, 0, "NONE"));
		if (!player)
		{
			int attempts = 0;
			m_RespawnAttempts.Find(playerId, attempts);
			attempts++;
			m_RespawnAttempts.Set(playerId, attempts);
			PrintFormat("DAFDeathmatch: failed to create respawn player for %1 attempt=%2", identity.GetId(), attempts);
			if (attempts < 3)
				GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.RespawnIdentity, 1000, false, identity, oldPlayer);
			else
			{
				m_PendingRespawns.Remove(playerId);
				m_RespawnAttempts.Remove(playerId);
			}
			return;
		}

		m_PendingRespawns.Remove(playerId);
		m_RespawnAttempts.Remove(playerId);
		GetGame().SelectPlayer(currentIdentity, player);
		player.SetPosition(position);
		m_CurrentArena.FaceCenter(player);
		EquipPlayer(player);
		DAFDMSurvivalNormalizer.NormalizePlayer(player);
		DAFDMBrokenLegRepair.RepairPlayer(player);
		m_SpawnProtection.Protect(player);
		m_ArenaTelemetry.RegisterSpawn(player);
		SendClientStateTo(currentIdentity);
		SendRespawnCursorFix(currentIdentity);
	}

	void SendRespawnCursorFix(PlayerIdentity identity)
	{
		DAFRPC.SendRespawnCursorFix(identity);
	}

	vector GetRandomPlayerSpawnPosition()
	{
		return GetPlayerSpawnPosition(null);
	}

	vector GetPlayerSpawnPosition(PlayerIdentity identity)
	{
		EnsureRoundReady();
		m_Teams.Assign(identity, m_CurrentGameMode);

		if (m_CurrentArena)
			return PickSafeSpawn(identity, null);

		return "0 0 0";
	}

	void StartingEquipSetup(PlayerBase player)
	{
		EquipPlayer(player);
		DAFDMSurvivalNormalizer.NormalizePlayer(player);
		DAFDMBrokenLegRepair.RepairPlayer(player);
		m_SpawnProtection.Protect(player);
		m_ArenaTelemetry.RegisterSpawn(player);
	}

	void EnsureRoundReady()
	{
		if (m_RoundActive && m_CurrentArena)
			return;

		StartRound();
	}

	vector PickSafeSpawn(PlayerIdentity identity, PlayerBase currentPlayer)
	{
		if (m_Duel.active && identity)
		{
			if (m_Duel.Contains(identity.GetId()))
				return m_Duel.SpawnFor(identity.GetId());
			// Keep arrivals away from the live point when another arena is available.
			array<ref DAFDMArena> waitingArenas = m_Arenas.GetAll();
			foreach (DAFDMArena waiting: waitingArenas)
			{
				if (waiting == m_CurrentArena || m_Arenas.IsExcluded(m_Settings, waiting.GetName()))
					continue;
				array<vector> waitingSpawns = waiting.GetPlayerSpawns();
				foreach (vector spot: waitingSpawns)
				{
					if (!m_CurrentArena.ContainsPosition(spot))
						return DAFDMArena.PrepareConfiguredSpawn(spot);
				}
			}
		}
		DAFDMSpawnCandidate candidate = PickSpawnCandidate(identity, currentPlayer, true);
		if (!candidate)
			return "0 0 0";

		return candidate.position;
	}

	DAFDMSpawnCandidate PickSpawnCandidate(PlayerIdentity identity, PlayerBase currentPlayer, bool includeRandom)
	{
		return m_SpawnSafety.Pick(identity, currentPlayer, m_CurrentArena, m_CurrentGameMode, includeRandom, BuildSpawnIgnoreList());
	}

	array<string> BuildSpawnIgnoreList()
	{
		array<string> ignore = new array<string>();
		foreach (PlayerBase dummy: m_TestDummies)
		{
			if (dummy && dummy.GetIdentity())
				ignore.Insert(dummy.GetIdentity().GetId());
		}

		return ignore;
	}

	bool IsTeamRound()
	{
		return DAFDMTeams.IsTeamMode(m_CurrentGameMode);
	}

	void SpawnTestDummies(PlayerBase source, string args)
	{
		if (!m_CurrentArena)
		{
			DAFDMChat.MessagePlayer(source, "No active arena");
			return;
		}

		string normalizedArgs = args;
		normalizedArgs.ToLower();
		bool protectDummies = normalizedArgs.IndexOf("protected") >= 0;
		normalizedArgs.Replace("protected", "");
		if (protectDummies && (!m_Settings.enableSpawnProtection || m_Settings.spawnProtectionSeconds <= 0))
		{
			DAFDMChat.MessagePlayer(source, "Spawn protection is disabled in settings");
			return;
		}

		int count = ParseTestDummyCount(normalizedArgs);
		int spawned = 0;
		for (int i = 0; i < count; i++)
		{
			if (SpawnTestDummy(source, i, protectDummies))
				spawned++;
		}

		string protectionText = "";
		if (protectDummies)
			protectionText = " with spawn protection";
		if (spawned == 1)
			DAFDMChat.MessagePlayer(source, "Spawned test dummy" + protectionText);
		else
			DAFDMChat.MessagePlayer(source, string.Format("Spawned %1 test dummies%2", spawned, protectionText));
	}

	bool IsGunGameRound()
	{
		return m_CurrentGameMode == "gungame" || IsHardcoreGunGameRound();
	}

	bool IsHardcoreGunGameRound()
	{
		return m_CurrentGameMode == "gungame_hardcore";
	}

	int ParseTestDummyCount(string args)
	{
		args.TrimInPlace();
		if (args == "")
			return 1;

		int count = args.ToInt();
		if (count < 1)
			return 1;

		if (count > 9)
			return 9;

		return count;
	}

	bool SpawnTestDummy(PlayerBase source, int index, bool spawnProtected = false)
	{
		vector position = GetTestDummyPosition(source, index);
		PlayerBase dummy = PlayerBase.Cast(GetGame().CreateObject("SurvivorM_Mirek", position, false, true));
		if (!dummy)
		{
			DAFDMChat.MessagePlayer(source, "Failed to spawn test dummy");
			Print("DAFDeathmatch: failed to spawn test dummy");
			return false;
		}

		m_TestDummies.Insert(dummy);
		if (source)
			dummy.SetDirection(vector.Direction(dummy.GetPosition(), source.GetPosition()));
		else
			m_CurrentArena.FaceCenter(dummy);

		EquipPlayer(dummy);
		if (spawnProtected)
			m_SpawnProtection.Protect(dummy);
		return true;
	}

	void SpawnTestDrop(PlayerBase source, string args)
	{
		string weaponType = "Winchester70";
		string bonusType = "Ammo_308Win";
		ParseTestDropArgs(args, weaponType, bonusType);

		vector position = GetTestDropPosition(source);
		EntityAI weapon = EntityAI.Cast(GetGame().CreateObject(weaponType, position, false, true));
		if (!weapon)
		{
			DAFDMChat.MessagePlayer(source, "Failed to spawn test drop: " + weaponType);
			PrintFormat("DAFDeathmatch: failed to spawn test drop %1", weaponType);
			return;
		}

		Weapon_Base weaponBase = Weapon_Base.Cast(weapon);
		if (weaponBase && bonusType != "")
			weaponBase.SpawnAmmo(bonusType, Weapon_Base.SAMF_DEFAULT);

		m_DeathFlow.TrackDeathDrop(weapon, "DAF_TEST_DROP", bonusType);
		DAFDMChat.MessagePlayer(source, string.Format("Spawned test drop: %1 bonus=%2", weapon.GetType(), bonusType));
	}

	void ParseTestDropArgs(string args, out string weaponType, out string bonusType)
	{
		if (args == "")
			return;

		int space = args.IndexOf(" ");
		if (space <= 0)
		{
			weaponType = args;
			bonusType = GuessDeathDropBonusType(weaponType);
			return;
		}

		weaponType = args.Substring(0, space);
		bonusType = args.Substring(space + 1, args.Length() - space - 1);
	}

	string GuessDeathDropBonusType(string weaponType)
	{
		if (weaponType == "M4A1" || weaponType == "M16A2" || weaponType == "Aug" || weaponType == "AugShort" || weaponType == "FAMAS")
			return "Mag_STANAG_30Rnd";

		if (weaponType == "AKM")
			return "Mag_AKM_30Rnd";

		if (weaponType == "AK74" || weaponType == "AKS74U")
			return "Mag_AK74_30Rnd";

		if (weaponType == "Mosin9130" || weaponType == "SVD" || weaponType == "SV98")
			return "Ammo_762x54";

		return "Ammo_308Win";
	}

	vector GetTestDropPosition(PlayerBase source)
	{
		vector position;
		if (source)
			position = source.ModelToWorld("0 0 3");
		else if (m_CurrentArena)
			position = m_CurrentArena.GetRandomPlayerSpawn();
		else
			position = "0 0 0";

		position = DAFDMArena.SnapToGround(position);
		return position + "0 0.1 0";
	}

	vector GetTestDummyPosition(PlayerBase source, int index)
	{
		vector position;
		if (source)
			position = source.ModelToWorld(GetTestDummyOffset(index));
		else
			position = m_CurrentArena.GetRandomPlayerSpawn();

		position = DAFDMArena.SnapToGround(position);
		return position + "0 0.1 0";
	}

	vector GetTestDummyOffset(int index)
	{
		int row = index / 3;
		int col = index % 3;
		float x = (col - 1) * 2.0;
		float z = 12.0 + (row * 2.0);
		return Vector(x, 0, z);
	}

	void EquipPlayer(PlayerBase player)
	{
		if (m_Duel.active && player && player.GetIdentity())
		{
			string id = player.GetIdentity().GetId();
			if (m_Duel.Contains(id))
			{
				m_LoadoutEngine.EquipPlayer(player, "normal", "duel", null, false, m_Duel.kit);
				bool armed = Weapon_Base.Cast(player.GetEntityInHands()) != null;
				if (id == m_Duel.firstId)
					m_Duel.firstEquipped = armed;
				else
					m_Duel.secondEquipped = armed;
			}
			else
				player.ClearInventory();
			return;
		}
		if (IsGunGameRound())
		{
			DAFDMLoadoutWeaponConfig weapon = m_Loadouts.GetGunGameWeapon(GetRoundLoadoutPool(), GetGunGameLevel(player.GetIdentity()));
			if (weapon)
			{
				m_LoadoutEngine.EquipPlayer(player, GetRoundLoadoutPool(), m_CurrentGameMode, weapon, true);
				return;
			}
			Print("DAFDeathmatch: Gun Game ladder is missing; using the pool's standard loadout");
		}
		m_LoadoutEngine.EquipPlayer(player, GetRoundLoadoutPool(), m_CurrentGameMode);
	}

	DAFDMRoundTypeConfig PickRoundType()
	{
		if (m_ForcedRoundTypeName != "")
		{
			DAFDMRoundTypeConfig forced = GetRoundTypeByName(m_ForcedRoundTypeName);
			m_ForcedRoundTypeName = "";
			if (forced)
			{
				m_LastRoundTypeName = forced.name;
				return forced;
			}
		}

		DAFDMRoundTypeConfig picked = GetRoundTypeByName(m_BallotRoundType);
		if (!picked || picked.weight <= 0 || !m_Arenas.HasArenaForPlayerCount(m_Settings, picked, GetPlayerCount()))
			picked = RollNextRoundType();
		if (picked)
			m_LastRoundTypeName = picked.name;
		return picked;
	}

	private DAFDMRoundTypeConfig RollNextRoundType()
	{
		array<ref DAFDMRoundTypeConfig> pool = m_Settings.roundTypes;
		if (m_ForcedArenaName == "" || m_ForcedArenaRequiresEligibility)
			pool = GetPlayableRoundTypes(GetPlayerCount());
		DAFDMRoundTypeConfig picked = PickWeightedRoundType(pool);
		if (picked && picked.name == m_LastRoundTypeName && pool.Count() > 1)
			picked = PickWeightedRoundType(pool);
		return picked;
	}

	string PickGameMode(DAFDMRoundTypeConfig roundType)
	{
		if (m_ForcedGameMode != "")
		{
			string forcedMode = m_ForcedGameMode;
			forcedMode.ToLower();
			m_ForcedGameMode = "";
			return forcedMode;
		}

		if (!roundType || roundType.gameMode == "")
			return "ffa";

		string mode = roundType.gameMode;
		mode.ToLower();
		if (mode == "tdm" || mode == "gungame" || mode == "gungame_hardcore")
			return mode;

		return "ffa";
	}

	DAFDMArena PickForcedArena()
	{
		if (m_ForcedArenaName == "")
			return null;

		string requestedArenaName = m_ForcedArenaName;
		bool requiresEligibility = m_ForcedArenaRequiresEligibility;
		DAFDMArena arena = m_Arenas.GetByName(requestedArenaName);
		m_ForcedArenaName = "";
		m_ForcedArenaRequiresEligibility = false;
		if (!arena)
		{
			if (requiresEligibility)
				DAFDMChat.Announce("Voted arena is no longer available; selecting another arena");
			return null;
		}

		if (requiresEligibility && !m_Arenas.IsArenaEligibleForRound(m_Settings, m_CurrentRoundType, arena, GetPlayerCount()))
		{
			DAFDMChat.Announce("Voted arena " + arena.GetName() + " is not eligible for this round; selecting another arena");
			PrintFormat("DAFDeathmatch: rejected voted arena=%1 roundType=%2 players=%3", arena.GetName(), GetRoundDisplayName(), GetPlayerCount());
			return null;
		}

		return arena;
	}

	private array<ref DAFDMRoundTypeConfig> GetPlayableRoundTypes(int playerCount)
	{
		array<ref DAFDMRoundTypeConfig> pool = {};
		foreach (DAFDMRoundTypeConfig roundType: m_Settings.roundTypes)
		{
			if (roundType && roundType.weight > 0 && m_Arenas.HasArenaForPlayerCount(m_Settings, roundType, playerCount))
				pool.Insert(roundType);
		}
		return pool;
	}

	DAFDMRoundTypeConfig PickWeightedRoundType(array<ref DAFDMRoundTypeConfig> pool = null)
	{
		if (!pool)
			pool = m_Settings.roundTypes;
		int total = 0;
		foreach (DAFDMRoundTypeConfig roundType: pool)
		{
			if (roundType && roundType.weight > 0)
				total += roundType.weight;
		}
		if (total <= 0)
			return null;

		int roll = Math.RandomInt(0, total);
		int cursor = 0;
		foreach (DAFDMRoundTypeConfig candidate: pool)
		{
			if (!candidate || candidate.weight <= 0)
				continue;

			cursor += candidate.weight;
			if (roll < cursor)
				return candidate;
		}

		return null;
	}

	DAFDMRoundTypeConfig GetRoundTypeByName(string name)
	{
		name.ToLower();
		foreach (DAFDMRoundTypeConfig roundType: m_Settings.roundTypes)
		{
			if (!roundType)
				continue;

			string candidate = roundType.name;
			candidate.ToLower();
			if (candidate == name)
				return roundType;
		}

		return null;
	}

	string GetRoundTypeDisplayName(DAFDMRoundTypeConfig roundType)
	{
		if (!roundType)
			return "Normal";

		if (roundType.displayName != "")
			return roundType.displayName;

		return roundType.name;
	}

	string GetRoundDisplayName()
	{
		if (!m_CurrentRoundType)
			return "Normal";

		if (m_CurrentRoundType.displayName != "")
			return m_CurrentRoundType.displayName;

		return m_CurrentRoundType.name;
	}

	int GetRoundScoreLimit()
	{
		if (IsGunGameRound())
			return m_Loadouts.GetGunGameWeaponCount(GetRoundLoadoutPool());

		if (m_CurrentRoundType && m_CurrentRoundType.scoreLimit > 0)
			return m_CurrentRoundType.scoreLimit;

		if (IsTeamRound())
			return m_Settings.tdmScoreLimit;

		return m_Settings.ffaScoreLimit;
	}

	string BuildRoundHudLabel()
	{
		if (m_RoundEnding && m_PostMatchLabel != "")
			return m_PostMatchLabel;
		if (m_Duel.active)
			return string.Format("Duel | %1 - %2 | First to 5", m_Duel.firstScore, m_Duel.secondScore);

		string prefix = GetRoundDisplayName();
		if (m_OvertimeActive)
			prefix = "SUDDEN DEATH | " + prefix;

		int limit = GetRoundScoreLimit();
		if (IsGunGameRound())
		{
			DAFDMScore gunGameLeader = GetLeadingGunGamePlayer();
			if (gunGameLeader)
			{
				int level = 0;
				m_GunGameLevels.Find(gunGameLeader.id, level);
				if (level == limit - 1)
					return prefix + " | FINAL WEAPON: " + gunGameLeader.name;
				return prefix + " | " + gunGameLeader.name + " tier " + (level + 1).ToString() + "/" + limit.ToString();
			}
			return prefix + " | " + limit.ToString() + " weapon ladder";
		}
		if (IsTeamRound())
		{
			string scores = "";
			foreach (string team: m_Settings.teamNames)
			{
				if (team == "")
					continue;

				if (scores != "")
					scores += " - ";
				scores += team + " " + m_Scoreboard.GetTeamScore(team).ToString() + "/" + limit.ToString();
			}

			if (scores != "")
				return prefix + " | " + scores;
			return prefix;
		}

		DAFDMScore leader = GetLeadingPlayer();
		if (leader && leader.kills > 0)
			return prefix + " | " + leader.name + " " + leader.kills.ToString() + "/" + limit.ToString();

		return prefix + " | First to " + limit.ToString();
	}

	string BuildRoundHudLabelFor(PlayerIdentity identity)
	{
		string label = BuildRoundHudLabel();
		if (m_QueuedSet && m_Duel.active && !m_RoundEnding && identity)
		{
			int position = m_Queue.players.Find(identity.GetId());
			if (position == 2)
				return "Winner Stays | " + m_Duel.ScoreLabel() + " | You're next";
			if (position > 2)
				return string.Format("Winner Stays | %1 | Queue position %2", m_Duel.ScoreLabel(), position - 1);
		}
		if (m_Duel.active && !m_RoundEnding && identity && m_Duel.Contains(identity.GetId()))
		{
			string mode = "Duel";
			if (m_QueuedSet)
				mode = "Winner Stays";
			if (identity.GetId() == m_Duel.firstId)
				return string.Format("%1 | You %2 - %3 | First to 5", mode, m_Duel.firstScore, m_Duel.secondScore);
			return string.Format("%1 | You %2 - %3 | First to 5", mode, m_Duel.secondScore, m_Duel.firstScore);
		}
		if (!IsGunGameRound() || !identity)
			return label;

		int level = GetGunGameLevel(identity);
		int weaponCount = m_Loadouts.GetGunGameWeaponCount(GetRoundLoadoutPool());
		DAFDMLoadoutWeaponConfig currentWeapon = m_Loadouts.GetGunGameWeapon(GetRoundLoadoutPool(), level);
		if (!currentWeapon || weaponCount <= 0)
			return label;

		string progress = "YOU " + (level + 1).ToString() + "/" + weaponCount.ToString() + " " + currentWeapon.type;
		DAFDMLoadoutWeaponConfig nextWeapon = m_Loadouts.GetGunGameWeapon(GetRoundLoadoutPool(), level + 1);
		if (nextWeapon)
			progress += " -> " + nextWeapon.type;
		else
			progress += " -> WIN";

		return label + " | " + progress;
	}

	void CheckForScoreWinner()
	{
		if (!m_RoundActive || m_RoundEnding)
			return;

		if (m_OvertimeActive)
		{
			if (HasUniqueLeader())
				FinishRound(BuildCurrentResultLabel(), "sudden-death kill");
			return;
		}

		if (IsGunGameRound())
			return;

		int limit = GetRoundScoreLimit();
		if (IsTeamRound())
		{
			foreach (string team: m_Settings.teamNames)
			{
				if (team != "" && m_Scoreboard.GetTeamScore(team) >= limit)
				{
					FinishRound(BuildCurrentResultLabel(), "team score limit");
					return;
				}
			}
			return;
		}

		DAFDMScore leader = GetLeadingPlayer();
		if (leader && leader.kills >= limit)
			FinishRound(BuildCurrentResultLabel(), "player score limit");
	}

	bool HasUniqueLeader()
	{
		if (IsGunGameRound())
		{
			array<ref DAFDMScore> gunGameScores = m_Scoreboard.GetSortedScoresSnapshot();
			int gunGameBestLevel = 0;
			int gunGameBestCount = 0;
			foreach (DAFDMScore gunGameScore: gunGameScores)
			{
				int playerLevel = 0;
				if (gunGameScore)
					m_GunGameLevels.Find(gunGameScore.id, playerLevel);

				if (playerLevel > gunGameBestLevel)
				{
					gunGameBestLevel = playerLevel;
					gunGameBestCount = 1;
				}
				else if (playerLevel == gunGameBestLevel && playerLevel > 0)
				{
					gunGameBestCount++;
				}
			}
			return gunGameBestLevel > 0 && gunGameBestCount == 1;
		}

		if (IsTeamRound())
		{
			int bestScore = -1;
			int bestCount = 0;
			foreach (string team: m_Settings.teamNames)
			{
				if (team == "")
					continue;

				int score = m_Scoreboard.GetTeamScore(team);
				if (score > bestScore)
				{
					bestScore = score;
					bestCount = 1;
				}
				else if (score == bestScore)
				{
					bestCount++;
				}
			}
			return bestScore > 0 && bestCount == 1;
		}

		array<ref DAFDMScore> scores = m_Scoreboard.GetSortedScoresSnapshot();
		if (!scores || scores.Count() == 0 || scores[0].kills <= 0)
			return false;

		return scores.Count() == 1 || scores[0].kills > scores[1].kills;
	}

	DAFDMScore GetLeadingPlayer()
	{
		array<ref DAFDMScore> scores = m_Scoreboard.GetSortedScoresSnapshot();
		if (!scores || scores.Count() == 0)
			return null;

		return scores[0];
	}

	DAFDMScore GetLeadingGunGamePlayer()
	{
		array<ref DAFDMScore> scores = m_Scoreboard.GetSortedScoresSnapshot();
		DAFDMScore leader;
		int bestLevel = -1;
		foreach (DAFDMScore score: scores)
		{
			if (!score)
				continue;

			int level = 0;
			m_GunGameLevels.Find(score.id, level);
			if (level > bestLevel)
			{
				leader = score;
				bestLevel = level;
			}
		}
		return leader;
	}

	string BuildCurrentResultLabel()
	{
		if (m_Duel.active)
			return "Duel ended | " + m_Duel.ScoreLabel();
		if (IsGunGameRound())
		{
			if (!HasUniqueLeader())
				return "Draw";

			DAFDMScore gunGameLeader = GetLeadingGunGamePlayer();
			if (!gunGameLeader)
				return "Draw";

			int gunGameLevel = 0;
			m_GunGameLevels.Find(gunGameLeader.id, gunGameLevel);
			return gunGameLeader.name + " wins at tier " + (gunGameLevel + 1).ToString();
		}

		if (IsTeamRound())
		{
			string bestTeam = "";
			int bestScore = -1;
			int bestCount = 0;
			foreach (string team: m_Settings.teamNames)
			{
				if (team == "")
					continue;

				int score = m_Scoreboard.GetTeamScore(team);
				if (score > bestScore)
				{
					bestTeam = team;
					bestScore = score;
					bestCount = 1;
				}
				else if (score == bestScore)
				{
					bestCount++;
				}
			}

			if (bestCount != 1 || bestScore <= 0)
				return "Draw";
			return bestTeam + " wins with " + bestScore.ToString();
		}

		if (!HasUniqueLeader())
			return "Draw";

		DAFDMScore leader = GetLeadingPlayer();
		if (!leader)
			return "Draw";

		return leader.name + " wins with " + leader.kills.ToString();
	}

	string GetRoundLoadoutPool()
	{
		if (m_CurrentRoundType && m_CurrentRoundType.loadoutPool != "")
			return m_CurrentRoundType.loadoutPool;

		return "normal";
	}

	int GetRoundMinutes()
	{
		if (m_Duel.active)
			return m_Settings.duelTimeLimitMinutes;

		if (m_CurrentRoundType && m_CurrentRoundType.roundMinutes > 0)
			return m_CurrentRoundType.roundMinutes;

		return m_Settings.roundMinutes;
	}

	int GetRoundEndCountdownSeconds()
	{
		if (m_Settings.roundEndCountdownSeconds < 0)
			return 0;

		return m_Settings.roundEndCountdownSeconds;
	}

	int GetRoundEndCountdownIntervalSeconds()
	{
		if (m_Settings.roundEndCountdownIntervalSeconds < 1)
			return 1;

		return m_Settings.roundEndCountdownIntervalSeconds;
	}

	void SpawnArenaWalls()
	{
		if (!m_Settings.spawnArenaWalls || !m_CurrentArena)
			return;

		m_CurrentArena.Prepare(m_RoundObjects);
		m_CurrentArena.Enclose(m_RoundObjects, m_Settings.arenaWallType);
	}

	void PlayRoundEndWarningSound()
	{
		if (!m_Settings.enableRoundEndArtillerySound || !m_CurrentArena)
			return;

		m_CurrentArena.WarningSounds(m_Settings.roundEndArtilleryDistance);
	}

	void CleanupRoundObjects()
	{
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.EquipAfterTeleport);
		m_PendingTeleportLoadouts.Clear();
		m_SpawnProtection.StopAll();
		m_Warmup.Cleanup();
		ClearTestDummies();
		m_DeathFlow.CleanupAll();

		// Children are generally created after their containers. Delete in reverse
		// creation order so tracked cargo/attachments go before their parent item.
		for (int i = m_RoundObjects.Count() - 1; i >= 0; i--)
		{
			Object roundObject = m_RoundObjects[i];
			if (roundObject)
				GetGame().ObjectDelete(roundObject);
		}

		m_RoundObjects.Clear();
	}

	bool IsTestDummy(PlayerBase player)
	{
		return player && m_TestDummies && m_TestDummies.Find(player) >= 0;
	}

	void UntrackTestDummy(PlayerBase player)
	{
		if (!player || !m_TestDummies)
			return;

		int index = m_TestDummies.Find(player);
		if (index >= 0)
			m_TestDummies.Remove(index);
	}

	void ClearTestDummies()
	{
		for (int i = m_TestDummies.Count() - 1; i >= 0; i--)
		{
			PlayerBase dummy = m_TestDummies[i];
			if (dummy)
			{
				m_SpawnProtection.Cancel(dummy, "dummy cleanup");
				GetGame().ObjectDelete(dummy);
			}
		}

		m_TestDummies.Clear();
	}

	int GetActiveTestDummyCount()
	{
		int count = 0;
		foreach (PlayerBase dummy: m_TestDummies)
		{
			if (dummy)
				count++;
		}

		return count;
	}

	void StartArenaBoundaryTick()
	{
		if (m_ArenaBoundaryTickStarted)
			return;

		m_ArenaBoundaryTickStarted = true;
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.ArenaBoundaryTick, 1000, false);
	}

	void ArenaBoundaryTick()
	{
		EnforceArenaBoundaries();

		int delay = m_Settings.arenaBoundaryCheckSeconds;
		if (delay < 1)
			delay = 10;

		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.ArenaBoundaryTick, delay * 1000, false);
	}

	void EnforceArenaBoundaries()
	{
		if (!m_Settings.enableArenaBoundaryEnforcement || !m_RoundActive || !m_CurrentArena)
			return;

		array<Man> players = new array<Man>();
		GetGame().GetPlayers(players);
		foreach (Man man: players)
		{
			PlayerBase player = PlayerBase.Cast(man);
			if (!player || !player.IsAlive() || !player.GetIdentity() || IsTestDummy(player))
				continue;

			EnforceArenaBoundary(player);
		}
	}

	void EnforceArenaBoundary(PlayerBase player)
	{
		if (m_Duel.active && (!m_Duel.CanFight() || !m_Duel.Contains(player.GetIdentity().GetId())))
			return;
		DAFDMArenaPositionStatus status = m_CurrentArena.GetPositionStatus(player, m_Settings.arenaBoundaryKillDistance);
		if (status == DAFDMArenaPositionStatus.INSIDE)
			return;

		bool beyondLimit = status == DAFDMArenaPositionStatus.INSTANT_KILL;
		string warning = "Get back inside the arena to stop losing health.";
		float health = player.GetHealth() - m_Settings.arenaBoundaryDamage;
		if (beyondLimit)
		{
			warning = "You went beyond the outer boundary.";
			m_ArenaTelemetry.RegisterBoundaryDeath();
			health = 0;
		}
		NotificationSystem.SendNotificationToPlayerExtended(player, 5, "Out of bounds", warning, "set:ccgui_enforce image:MapUserMarker");
		player.SetHealth(health);
	}

	void WarmupTick()
	{
		if (m_Duel.active)
			return;
		if (m_Warmup.Tick(GetPlayerCount(), m_RoundActive, m_CurrentArena, GetWarmupIgnorePlayerIds(), "tick"))
			BroadcastClientState();
	}

	void EvaluateWarmupState(string source)
	{
		if (m_Duel.active)
		{
			m_Warmup.Evaluate(0, false, m_CurrentArena, null, source);
			return;
		}
		if (m_Warmup.Evaluate(GetPlayerCount(), m_RoundActive, m_CurrentArena, GetWarmupIgnorePlayerIds(), source))
			BroadcastClientState();
	}

	private void RefreshClientRoster(string source)
	{
		CheckArenaPlayerCapacity(source);
		BroadcastClientState();
	}

	private void CheckArenaMinimum()
	{
		if (!m_RoundActive || m_RoundEnding || m_BelowMinimumFinish || m_Duel.active || !m_CurrentArena || m_Settings.arenaBelowMinimumGraceSeconds == 0)
			return;
		int minimum = m_CurrentArena.GetMinimumPlayers();
		if (minimum <= 0)
			return;
		int count = GetPlayerCount();
		if (count >= minimum)
		{
			m_BelowMinimumSince = -1;
			return;
		}
		float now = GetGame().GetTickTime();
		if (m_BelowMinimumSince < 0)
			m_BelowMinimumSince = now;
		if (now - m_BelowMinimumSince < m_Settings.arenaBelowMinimumGraceSeconds)
			return;
		if (GetPlayableRoundTypes(count).Count() == 0)
			return;

		m_BelowMinimumFinish = true;
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.CheckArenaMinimum);
		int seconds = DAFDMRoundTimer.GetRemainingSeconds();
		if (seconds < 0 || seconds > m_Settings.arenaBelowMinimumFinishSeconds)
		{
			seconds = m_Settings.arenaBelowMinimumFinishSeconds;
			m_RoundTimer.Stop();
			m_RoundTimer.Run(seconds, this, "OnRoundTimeExpired");
			DAFDMRoundTimer.StartSeconds(seconds, BuildRoundHudLabel());
		}
		DAFDMChat.Announce(string.Format("Too few players for %1. Round ends in %2 seconds.", m_CurrentArena.GetName(), seconds));
		PrintFormat("DAFDeathmatch: below arena minimum arena=%1 players=%2 minimum=%3 finishSeconds=%4", m_CurrentArena.GetName(), count, minimum, seconds);
	}

	void CheckArenaPlayerCapacity(string source)
	{
		UpdateDuelRoster();
		if (m_Duel.active)
			return;
		if (!m_RoundActive || !m_CurrentArena)
			return;

		if (!m_RoundEnding && m_Settings.enableDuels && m_Queue.players.Count() >= 3 && m_Duel.Ready())
		{
			FinishRound("Winner Stays | First challengers up", "duel queue");
			return;
		}
		if (m_Settings.enableDuels && m_Settings.autoStartDuels && !m_RoundEnding && m_Duel.WantsToStart(true))
		{
			FinishRound("Two players online. Starting a duel.", "automatic duel");
			return;
		}
		CheckArenaMinimum();
		int playerCount = GetPlayerCount();
		if (!m_CurrentArena.IsOverMaximumPlayers(playerCount))
			return;

		if (!m_Arenas.HasArenaForPlayerCount(m_Settings, m_CurrentRoundType, playerCount))
		{
			PrintFormat("DAFDeathmatch: arena %1 is over maximumPlayers=%2 with %3 players, but no eligible replacement arena exists", m_CurrentArena.GetName(), m_CurrentArena.GetMaximumPlayers(), playerCount);
			return;
		}

		string message = string.Format("Arena %1 is capped at %2 players; rotating to a larger arena", m_CurrentArena.GetName(), m_CurrentArena.GetMaximumPlayers());
		PrintFormat("DAFDeathmatch: %1 (%2, players=%3)", message, source, playerCount);
		DAFDMChat.Announce(message);
		EndRound();
	}

	private void UpdateDuelRoster()
	{
		array<PlayerIdentity> roster = new array<PlayerIdentity>();
		GetGame().GetPlayerIndentities(roster);
		TStringArray online = new TStringArray();
		foreach (PlayerIdentity connected: roster)
		{
			if (connected)
				online.Insert(connected.GetId());
		}
		bool queueReady = m_Settings.enableDuels && roster.Count() == online.Count() && m_Queue.Ready(online);
		if (m_Duel.active)
		{
			if (m_RoundEnding)
				return;
			if (queueReady)
			{
				if (!m_QueuedSet)
				{
					m_Queue.KeepFighters(m_Duel.firstId, m_Duel.secondId);
					DAFDMChat.Announce("Winner Stays is on. The next challenger plays the winner.");
				}
				m_QueuedSet = true;
				m_Duel.leaveAfterPoint = false;
				GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.EndWaitingDuel);
				return;
			}
			if (m_Duel.QueueReturnToRotation(roster.Count()))
			{
				DAFDMChat.Announce("Normal rotation resumes after this point unless everyone types " + m_Settings.commandCharacter + "duel queue for Winner Stays.");
				if (m_Duel.pointOver)
					FinishRound("Duel finished | " + m_Duel.ScoreLabel(), "player joined");
				else
					GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.EndWaitingDuel, 60000, false);
			}
			return;
		}
		if (queueReady)
		{
			string first = m_Queue.players[0];
			string second = m_Queue.players[1];
			m_Duel.SetPair(first, second);
			foreach (PlayerIdentity fighter: roster)
			{
				if (fighter.GetId() == m_Duel.firstId)
					m_Duel.firstName = fighter.GetName();
				if (fighter.GetId() == m_Duel.secondId)
					m_Duel.secondName = fighter.GetName();
			}
			m_Duel.Accept(first);
			m_Duel.Accept(second);
			return;
		}
		if (!m_Settings.enableDuels || roster.Count() != 2 || !roster[0] || !roster[1])
		{
			if (m_Duel.firstId != "")
				m_Duel = new DAFDMDuel();
			return;
		}
		if (m_Duel.SetPair(roster[0].GetId(), roster[1].GetId()))
		{
			m_Duel.firstName = roster[0].GetName();
			m_Duel.secondName = roster[1].GetName();
			if (m_Settings.autoStartDuels)
				DAFDMChat.Announce("Two players online. Duel starts automatically. Type " + m_Settings.commandCharacter + "duel leave to stay in normal rotation.");
			else
				DAFDMChat.Announce("Two players online. Both type " + m_Settings.commandCharacter + "duel for a mirrored first-to-five duel.");
		}
	}

	private void HandleDuelCommand(PlayerBase source, string args)
	{
		if (!source || !source.GetIdentity())
			return;
		string id = source.GetIdentity().GetId();
		args.ToLower();
		if (args == "queue" && m_Settings.enableDuels)
		{
			if (m_Queue.players.Find(id) >= 0)
			{
				DAFDMChat.MessagePlayer(source, "You are already in the Winner Stays queue.");
				return;
			}
			m_Queue.Join(id);
			DAFDMChat.Announce(string.Format("%1 queued for Winner Stays (%2/%3). Everyone can join with %4duel queue.", source.GetIdentity().GetName(), m_Queue.players.Count(), GetPlayerCount(), m_Settings.commandCharacter));
			CheckArenaPlayerCapacity("duel queue");
			BroadcastClientState();
			return;
		}
		if (args == "leave" && m_Queue.players.Find(id) >= 0)
		{
			m_Queue.players.RemoveItem(id);
			DAFDMChat.MessagePlayer(source, "You left the Winner Stays queue.");
			if (!m_Duel.Contains(id))
			{
				UpdateDuelRoster();
				BroadcastClientState();
				return;
			}
		}
		UpdateDuelRoster();
		if (!m_Settings.enableDuels || !m_Duel.Contains(id))
		{
			DAFDMChat.MessagePlayer(source, "Duels require two connected players and enabled duels.");
			return;
		}
		if (args == "leave")
		{
			m_Duel.Withdraw(id);
			if (m_Duel.active)
				FinishRound("Duel ended by " + source.GetIdentity().GetName(), "withdrawal");
			else
				DAFDMChat.MessagePlayer(source, "Duel acceptance withdrawn.");
			return;
		}
		if (args != "" || m_Duel.active || m_RoundEnding || !m_RoundActive)
		{
			DAFDMChat.MessagePlayer(source, "Both players can accept with " + m_Settings.commandCharacter + "duel during a normal round.");
			return;
		}
		m_Duel.Accept(id);
		if (m_Duel.Ready())
			FinishRound("Duel accepted by both players", "duel");
		else
			DAFDMChat.MessagePlayer(source, "Duel accepted. Waiting for the other player.");
	}

	private bool TryStartDuel()
	{
		DAFDMArena smallest;
		float smallestArea;
		array<ref DAFDMArena> arenas = m_Arenas.GetAll();
		foreach (DAFDMArena arena: arenas)
		{
			if (!m_Arenas.IsArenaEligibleForRound(m_Settings, null, arena, 2) || arena.GetPlayerSpawns().Count() < 2)
				continue;
			if (m_Settings.arenaRotation && m_Settings.arenaRotation.Count() && m_Settings.arenaRotation.Find(arena.GetName()) < 0)
				continue;
			float area = Math.PI * arena.GetRadius() * arena.GetRadius();
			if (arena.IsRectangular())
				area = arena.GetXSize() * arena.GetZSize();
			if (!smallest || area < smallestArea)
			{
				smallest = arena;
				smallestArea = area;
			}
		}
		string pool = GetRoundLoadoutPool();
		if (smallest && m_Duel.Begin(smallest, m_Loadouts.RollDuelKit(pool), m_Settings.autoStartDuels))
		{
			m_CurrentArena = smallest;
			m_QueuedSet = GetPlayerCount() >= 3;
			if (m_QueuedSet)
				DAFDMChat.Announce("Winner Stays | " + m_Duel.firstName + " vs " + m_Duel.secondName);
			return true;
		}
		DAFDMChat.Announce("No eligible duel arena or loadout. Continuing normal rotation.");
		if (m_Queue.players.Count() >= 3)
			m_Queue.players.Clear();
		m_Duel.CloseMatch();
		return false;
	}

	private void FinishPlayedDuel(string reason)
	{
		if (m_QueuedSet)
			m_Queue.FinishSet(m_Duel.firstId, m_Duel.secondId, m_Duel.firstScore, m_Duel.secondScore);
		FinishRound(m_Duel.ResultLabel(), reason);
	}

	private void FinishDuelPoint(PlayerBase defeated, PlayerBase killer, EntityAI weapon, bool headshot)
	{
		PlayerIdentity victim = defeated.GetIdentity();
		if (m_Duel.Contains(victim.GetId()) && !m_Duel.pointOver && !m_Duel.CanFight())
		{
			if (m_QueuedSet)
				m_Queue.players.Clear();
			FinishRound("Duel ended during point setup", "duellist unavailable");
			return;
		}
		if (!m_Duel.AwardAgainst(victim.GetId()))
			return;
		if (killer && killer.GetIdentity() && killer.GetIdentity() != victim && m_Duel.Contains(killer.GetIdentity().GetId()))
		{
			m_Scoreboard.AddKill(killer.GetIdentity(), victim);
			OnScoredPvpKill(defeated, killer, weapon, headshot);
		}
		else
			m_Scoreboard.AddDeath(victim);
		BroadcastClientState();
		BroadcastLeaderboard();
		string score = m_Duel.ScoreLabel();
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.CheckDuelEquipment);
		if (m_Duel.HasWinner())
			FinishPlayedDuel("first to five");
		else if (m_Duel.leaveAfterPoint || (!m_QueuedSet && GetPlayerCount() > 2))
			FinishRound("Duel finished | " + score, "player joined");
		else
		{
			DAFDMChat.Announce(score + " | Switching sides");
			GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.NextDuelPoint, Math.Max(1, m_Settings.respawnSeconds) * 1000, false);
		}
	}

	private void NextDuelPoint()
	{
		if (!m_RoundActive || m_RoundEnding || !m_Duel.active)
			return;
		UpdateDuelRoster();
		if (m_RoundEnding)
			return;
		m_Duel.StartPoint();
		RespawnAllPlayers();
		m_DeathFlow.CleanupAll();
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.CheckDuelEquipment, 20000, false);
	}

	private void CheckDuelEquipment()
	{
		if (m_Duel.active && !m_RoundEnding && !m_Duel.CanFight())
		{
			if (m_QueuedSet)
				m_Queue.players.Clear();
			FinishRound("Duel ended because both kits could not be issued", "duel equipment");
		}
	}

	private void EndWaitingDuel()
	{
		if (m_Duel.active && m_Duel.leaveAfterPoint)
			FinishRound("Duel point timed out | " + m_Duel.ScoreLabel(), "waiting player");
	}

	private void CancelDuelCallbacks()
	{
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.NextDuelPoint);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.EndWaitingDuel);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.CheckDuelEquipment);
	}

	bool ShouldBlockWarmupInfectedDamage(EntityAI source)
	{
		return m_Warmup.ShouldBlockInfectedDamage(source);
	}

	bool ShouldBlockPostMatchDamage()
	{
		return m_RoundEnding;
	}

	bool ShouldBlockSpawnProtectionDamage(PlayerBase player)
	{
		return m_SpawnProtection.IsProtected(player);
	}

	bool ShouldBlockFriendlyFire(PlayerBase victim, EntityAI source)
	{
		if (m_Duel.active && victim && victim.GetIdentity())
		{
			if (!m_Duel.CanFight() || !m_Duel.Contains(victim.GetIdentity().GetId()))
				return true;
			if (source)
			{
				PlayerBase dealer = PlayerBase.Cast(source.GetHierarchyRootPlayer());
				if (dealer && (!dealer.GetIdentity() || !m_Duel.Contains(dealer.GetIdentity().GetId())))
					return true;
			}
		}
		if (m_Settings.enableTDMFriendlyFire || !IsTeamRound() || !victim || !source)
			return false;

		PlayerBase attacker = PlayerBase.Cast(source.GetHierarchyRootPlayer());
		if (!attacker || attacker == victim)
			return false;

		string victimTeam = m_Teams.GetTeam(victim.GetIdentity(), m_CurrentGameMode);
		string attackerTeam = m_Teams.GetTeam(attacker.GetIdentity(), m_CurrentGameMode);
		return victimTeam != "" && victimTeam == attackerTeam;
	}

	void CancelSpawnProtection(PlayerBase player, string reason = "action")
	{
		m_SpawnProtection.Cancel(player, reason);
	}

	void OnPlayerDisconnected(PlayerBase player, PlayerIdentity identity, string playerId)
	{
		string id = playerId;
		if (identity)
			id = identity.GetId();
		m_Fights.Forget(id);
		m_Assists.Forget(id, true);
		m_Queue.players.RemoveItem(id);
		m_Ballot.Remove(id);
		if (m_Ballot.arenas.Count() > 0)
			BroadcastMapBallot();
		if (m_Duel.Contains(id))
		{
			if (m_Duel.active)
				FinishRound("Duel ended: a duellist disconnected", "disconnect");
			else
				m_Duel = new DAFDMDuel();
		}
		m_SpawnProtection.Cancel(player, "disconnect");
		if (playerId != "")
		{
			m_PendingRespawns.Remove(playerId);
			m_RespawnAttempts.Remove(playerId);
			m_Season.ClearDamageForVictimId(playerId);
			m_Votes.RemoveVoterById(playerId);
		}

		EvaluateWarmupState("player disconnected");
		// MissionServer releases the departing identity after this hook.
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.RefreshClientRoster, 1000, false, "player disconnected delayed");
		BroadcastClientState();
		BroadcastLeaderboard();
	}

	private string GetDuelStatus()
	{
		if (m_RoundEnding)
			return m_PostMatchLabel;
		if (m_Settings.duelTimeLimitMinutes == 0)
			return m_Duel.ScoreLabel() + " | No time limit";
		return m_Duel.ScoreLabel() + " | Time left " + DAFDMRoundTimer.GetRemainingText();
	}

	private int GetClientRoundSeconds()
	{
		if (m_RoundActive && m_Duel.active && !m_RoundEnding && m_Settings.duelTimeLimitMinutes == 0)
			return DAFDMRoundTimer.LABEL_WITHOUT_CLOCK;
		return DAFDMRoundTimer.GetRemainingSeconds();
	}

	void BroadcastClientState()
	{
		int roundSeconds = GetClientRoundSeconds();
		array<PlayerIdentity> identities = new array<PlayerIdentity>();
		GetGame().GetPlayerIndentities(identities);
		foreach (PlayerIdentity identity: identities)
		{
			string roundLabel = "";
			if (m_RoundActive)
				roundLabel = BuildRoundHudLabelFor(identity);
			DAFRPC.SendRoundHudState(identity, roundSeconds, roundLabel, identities.Count(), GetClientPlayerCountStatus(), IsManualRespawnAllowedForClient(identity));
		}
		BroadcastScoreHud();
	}

	void SendClientStateTo(PlayerIdentity identity)
	{
		if (!identity)
			return;

		int roundSeconds = GetClientRoundSeconds();
		string roundLabel = "";
		if (m_RoundActive)
			roundLabel = BuildRoundHudLabelFor(identity);

		DAFRPC.SendRoundHudState(identity, roundSeconds, roundLabel, GetPlayerCount(), GetClientPlayerCountStatus(), IsManualRespawnAllowedForClient(identity));
		if (m_Ballot.arenas.Count() > 0)
			DAFRPC.SendMapBallot(identity, m_Ballot);
		SendScoreHudTo(identity);
		SendLeaderboardTo(identity);
	}

	void BroadcastScoreHud()
	{
		array<PlayerIdentity> identities = new array<PlayerIdentity>();
		GetGame().GetPlayerIndentities(identities);

		foreach (PlayerIdentity identity: identities)
		{
			SendScoreHudTo(identity);
		}
	}

	void SendScoreHudTo(PlayerIdentity identity)
	{
		if (!identity)
			return;

		DAFRPC.SendRoundStats(identity, m_Scoreboard.GetKills(identity), m_Scoreboard.GetDeaths(identity), m_Season.GetPoints(identity), m_Season.GetRank(identity));
	}

	void BroadcastLeaderboard()
	{
		EnsureConnectedPlayersOnScoreboard();
		DAFRPC.BroadcastLeaderboardSnapshot(GetConnectedLeaderboardSnapshot(), IsTeamRound());
	}

	void SendLeaderboardTo(PlayerIdentity identity)
	{
		if (!identity)
			return;

		EnsureConnectedPlayersOnScoreboard();
		DAFRPC.SendLeaderboardSnapshot(identity, GetConnectedLeaderboardSnapshot(), IsTeamRound());
	}

	void EnsureConnectedPlayersOnScoreboard()
	{
		array<PlayerIdentity> identities = new array<PlayerIdentity>();
		GetGame().GetPlayerIndentities(identities);

		foreach (PlayerIdentity identity: identities)
		{
			if (identity)
				m_Scoreboard.Ensure(identity);
		}
	}

	array<ref DAFDMScore> GetConnectedLeaderboardSnapshot()
	{
		TStringArray connectedIds = new TStringArray();
		array<PlayerIdentity> identities = new array<PlayerIdentity>();
		GetGame().GetPlayerIndentities(identities);
		foreach (PlayerIdentity identity: identities)
		{
			if (identity)
				connectedIds.Insert(identity.GetId());
		}

		array<ref DAFDMScore> scores = new array<ref DAFDMScore>();
		array<ref DAFDMScore> sorted = m_Scoreboard.GetSortedScoresSnapshot();
		foreach (DAFDMScore score: sorted)
		{
			if (score && connectedIds.Find(score.id) >= 0)
				scores.Insert(score);
		}

		return scores;
	}

	string GetClientPlayerCountStatus()
	{
		return m_Warmup.GetStatusString();
	}

	array<string> GetWarmupIgnorePlayerIds()
	{
		array<string> ids = new array<string>();
		foreach (PlayerBase dummy: m_TestDummies)
		{
			if (dummy && dummy.GetIdentity())
				ids.Insert(dummy.GetIdentity().GetId());
		}

		return ids;
	}

	bool IsManualRespawnAllowedForClient(PlayerIdentity identity)
	{
		if (m_Duel.active)
			return false;
		return m_Settings.enablePlayerRespawnCommand || !ShouldAutoRespawn(identity);
	}

	DAFDMSettings GetSettings()
	{
		return m_Settings;
	}

	void ApplyWeaponFireModeSetting()
	{
		DAFWeaponFireModeHelper.SetForcePreferredFireMode(m_Settings.forcePreferredWeaponFireMode);
	}
}

static ref DAFDeathmatch g_DAFDeathmatch;

DAFDeathmatch GetDAFDeathmatch()
{
	return g_DAFDeathmatch;
}
