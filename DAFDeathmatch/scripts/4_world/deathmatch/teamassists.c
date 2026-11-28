class DAFDMAssistHit
{
	string attacker;
	string victim;
	float damage;
	int time;
}

class DAFDMTeamAssists
{
	private ref array<ref DAFDMAssistHit> m_Hits = new array<ref DAFDMAssistHit>();
	static const int WINDOW_MS = 20000;

	private void Expire(int now)
	{
		for (int i = m_Hits.Count() - 1; i >= 0; i--)
		{
			if (now - m_Hits[i].time > WINDOW_MS)
				m_Hits.Remove(i);
		}
	}

	void Hit(string attacker, string victim, float damage, int now)
	{
		if (attacker == "" || victim == "" || attacker == victim || damage <= 0)
			return;
		Expire(now);
		DAFDMAssistHit hit = new DAFDMAssistHit();
		hit.attacker = attacker;
		hit.victim = victim;
		hit.damage = damage;
		hit.time = now;
		m_Hits.Insert(hit);
	}

	string Credit(string victim, string killer, TStringArray teammates, int now)
	{
		Expire(now);
		map<string, float> totals = new map<string, float>();
		float high = 50;
		string best;
		foreach (DAFDMAssistHit hit: m_Hits)
		{
			if (hit.victim != victim || hit.attacker == killer || teammates.Find(hit.attacker) < 0)
				continue;
			float damage = totals.Get(hit.attacker) + hit.damage;
			totals.Set(hit.attacker, damage);
			if (damage > high)
			{
				best = hit.attacker;
				high = damage;
			}
		}
		return best;
	}

	void Forget(string id, bool disconnected = false)
	{
		for (int i = m_Hits.Count() - 1; i >= 0; i--)
		{
			if (m_Hits[i].victim == id || (disconnected && m_Hits[i].attacker == id))
				m_Hits.Remove(i);
		}
	}
}
