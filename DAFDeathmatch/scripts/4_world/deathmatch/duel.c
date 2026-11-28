class DAFDMDuel
{
	string firstId;
	string secondId;
	string firstName;
	string secondName;
	bool firstAccepted;
	bool secondAccepted;
	private bool m_AutoStartConsumed;
	bool active;
	bool pointOver;
	bool firstEquipped;
	bool secondEquipped;
	bool leaveAfterPoint;
	int firstScore;
	int secondScore;
	vector firstSpawn;
	vector secondSpawn;
	ref DAFDMLoadoutEntryConfig kit;

	bool Contains(string id)
	{
		return id != "" && (id == firstId || id == secondId);
	}

	bool SetPair(string a, string b)
	{
		if (a == "" || b == "" || a == b)
			return false;
		if (Contains(a) && Contains(b))
			return false;
		firstId = a;
		secondId = b;
		firstAccepted = false;
		secondAccepted = false;
		m_AutoStartConsumed = false;
		return true;
	}

	void Accept(string id)
	{
		if (id == firstId)
			firstAccepted = true;
		else if (id == secondId)
			secondAccepted = true;
	}

	bool Ready()
	{
		return firstAccepted && secondAccepted;
	}

	bool WantsToStart(bool automatic)
	{
		return firstId != "" && secondId != "" && (Ready() || (automatic && !m_AutoStartConsumed));
	}

	void Withdraw(string id)
	{
		if (!Contains(id))
			return;
		if (id == firstId)
			firstAccepted = false;
		else
			secondAccepted = false;
		m_AutoStartConsumed = true;
	}

	void CloseMatch()
	{
		// Keep the roster so a completed, declined or unavailable duel cannot
		// auto-start again before the pair changes. Both can request a rematch.
		m_AutoStartConsumed = true;
		firstAccepted = false;
		secondAccepted = false;
		active = false;
		leaveAfterPoint = false;
		firstScore = 0;
		secondScore = 0;
		kit = null;
		StartPoint();
	}

	bool Begin(DAFDMArena arena, DAFDMLoadoutEntryConfig loadout, bool automatic = false)
	{
		if (!WantsToStart(automatic) || !arena || !loadout || arena.GetPlayerSpawns().Count() < 2)
			return false;
		array<vector> spawns = arena.GetPlayerSpawns();
		firstSpawn = spawns[0];
		float longest = 0;
		foreach (vector spot: spawns)
		{
			float distance = vector.Distance(firstSpawn, spot);
			if (distance > longest)
			{
				longest = distance;
				secondSpawn = spot;
			}
		}
		if (longest <= 1)
			return false;
		kit = loadout;
		active = true;
		return true;
	}

	vector SpawnFor(string id)
	{
		if ((id == firstId) == ((firstScore + secondScore) % 2 == 0))
			return DAFDMArena.PrepareConfiguredSpawn(firstSpawn);
		return DAFDMArena.PrepareConfiguredSpawn(secondSpawn);
	}

	bool AwardAgainst(string loser)
	{
		if (!active || !CanFight() || HasWinner() || !Contains(loser))
			return false;
		pointOver = true;
		if (loser == firstId)
			secondScore++;
		else
			firstScore++;
		return true;
	}

	bool HasWinner()
	{
		return firstScore >= 5 || secondScore >= 5;
	}

	bool QueueReturnToRotation(int playerCount)
	{
		if (!active || leaveAfterPoint || playerCount <= 2)
			return false;
		leaveAfterPoint = true;
		return true;
	}

	void StartPoint()
	{
		firstEquipped = false;
		secondEquipped = false;
		pointOver = false;
	}

	bool CanFight()
	{
		return firstEquipped && secondEquipped && !pointOver;
	}

	string ScoreLabel()
	{
		return string.Format("%1 %2 - %3 %4", firstName, firstScore, secondScore, secondName);
	}

	string ResultLabel()
	{
		if (firstScore == secondScore)
			return "Duel draw | " + ScoreLabel();
		if (firstScore > secondScore)
			return firstName + " wins the duel | " + ScoreLabel();
		return secondName + " wins the duel | " + ScoreLabel();
	}
}
