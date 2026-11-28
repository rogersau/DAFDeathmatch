class DAFDMSeasonPlayer
{
	string id;
	string name;
	int points;
	int kills;
	int headshots;
	int uncons;
	int assists;

	void DAFDMSeasonPlayer(string playerId = "", string playerName = "")
	{
		id = playerId;
		name = playerName;
	}
}

class DAFDMSeasonDamageEntry
{
	string victimId;
	string attackerId;
	string attackerName;
	int lastDamageAt;

	void DAFDMSeasonDamageEntry(string victim, string attacker, string attackerDisplayName, int time)
	{
		victimId = victim;
		attackerId = attacker;
		attackerName = attackerDisplayName;
		lastDamageAt = time;
	}
}

class DAFDMSeasonStore
{
	int seasonStartedDayKey;
	int lastWeeklySummaryDayKey;
	ref array<ref DAFDMSeasonPlayer> players = new array<ref DAFDMSeasonPlayer>();
}

class DAFDMSeason
{
	private ref DAFDMSeasonStore m_Store = new DAFDMSeasonStore();
	private ref array<ref DAFDMSeasonDamageEntry> m_Damage = new array<ref DAFDMSeasonDamageEntry>();
	private bool m_SavePending;

	void Load()
	{
		if (!FileExist(DAFDMFilenames.DIRECTORY))
			MakeDirectory(DAFDMFilenames.DIRECTORY);

		if (FileExist(DAFDMFilenames.SEASON_JSON))
		{
			DAFDMSeasonStore loadedStore = new DAFDMSeasonStore();
			string loadError;
			if (JsonFileLoader<ref DAFDMSeasonStore>.LoadFile(DAFDMFilenames.SEASON_JSON, loadedStore, loadError))
			{
				m_Store = loadedStore;
			}
			else
			{
				string backupPath = DAFDMFilenames.SEASON_JSON + ".invalid-backup-" + GetTodayKey().ToString() + "-" + GetGame().GetTime().ToString();
				bool backedUp = CopyFile(DAFDMFilenames.SEASON_JSON, backupPath);
				PrintFormat("DAFDeathmatch: season load failed; starting a clean store. backup=%1 copied=%2 error=%3", backupPath, backedUp, loadError);
				m_Store = new DAFDMSeasonStore();
				m_Store.seasonStartedDayKey = GetTodayKey();
				m_Store.lastWeeklySummaryDayKey = m_Store.seasonStartedDayKey;
				FlushSave();
			}

			if (!m_Store.players)
				m_Store.players = new array<ref DAFDMSeasonPlayer>();
			MigrateAssistCounts();
		}
		else
		{
			m_Store.seasonStartedDayKey = GetTodayKey();
			m_Store.lastWeeklySummaryDayKey = m_Store.seasonStartedDayKey;
			FlushSave();
		}

		PrintFormat("DAFDeathmatch: season loaded. players=%1 points=%2", m_Store.players.Count(), GetTotalPoints());
	}

	void Save()
	{
		m_SavePending = true;
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.FlushSave);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.FlushSave, 2000, false);
	}

	void FlushSave()
	{
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.FlushSave);
		m_SavePending = false;
		string saveError;
		if (!JsonFileLoader<ref DAFDMSeasonStore>.SaveFile(DAFDMFilenames.SEASON_JSON, m_Store, saveError))
			Print("DAFDeathmatch: season save failed. " + saveError);
	}

	void EnsurePlayer(PlayerIdentity identity)
	{
		if (!identity)
			return;

		DAFDMSeasonPlayer existing = Find(identity.GetId());
		if (existing)
		{
			if (existing.name != identity.GetName())
			{
				existing.name = identity.GetName();
				Save();
			}
			return;
		}

		Ensure(identity.GetId(), identity.GetName());
		Save();
	}

	void RegisterDamage(PlayerBase victim, PlayerBase attacker, int assistWindowSeconds)
	{
		if (!victim || !attacker || victim == attacker || !victim.GetIdentity() || !attacker.GetIdentity())
			return;

		RegisterDamageById(victim.GetIdentity().GetId(), attacker.GetIdentity().GetId(), attacker.GetIdentity().GetName(), assistWindowSeconds);
	}

	void ClearDamageForVictim(PlayerIdentity victim)
	{
		if (victim)
			ClearDamageForVictimId(victim.GetId());
	}

	void ClearDamageForVictimId(string victimId)
	{
		if (victimId == "")
			return;

		for (int i = m_Damage.Count() - 1; i >= 0; i--)
		{
			DAFDMSeasonDamageEntry entry = m_Damage[i];
			if (entry && entry.victimId == victimId)
				m_Damage.Remove(i);
		}
	}

	void ClearRoundDamage()
	{
		m_Damage.Clear();
	}

	int AwardKill(PlayerIdentity killer, bool headshot, DAFDMSettings settings)
	{
		if (!settings || !settings.enableSeasonScoring || !killer)
			return 0;

		DAFDMSeasonPlayer player = Ensure(killer.GetId(), killer.GetName());
		int awarded = settings.seasonKillPoints;
		player.points += awarded;
		player.kills++;
		if (headshot)
		{
			awarded += settings.seasonHeadshotBonusPoints;
			player.points += settings.seasonHeadshotBonusPoints;
			player.headshots++;
		}

		Save();
		PrintFormat("DAFDeathmatch: season kill points player=%1 points=%2 rank=%3 headshot=%4", player.id, player.points, GetRankById(player.id), headshot);
		return awarded;
	}

	int AwardBonus(PlayerIdentity identity, int points, DAFDMSettings settings, string reason)
	{
		if (!settings || !settings.enableSeasonScoring || !identity || points <= 0)
			return 0;

		DAFDMSeasonPlayer player = Ensure(identity.GetId(), identity.GetName());
		player.points += points;
		Save();
		PrintFormat("DAFDeathmatch: season bonus player=%1 points=%2 reason=%3", player.id, points, reason);
		return points;
	}

	void AwardUncons(PlayerIdentity victim, PlayerIdentity killer, DAFDMSettings settings, TStringArray unconIds)
	{
		if (!settings || !settings.enableSeasonScoring || !victim || !unconIds)
			return;

		string victimId = victim.GetId();
		string killerId = "";
		if (killer)
			killerId = killer.GetId();

		int now = GetGame().GetTime();
		bool changed = false;
		for (int i = m_Damage.Count() - 1; i >= 0; i--)
		{
			DAFDMSeasonDamageEntry entry = m_Damage[i];
			if (!entry || entry.victimId != victimId)
				continue;

			m_Damage.Remove(i);
			if (entry.attackerId == "" || entry.attackerId == killerId)
				continue;

			if ((now - entry.lastDamageAt) > settings.seasonAssistWindowSeconds * 1000)
				continue;

			DAFDMSeasonPlayer unconPlayer = Ensure(entry.attackerId, entry.attackerName);
			unconPlayer.points += settings.seasonAssistPoints;
			unconPlayer.uncons++;
			unconIds.Insert(unconPlayer.id);
			changed = true;
			PrintFormat("DAFDeathmatch: season uncon points player=%1 points=%2 rank=%3", unconPlayer.id, unconPlayer.points, GetRankById(unconPlayer.id));
		}

		if (changed)
			Save();
	}

	int GetPoints(PlayerIdentity identity)
	{
		if (!identity)
			return 0;

		DAFDMSeasonPlayer player = Find(identity.GetId());
		if (!player)
			return 0;

		return player.points;
	}

	int GetRank(PlayerIdentity identity)
	{
		if (!identity)
			return 0;

		return GetRankById(identity.GetId());
	}

	int GetRankById(string playerId)
	{
		DAFDMSeasonPlayer player = Find(playerId);
		if (!player)
			return 0;

		int rank = 1;
		foreach (DAFDMSeasonPlayer other: m_Store.players)
		{
			if (other && other.id != playerId && HasBetterRank(other, player))
				rank++;
		}

		return rank;
	}

	int GetPlayerCount()
	{
		return m_Store.players.Count();
	}

	void MaybePostWeeklySummary(DAFDMSettings settings, DAFDMDiscord discord)
	{
		if (!settings || !settings.enableDiscordSeasonSummary || !discord)
			return;

		int today = GetTodayKey();
		if (m_Store.lastWeeklySummaryDayKey <= 0)
		{
			m_Store.lastWeeklySummaryDayKey = today;
			Save();
			return;
		}

		if (today - m_Store.lastWeeklySummaryDayKey < settings.seasonSummaryIntervalDays)
			return;

		if (!HasScoredPlayers())
		{
			m_Store.lastWeeklySummaryDayKey = today;
			Save();
			return;
		}

		discord.PostSeasonSummary(settings, BuildSummary(settings.seasonSummaryTopPlayers));
		m_Store.lastWeeklySummaryDayKey = today;
		Save();
	}

	string BuildSummary(int maxPlayers)
	{
		if (maxPlayers < 1)
			maxPlayers = 10;

		string summary = "";
		TStringArray used = new TStringArray();
		for (int rank = 1; rank <= maxPlayers; rank++)
		{
			DAFDMSeasonPlayer next = PickNextBest(used);
			if (!next || next.points <= 0)
				break;

			used.Insert(next.id);
			string safeName = next.name;
			safeName.Replace("@", "@ ");
			safeName.Replace("*", "");
			safeName.Replace("_", " ");
			safeName.Replace("`", "'");
			summary += string.Format("%1. **%2** - **%3** pts (%4 K / %5 HS / %6 U)\\n", rank, safeName, next.points, next.kills, next.headshots, next.uncons);
		}

		if (summary == "")
			summary = "_No season points recorded yet._";

		return summary;
	}

	private void RegisterDamageById(string victimId, string attackerId, string attackerName, int assistWindowSeconds)
	{
		if (victimId == "" || attackerId == "")
			return;

		int now = GetGame().GetTime();
		int cutoff = now - (assistWindowSeconds * 1000);
		for (int i = m_Damage.Count() - 1; i >= 0; i--)
		{
			DAFDMSeasonDamageEntry entry = m_Damage[i];
			if (!entry || entry.lastDamageAt < cutoff)
			{
				m_Damage.Remove(i);
				continue;
			}

			if (entry.victimId == victimId && entry.attackerId == attackerId)
			{
				entry.attackerName = attackerName;
				entry.lastDamageAt = now;
				return;
			}
		}

		m_Damage.Insert(new DAFDMSeasonDamageEntry(victimId, attackerId, attackerName, now));
	}

	private DAFDMSeasonPlayer Ensure(string playerId, string playerName)
	{
		DAFDMSeasonPlayer existing = Find(playerId);
		if (existing)
		{
			if (playerName != "")
				existing.name = playerName;
			return existing;
		}

		DAFDMSeasonPlayer created = new DAFDMSeasonPlayer(playerId, playerName);
		m_Store.players.Insert(created);
		return created;
	}

	private DAFDMSeasonPlayer Find(string playerId)
	{
		if (playerId == "")
			return null;

		foreach (DAFDMSeasonPlayer player: m_Store.players)
		{
			if (player && player.id == playerId)
				return player;
		}

		return null;
	}

	private bool HasBetterRank(DAFDMSeasonPlayer left, DAFDMSeasonPlayer right)
	{
		if (!left || !right)
			return false;

		if (left.points != right.points)
			return left.points > right.points;

		if (left.kills != right.kills)
			return left.kills > right.kills;

		return left.headshots > right.headshots;
	}

	private DAFDMSeasonPlayer PickNextBest(TStringArray used)
	{
		DAFDMSeasonPlayer best;
		foreach (DAFDMSeasonPlayer candidate: m_Store.players)
		{
			if (!candidate || used.Find(candidate.id) >= 0)
				continue;

			if (!best || HasBetterRank(candidate, best))
				best = candidate;
		}

		return best;
	}

	private bool HasScoredPlayers()
	{
		foreach (DAFDMSeasonPlayer player: m_Store.players)
		{
			if (player && player.points > 0)
				return true;
		}

		return false;
	}

	private void MigrateAssistCounts()
	{
		bool changed = false;
		foreach (DAFDMSeasonPlayer player: m_Store.players)
		{
			if (player && player.uncons <= 0 && player.assists > 0)
			{
				player.uncons = player.assists;
				changed = true;
			}
		}

		if (changed)
			Save();
	}

	private int GetTotalPoints()
	{
		int total = 0;
		foreach (DAFDMSeasonPlayer player: m_Store.players)
		{
			if (player)
				total += player.points;
		}

		return total;
	}

	private int GetTodayKey()
	{
		int year;
		int month;
		int day;
		GetYearMonthDay(year, month, day);
		int previousYear = year - 1;
		int days = (previousYear * 365) + (previousYear / 4) - (previousYear / 100) + (previousYear / 400);
		ref array<int> monthDays = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
		if ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)
			monthDays[1] = 29;
		for (int i = 0; i < month - 1; i++)
			days += monthDays[i];
		return days + day;
	}
}
