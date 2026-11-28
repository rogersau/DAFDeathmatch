class DAFDMArenaTelemetryRecord
{
	string arena;
	string lastRoundType;
	int lastPlayerCount;
	int rounds;
	int kills;
	int deaths;
	int spawnDeaths;
	int boundaryDeaths;
	float totalLifeSeconds;
	int lifeSamples;
	float totalFirstDamageSeconds;
	int firstDamageSamples;
}

class DAFDMArenaTelemetryStore
{
	ref array<ref DAFDMArenaTelemetryRecord> arenas = new array<ref DAFDMArenaTelemetryRecord>();
}

class DAFDMArenaTelemetryLife
{
	string playerId;
	int spawnedAt;
	bool firstDamageRecorded;

	void DAFDMArenaTelemetryLife(string id)
	{
		playerId = id;
		spawnedAt = GetGame().GetTime();
	}
}

/** Persistent aggregate pacing metrics; no player identity is written to disk. */
class DAFDMArenaTelemetry
{
	private ref DAFDMSettings m_Settings;
	private ref DAFDMArenaTelemetryStore m_Store;
	private ref array<ref DAFDMArenaTelemetryLife> m_Lives;
	private DAFDMArenaTelemetryRecord m_Current;

	void DAFDMArenaTelemetry(DAFDMSettings settings)
	{
		m_Settings = settings;
		m_Store = new DAFDMArenaTelemetryStore();
		m_Lives = new array<ref DAFDMArenaTelemetryLife>();
		Load();
	}

	void BeginRound(string arenaName, string roundType, int playerCount)
	{
		m_Lives.Clear();
		m_Current = null;
		if (!IsEnabled() || arenaName == "")
			return;

		m_Current = Ensure(arenaName);
		m_Current.rounds++;
		m_Current.lastRoundType = roundType;
		m_Current.lastPlayerCount = playerCount;
	}

	void RegisterSpawn(PlayerBase player)
	{
		if (!m_Current || !player || !player.GetIdentity())
			return;

		RemoveLife(player.GetIdentity().GetId());
		m_Lives.Insert(new DAFDMArenaTelemetryLife(player.GetIdentity().GetId()));
	}

	void RegisterDamage(PlayerBase victim)
	{
		if (!m_Current || !victim || !victim.GetIdentity())
			return;

		DAFDMArenaTelemetryLife life = FindLife(victim.GetIdentity().GetId());
		if (!life || life.firstDamageRecorded)
			return;

		life.firstDamageRecorded = true;
		m_Current.totalFirstDamageSeconds += (GetGame().GetTime() - life.spawnedAt) / 1000.0;
		m_Current.firstDamageSamples++;
	}

	void RegisterDeath(PlayerBase victim)
	{
		if (!m_Current || !victim || !victim.GetIdentity())
			return;

		m_Current.deaths++;
		DAFDMArenaTelemetryLife life = FindLife(victim.GetIdentity().GetId());
		if (!life)
			return;

		float lifeSeconds = (GetGame().GetTime() - life.spawnedAt) / 1000.0;
		if (!life.firstDamageRecorded)
		{
			m_Current.totalFirstDamageSeconds += lifeSeconds;
			m_Current.firstDamageSamples++;
		}
		m_Current.totalLifeSeconds += lifeSeconds;
		m_Current.lifeSamples++;
		if (lifeSeconds <= m_Settings.telemetrySpawnDeathSeconds)
			m_Current.spawnDeaths++;
		RemoveLife(life.playerId);
	}

	void RegisterPvpKill()
	{
		if (m_Current)
			m_Current.kills++;
	}

	void RegisterBoundaryDeath()
	{
		if (m_Current)
			m_Current.boundaryDeaths++;
	}

	void EndRound()
	{
		if (m_Current)
		{
			PrintCurrentSummary();
			Save();
		}
		m_Current = null;
		m_Lives.Clear();
	}

	void Save()
	{
		if (!IsEnabled())
			return;

		string error;
		if (!JsonFileLoader<ref DAFDMArenaTelemetryStore>.SaveFile(DAFDMFilenames.ARENA_TELEMETRY_JSON, m_Store, error))
			Print("DAFDeathmatch: arena telemetry save failed. " + error);
	}

	private void Load()
	{
		if (!FileExist(DAFDMFilenames.ARENA_TELEMETRY_JSON))
			return;

		DAFDMArenaTelemetryStore loaded = new DAFDMArenaTelemetryStore();
		string error;
		if (JsonFileLoader<ref DAFDMArenaTelemetryStore>.LoadFile(DAFDMFilenames.ARENA_TELEMETRY_JSON, loaded, error))
		{
			if (!loaded.arenas)
				loaded.arenas = new array<ref DAFDMArenaTelemetryRecord>();
			m_Store = loaded;
		}
		else
		{
			Print("DAFDeathmatch: arena telemetry load failed; starting clean. " + error);
		}
	}

	private bool IsEnabled()
	{
		return m_Settings && m_Settings.enableArenaTelemetry;
	}

	private DAFDMArenaTelemetryRecord Ensure(string arenaName)
	{
		foreach (DAFDMArenaTelemetryRecord record: m_Store.arenas)
		{
			if (record && record.arena == arenaName)
				return record;
		}

		DAFDMArenaTelemetryRecord created = new DAFDMArenaTelemetryRecord();
		created.arena = arenaName;
		m_Store.arenas.Insert(created);
		return created;
	}

	private DAFDMArenaTelemetryLife FindLife(string playerId)
	{
		foreach (DAFDMArenaTelemetryLife life: m_Lives)
		{
			if (life && life.playerId == playerId)
				return life;
		}
		return null;
	}

	private void RemoveLife(string playerId)
	{
		for (int i = m_Lives.Count() - 1; i >= 0; i--)
		{
			DAFDMArenaTelemetryLife life = m_Lives[i];
			if (life && life.playerId == playerId)
				m_Lives.Remove(i);
		}
	}

	private void PrintCurrentSummary()
	{
		float averageLife = 0;
		if (m_Current.lifeSamples > 0)
			averageLife = m_Current.totalLifeSeconds / m_Current.lifeSamples;

		float averageContact = 0;
		if (m_Current.firstDamageSamples > 0)
			averageContact = m_Current.totalFirstDamageSeconds / m_Current.firstDamageSamples;

		PrintFormat("DAFDeathmatch: arena telemetry arena=%1 rounds=%2 kills=%3 deaths=%4 spawnDeaths=%5 boundaryDeaths=%6 avgLifeSeconds=%7 avgFirstDamageSeconds=%8", m_Current.arena, m_Current.rounds, m_Current.kills, m_Current.deaths, m_Current.spawnDeaths, m_Current.boundaryDeaths, averageLife, averageContact);
	}
}
