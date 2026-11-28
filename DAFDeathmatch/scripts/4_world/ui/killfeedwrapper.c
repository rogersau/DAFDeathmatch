class KillFeedWrapper
{
	private Widget root;
	private Widget playerCountRoot;
	private Widget roundTimerRoot;
	private Widget spawnProtectionRoot;
	private TextWidget matchLabel;
	private TextWidget playerCount;
	private TextWidget killsCount;
	private TextWidget deathsCount;
	private TextWidget seasonStats;
	private TextWidget clockLabel;
	private TextWidget roundTimer;
	private string roundLabel;
	private int playerCountValue;
	private string playerCountStatus;
	private int killsValue;
	private int deathsValue;
	private int seasonPointsValue;
	private int seasonRankValue;
	private ref array<ref KillFeedItem> items;

	void KillFeedWrapper()
	{
		root = GetGame().GetWorkspace().CreateWidgets("DAFDeathmatch/assets/feedwrapper.layout", null);
		playerCountRoot = GetGame().GetWorkspace().CreateWidgets("DAFDeathmatch/assets/playercount.layout", null);
		roundTimerRoot = GetGame().GetWorkspace().CreateWidgets("DAFDeathmatch/assets/roundtimer.layout", null);
		spawnProtectionRoot = GetGame().GetWorkspace().CreateWidgets("DAFDeathmatch/assets/spawnprotection.layout", null);

		if (playerCountRoot)
		{
			matchLabel = TextWidget.Cast(playerCountRoot.FindAnyWidget("MatchLabel"));
			playerCount = TextWidget.Cast(playerCountRoot.FindAnyWidget("PlayerCount"));
			killsCount = TextWidget.Cast(playerCountRoot.FindAnyWidget("KillsCount"));
			deathsCount = TextWidget.Cast(playerCountRoot.FindAnyWidget("DeathsCount"));
			seasonStats = TextWidget.Cast(playerCountRoot.FindAnyWidget("SeasonStats"));
		}
		else
			Print("DAFDeathmatch: failed to create player count HUD widget");

		if (roundTimerRoot)
		{
			clockLabel = TextWidget.Cast(roundTimerRoot.FindAnyWidget("LiveLabel"));
			roundTimer = TextWidget.Cast(roundTimerRoot.FindAnyWidget("RoundTimer"));
		}
		else
			Print("DAFDeathmatch: failed to create round timer HUD widget");

		items = new array<ref KillFeedItem>();
		roundLabel = "Round";
		playerCountValue = 0;
		playerCountStatus = "";
		killsValue = 0;
		deathsValue = 0;
		seasonPointsValue = 0;
		seasonRankValue = 0;
		SetRoundTimeRemaining(-1);
		SetRoundStats(0, 0, 0, 0);
		SetSpawnProtectionVisible(false);
	}

	Widget GetRoot()
	{
		return root;
	}

	void AddItem(Param7<string, string, string, int, string, int, int> data)
	{
		KillFeedItem item = new KillFeedItem(this, data.param1, data.param2, data.param3, data.param4, data.param5, data.param6, data.param7);
		if (!item.HasWidget())
			return;

		items.Insert(item);
		if (items.Count() > 5)
			items[0].Destroy();
		else
			item.SetRow(items.Count() - 1);
	}

	private void ReflowFeed()
	{
		for (int i = 0; i < items.Count(); i++)
			items[i].SetRow(i);
	}

	void SetPlayerCount(int count)
	{
		playerCountValue = count;
		UpdatePlayerCount();
	}

	void SetPlayerCountStatus(int count, string status)
	{
		playerCountValue = count;
		playerCountStatus = status;
		UpdatePlayerCount();
	}

	void UpdatePlayerCount()
	{
		if (!playerCount)
			return;

		string status = playerCountStatus;
		if (status == "")
			status = "MATCH STATUS";
		if (matchLabel)
			matchLabel.SetText(status);

		if (playerCountValue == 1)
			playerCount.SetText("1 PLAYER ONLINE");
		else
			playerCount.SetText(playerCountValue.ToString() + " PLAYERS ONLINE");
	}

	void SetRoundStats(int kills, int deaths, int seasonPoints = 0, int seasonRank = 0)
	{
		killsValue = kills;
		deathsValue = deaths;
		seasonPointsValue = seasonPoints;
		seasonRankValue = seasonRank;
		UpdateRoundStats();
	}

	void UpdateRoundStats()
	{
		if (killsCount)
			killsCount.SetText(killsValue.ToString());

		if (deathsCount)
			deathsCount.SetText(deathsValue.ToString());

		if (seasonStats)
		{
			string rankText = "-";
			if (seasonRankValue > 0)
				rankText = seasonRankValue.ToString();

			seasonStats.SetText(seasonPointsValue.ToString() + " PTS\nRANK " + rankText);
		}
	}

	void SetRoundTimeRemaining(int seconds)
	{
		if (!roundTimerRoot || !roundTimer || !clockLabel)
			return;

		if (seconds == DAFDMRoundTimer.LABEL_WITHOUT_CLOCK)
		{
			clockLabel.SetText("LIVE MATCH");
			roundTimer.SetText(roundLabel);
			roundTimerRoot.Show(true);
			return;
		}
		if (seconds < 0)
		{
			roundTimer.SetText("");
			roundTimerRoot.Show(false);
			return;
		}

		int minutes = seconds / 60;
		int remainder = seconds % 60;
		string remainderText = remainder.ToString();
		if (remainder < 10)
			remainderText = "0" + remainderText;

		clockLabel.SetText("TIME LEFT   " + minutes.ToString() + ":" + remainderText);
		roundTimer.SetText(roundLabel);
		roundTimerRoot.Show(true);
	}

	void SetRoundLabel(string label)
	{
		if (label == "")
			roundLabel = "Round";
		else
			roundLabel = label;
	}

	void SetSpawnProtectionVisible(bool visible)
	{
		if (spawnProtectionRoot)
			spawnProtectionRoot.Show(visible);
	}

	void ClearItems()
	{
		for (int i = items.Count() - 1; i >= 0; i--)
		{
			KillFeedItem item = items.Get(i);
			if (item)
				item.Destroy();
		}

		items.Clear();
	}

	void Destroy()
	{
		ClearItems();

		if (playerCountRoot)
		{
			playerCountRoot.Unlink();
			playerCountRoot = null;
		}

		if (roundTimerRoot)
		{
			roundTimerRoot.Unlink();
			roundTimerRoot = null;
		}

		if (spawnProtectionRoot)
		{
			spawnProtectionRoot.Unlink();
			spawnProtectionRoot = null;
		}

		if (root)
		{
			root.Unlink();
			root = null;
		}
	}

	void RemoveItem(KillFeedItem item)
	{
		int idx = items.Find(item);
		// ensure idx is valid (>= 0) before removing
		if (idx >= 0)
		{
			items.Remove(idx);
			ReflowFeed();
		}
	}

}
