// Each entry covers one exchange between two lives. Activity in either
// direction keeps the exchange open, while the hit totals stay directional.
class DAFDMFight
{
	string a;
	string b;
	int lastHit;
	int aHits;
	int bHits;
	float aDamage;
	float bDamage;
}

class DAFDMFightRecaps
{
	private ref array<ref DAFDMFight> m_Fights = new array<ref DAFDMFight>();
	private static const int WINDOW_MS = 20000;

	private DAFDMFight Find(string a, string b, int now)
	{
		for (int i = m_Fights.Count() - 1; i >= 0; i--)
		{
			DAFDMFight fight = m_Fights[i];
			if (now - fight.lastHit > WINDOW_MS)
				m_Fights.Remove(i);
			else if ((a == fight.a && b == fight.b) || (a == fight.b && b == fight.a))
				return fight;
		}
		return null;
	}

	void Hit(string attacker, string target, float damage, int now)
	{
		if (attacker == "" || target == "" || attacker == target || damage <= 0)
			return;
		DAFDMFight fight = Find(attacker, target, now);
		if (!fight)
		{
			fight = new DAFDMFight();
			fight.a = attacker;
			fight.b = target;
			m_Fights.Insert(fight);
		}
		fight.lastHit = now;
		if (attacker == fight.a)
		{
			fight.aHits++;
			fight.aDamage += damage;
		}
		else
		{
			fight.bHits++;
			fight.bDamage += damage;
		}
	}

	string Recap(string defeated, string killer, int now)
	{
		DAFDMFight fight = Find(defeated, killer, now);
		int hits;
		float damage;
		if (fight && defeated == fight.a)
		{
			hits = fight.aHits;
			damage = fight.aDamage;
		}
		else if (fight)
		{
			hits = fight.bHits;
			damage = fight.bDamage;
		}
		if (!hits)
			return "You landed no hits on your killer.";
		if (hits == 1)
			return string.Format("You landed 1 hit for %1 damage on your killer.", Math.Round(damage));
		return string.Format("You landed %1 hits for %2 damage on your killer.", hits, Math.Round(damage));
	}

	void Forget(string id)
	{
		for (int i = m_Fights.Count() - 1; i >= 0; i--)
		{
			if (m_Fights[i].a == id || m_Fights[i].b == id)
				m_Fights.Remove(i);
		}
	}
}
