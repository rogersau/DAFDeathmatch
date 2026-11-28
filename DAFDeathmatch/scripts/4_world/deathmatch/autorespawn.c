class DAFDMAutoRespawnPreference
{
	string playerId;
	bool enabled;
}

class DAFDMAutoRespawnPreferences
{
	private ref array<ref DAFDMAutoRespawnPreference> m_Preferences = new array<ref DAFDMAutoRespawnPreference>();

	void Load()
	{
		if (!FileExist(DAFDMFilenames.AUTO_RESPAWN_JSON))
			return;

		array<ref DAFDMAutoRespawnPreference> loaded = new array<ref DAFDMAutoRespawnPreference>();
		string error;
		if (JsonFileLoader<ref array<ref DAFDMAutoRespawnPreference>>.LoadFile(DAFDMFilenames.AUTO_RESPAWN_JSON, loaded, error) && loaded)
			m_Preferences = loaded;
		else
			Print("DAFDeathmatch: auto-respawn preferences could not be loaded; keeping defaults. " + error);
	}

	bool Find(string playerId, out bool enabled)
	{
		foreach (DAFDMAutoRespawnPreference preference: m_Preferences)
		{
			if (preference && preference.playerId == playerId)
			{
				enabled = preference.enabled;
				return true;
			}
		}
		return false;
	}

	void Set(string playerId, bool enabled)
	{
		if (playerId == "")
			return;

		foreach (DAFDMAutoRespawnPreference preference: m_Preferences)
		{
			if (preference && preference.playerId == playerId)
			{
				preference.enabled = enabled;
				Save();
				return;
			}
		}

		DAFDMAutoRespawnPreference created = new DAFDMAutoRespawnPreference();
		created.playerId = playerId;
		created.enabled = enabled;
		m_Preferences.Insert(created);
		Save();
	}

	private void Save()
	{
		string error;
		if (!JsonFileLoader<ref array<ref DAFDMAutoRespawnPreference>>.SaveFile(DAFDMFilenames.AUTO_RESPAWN_JSON, m_Preferences, error))
			Print("DAFDeathmatch: auto-respawn preferences could not be saved. " + error);
	}
}
