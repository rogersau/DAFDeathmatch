class DAFDMMapBallot
{
	ref TStringArray arenas = new TStringArray();
	private ref map<string, int> m_Picks = new map<string, int>();
	int generation;

	void Reset()
	{
		generation++;
		arenas.Clear();
		m_Picks.Clear();
	}

	void Open(TStringArray eligible)
	{
		Reset();
		while (eligible.Count() > 0 && arenas.Count() < 3)
		{
			int index = Math.RandomInt(0, eligible.Count());
			arenas.Insert(eligible[index]);
			eligible.Remove(index);
		}
	}

	bool RecordPick(string id, int ballot, int choice)
	{
		if (id == "" || ballot != generation || choice < 1 || choice > arenas.Count() || ChoiceFor(id) == choice)
			return false;
		m_Picks.Set(id, choice);
		return true;
	}

	void Remove(string id)
	{
		m_Picks.Remove(id);
	}

	int ChoiceFor(string id)
	{
		int choice;
		m_Picks.Find(id, choice);
		return choice;
	}

	int Votes(int choice)
	{
		int count;
		foreach (int pick: m_Picks)
		{
			if (pick == choice)
				count++;
		}
		return count;
	}

	string Winner()
	{
		// Options were shuffled when displayed. Display order breaks ties.
		int high;
		string winner;
		for (int i = 0; i < arenas.Count(); i++)
		{
			int votes = Votes(i + 1);
			if (votes > high)
			{
				high = votes;
				winner = arenas[i];
			}
		}
		return winner;
	}
}
