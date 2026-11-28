class DAFDMSpawnProtectionEntry
{
	PlayerBase player;
	vector spawnPosition;
	int expiresAt;

	void DAFDMSpawnProtectionEntry(PlayerBase protectedPlayer, float seconds)
	{
		player = protectedPlayer;
		spawnPosition = protectedPlayer.GetPosition();
		expiresAt = GetGame().GetTime() + Math.Round(seconds * 1000);
	}
}

/**
 * Server-authoritative spawn protection. The replicated flag on PlayerBase is
 * the single source used by both damage blocking and the client visual.
 */
class DAFDMSpawnProtection
{
	private static const int TICK_MS = 100;
	private ref DAFDMSettings m_Settings;
	private ref array<ref DAFDMSpawnProtectionEntry> m_Entries;
	private bool m_Ticking;

	void DAFDMSpawnProtection(DAFDMSettings settings)
	{
		m_Settings = settings;
		m_Entries = new array<ref DAFDMSpawnProtectionEntry>();
	}

	void Protect(PlayerBase player)
	{
		if (!m_Settings || !m_Settings.enableSpawnProtection || m_Settings.spawnProtectionSeconds <= 0 || !player || !player.IsAlive())
			return;

		Cancel(player, "restarted");
		m_Entries.Insert(new DAFDMSpawnProtectionEntry(player, m_Settings.spawnProtectionSeconds));
		player.DAFDM_SetSpawnProtected(true);
		StartTick();
	}

	void Cancel(PlayerBase player, string reason = "action")
	{
		if (!player)
			return;

		bool removed = false;
		for (int i = m_Entries.Count() - 1; i >= 0; i--)
		{
			DAFDMSpawnProtectionEntry entry = m_Entries[i];
			if (entry && entry.player == player)
			{
				m_Entries.Remove(i);
				removed = true;
			}
		}

		if (player.DAFDM_IsSpawnProtected())
		{
			player.DAFDM_SetSpawnProtected(false);
			PrintFormat("DAFDeathmatch: spawn protection ended player=%1 reason=%2", GetPlayerLabel(player), reason);
		}

		if (removed && m_Entries.Count() == 0)
			StopTick();
	}

	bool IsProtected(PlayerBase player)
	{
		return player && player.DAFDM_IsSpawnProtected();
	}

	void StopAll()
	{
		for (int i = m_Entries.Count() - 1; i >= 0; i--)
		{
			DAFDMSpawnProtectionEntry entry = m_Entries[i];
			if (entry && entry.player)
				entry.player.DAFDM_SetSpawnProtected(false);
		}

		m_Entries.Clear();
		StopTick();
	}

	private void StartTick()
	{
		if (m_Ticking)
			return;

		m_Ticking = true;
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.Tick, TICK_MS, true);
	}

	private void StopTick()
	{
		if (!m_Ticking)
			return;

		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.Tick);
		m_Ticking = false;
	}

	private void Tick()
	{
		int now = GetGame().GetTime();
		for (int i = m_Entries.Count() - 1; i >= 0; i--)
		{
			DAFDMSpawnProtectionEntry entry = m_Entries[i];
			if (!entry || !entry.player || !entry.player.IsAlive())
			{
				if (entry && entry.player)
					entry.player.DAFDM_SetSpawnProtected(false);
				m_Entries.Remove(i);
				continue;
			}

			if (now >= entry.expiresAt)
			{
				Cancel(entry.player, "expired");
				continue;
			}

			if (vector.Distance(entry.spawnPosition, entry.player.GetPosition()) >= m_Settings.spawnProtectionMovementThresholdMeters)
			{
				Cancel(entry.player, "movement");
				continue;
			}

			ActionManagerBase actionManager = entry.player.GetActionManager();
			if (actionManager && actionManager.GetRunningAction())
				Cancel(entry.player, "action");
		}

		if (m_Entries.Count() == 0)
			StopTick();
	}

	private string GetPlayerLabel(PlayerBase player)
	{
		if (player && player.GetIdentity())
			return player.GetIdentity().GetId();

		return "unknown";
	}
}

