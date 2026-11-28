// The first two places fight. Everyone else challenges in the order they joined.
class DAFDMWinnerStays
{
	ref TStringArray players = new TStringArray();

	void Join(string id)
	{
		if (id != "" && players.Find(id) < 0)
			players.Insert(id);
	}

	bool Ready(TStringArray online)
	{
		if (online.Count() < 3 || players.Count() != online.Count())
			return false;
		foreach (string id: online)
		{
			if (players.Find(id) < 0)
				return false;
		}
		return true;
	}

	void KeepFighters(string first, string second)
	{
		players.RemoveItem(first);
		players.RemoveItem(second);
		players.InsertAt(second, 0);
		players.InsertAt(first, 0);
	}

	void MoveToBack(string id)
	{
		if (players.Find(id) < 0)
			return;
		players.RemoveItem(id);
		players.Insert(id);
	}

	void FinishSet(string first, string second, int firstScore, int secondScore)
	{
		if (firstScore <= secondScore)
			MoveToBack(first);
		if (secondScore <= firstScore)
			MoveToBack(second);
	}
}
