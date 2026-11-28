class DAFDMLoadoutItemConfig
{
	string type;
	int quickbarSlot = -1;
}

class DAFDMLoadoutWeaponConfig
{
	string type;
	int quickbarSlot = -1;
	ref TStringArray fallbackTypes = new TStringArray();
	ref TStringArray attachments = new TStringArray();
	ref TStringArray loadedMagazines = new TStringArray();
	ref TStringArray spareMagazines = new TStringArray();
}

class DAFDMWeaponPoolConfig
{
	string name;
	int weight = 1;
	ref TStringArray variants = {};
	ref array<ref TStringArray> attachments = {};
	ref TStringArray accessories = {};
}

class DAFDMLoadoutEntryConfig
{
	string name;
	int weight = 1;
	ref DAFDMLoadoutWeaponConfig primary;
	ref DAFDMLoadoutWeaponConfig secondary;
	ref array<ref TStringArray> outfit = new array<ref TStringArray>();
	ref array<ref DAFDMWeaponPoolConfig> primaryWeapons = new array<ref DAFDMWeaponPoolConfig>();
	ref array<ref DAFDMWeaponPoolConfig> secondaryWeapons = new array<ref DAFDMWeaponPoolConfig>();
	ref array<ref DAFDMLoadoutItemConfig> items = new array<ref DAFDMLoadoutItemConfig>();
}

class DAFDMLoadoutPoolConfig
{
	string name;
	ref array<ref DAFDMLoadoutEntryConfig> entries = new array<ref DAFDMLoadoutEntryConfig>();
	ref array<ref DAFDMLoadoutWeaponConfig> gunGameWeapons = new array<ref DAFDMLoadoutWeaponConfig>();
}

class DAFDMLoadoutShuffleBag
{
	string key;
	ref array<ref DAFDMLoadoutEntryConfig> entries = new array<ref DAFDMLoadoutEntryConfig>();

	void DAFDMLoadoutShuffleBag(string bagKey)
	{
		key = bagKey;
	}
}

class DAFDMLoadoutRegistry
{
	private ref array<ref DAFDMLoadoutPoolConfig> m_Pools = new array<ref DAFDMLoadoutPoolConfig>();
	private ref array<ref DAFDMLoadoutShuffleBag> m_ShuffleBags = new array<ref DAFDMLoadoutShuffleBag>();

	bool Load()
	{
		bool loadedSuccessfully = true;
		if (!FileExist(DAFDMFilenames.DIRECTORY))
			MakeDirectory(DAFDMFilenames.DIRECTORY);

		if (FileExist(DAFDMFilenames.LOADOUTS_JSON))
		{
			array<ref DAFDMLoadoutPoolConfig> loadedPools = new array<ref DAFDMLoadoutPoolConfig>();
			string loadError;
			if (!JsonFileLoader<ref array<ref DAFDMLoadoutPoolConfig>>.LoadFile(DAFDMFilenames.LOADOUTS_JSON, loadedPools, loadError))
			{
				loadedSuccessfully = false;
				Print("DAFDeathmatch: loadout reload failed; keeping the last usable registry. " + loadError);
			}
			else if (loadedPools.Count() == 0)
			{
				loadedSuccessfully = false;
				Print("DAFDeathmatch: loadout reload produced no pools; keeping the last usable registry");
			}
			else
			{
				m_Pools = loadedPools;
				m_ShuffleBags.Clear();
			}
		}
		else
		{
			FillDefaults();
			JsonFileLoader<ref array<ref DAFDMLoadoutPoolConfig>>.JsonSaveFile(DAFDMFilenames.LOADOUTS_JSON, m_Pools);
		}

		if (m_Pools.Count() == 0)
			FillDefaults();

		PrintFormat("DAFDeathmatch: loaded %1 loadout pools", m_Pools.Count());
		return loadedSuccessfully;
	}

	DAFDMLoadoutEntryConfig PickEntry(string poolName, string playerId, string lastEntryName, string lastPrimaryType = "", string lastSecondaryType = "")
	{
		DAFDMLoadoutPoolConfig pool = GetPool(poolName);
		if (!pool || pool.entries.Count() == 0)
			pool = GetPool("normal");

		if (!pool || pool.entries.Count() == 0)
			return null;

		DAFDMLoadoutEntryConfig picked = DrawFromShuffleBag(pool, playerId, lastEntryName);

		ResolveWeaponPools(picked, lastPrimaryType, lastSecondaryType);
		return picked;
	}

	DAFDMLoadoutEntryConfig RollDuelKit(string poolName)
	{
		DAFDMLoadoutEntryConfig entry = PickEntry(poolName, "duel", "");
		if (!entry)
			return null;
		DAFDMLoadoutEntryConfig kit = new DAFDMLoadoutEntryConfig();
		kit.name = entry.name;
		kit.primary = entry.primary;
		kit.secondary = entry.secondary;
		kit.items = entry.items;
		foreach (TStringArray choices: entry.outfit)
		{
			if (choices && choices.Count() > 0)
				kit.outfit.Insert(MakeChoices(choices.GetRandomElement()));
		}
		return kit;
	}

	private DAFDMLoadoutEntryConfig DrawFromShuffleBag(DAFDMLoadoutPoolConfig pool, string playerId, string lastEntryName)
	{
		string key = playerId + "|" + pool.name;
		DAFDMLoadoutShuffleBag bag = GetShuffleBag(key);
		if (!bag)
		{
			bag = new DAFDMLoadoutShuffleBag(key);
			m_ShuffleBags.Insert(bag);
		}

		if (bag.entries.Count() == 0)
			RefillShuffleBag(bag, pool);

		if (bag.entries.Count() == 0)
			return null;

		int pickedIndex = bag.entries.Count() - 1;
		if (bag.entries[pickedIndex].name == lastEntryName && bag.entries.Count() > 1)
		{
			for (int i = bag.entries.Count() - 2; i >= 0; i--)
			{
				if (bag.entries[i] && bag.entries[i].name != lastEntryName)
				{
					pickedIndex = i;
					break;
				}
			}
		}

		DAFDMLoadoutEntryConfig picked = bag.entries[pickedIndex];
		bag.entries.Remove(pickedIndex);
		return picked;
	}

	private DAFDMLoadoutShuffleBag GetShuffleBag(string key)
	{
		foreach (DAFDMLoadoutShuffleBag bag: m_ShuffleBags)
		{
			if (bag && bag.key == key)
				return bag;
		}

		return null;
	}

	private void RefillShuffleBag(DAFDMLoadoutShuffleBag bag, DAFDMLoadoutPoolConfig pool)
	{
		foreach (DAFDMLoadoutEntryConfig entry: pool.entries)
		{
			if (!entry || entry.weight <= 0)
				continue;

			int copies = Math.Min(entry.weight, 1000);
			for (int copy = 0; copy < copies; copy++)
				bag.entries.Insert(entry);
		}

		for (int i = bag.entries.Count() - 1; i > 0; i--)
		{
			int swapIndex = Math.RandomInt(0, i + 1);
			DAFDMLoadoutEntryConfig current = bag.entries[i];
			bag.entries[i] = bag.entries[swapIndex];
			bag.entries[swapIndex] = current;
		}
	}

	DAFDMLoadoutPoolConfig GetPool(string name)
	{
		foreach (DAFDMLoadoutPoolConfig pool: m_Pools)
		{
			if (pool && pool.name == name)
				return pool;
		}

		return null;
	}

	int Count()
	{
		return m_Pools.Count();
	}

	array<ref DAFDMLoadoutPoolConfig> GetAll()
	{
		return m_Pools;
	}

	DAFDMLoadoutWeaponConfig GetGunGameWeapon(string poolName, int level)
	{
		DAFDMLoadoutPoolConfig pool = GetPool(poolName);
		if (!pool || !pool.gunGameWeapons || level < 0 || level >= pool.gunGameWeapons.Count())
			return null;

		return pool.gunGameWeapons[level];
	}

	int GetGunGameWeaponCount(string poolName)
	{
		DAFDMLoadoutPoolConfig pool = GetPool(poolName);
		if (!pool || !pool.gunGameWeapons)
			return 0;

		return pool.gunGameWeapons.Count();
	}

	private DAFDMLoadoutEntryConfig PickWeighted(DAFDMLoadoutPoolConfig pool)
	{
		int total = 0;
		foreach (DAFDMLoadoutEntryConfig entry: pool.entries)
		{
			if (entry && entry.weight > 0)
				total += entry.weight;
		}
		if (total <= 0)
			return null;

		int roll = Math.RandomInt(0, total);
		int cursor = 0;
		foreach (DAFDMLoadoutEntryConfig candidate: pool.entries)
		{
			if (!candidate || candidate.weight <= 0)
				continue;

			cursor += candidate.weight;
			if (roll < cursor)
				return candidate;
		}

		return pool.entries[0];
	}

	private void FillDefaults()
	{
		m_Pools.Clear();
		m_ShuffleBags.Clear();
		m_Pools.Insert(MakePool("normal", "M4A1", "M4_RISHndgrd", "M4_MPBttstck", "ACOGOptic", "Mag_STANAG_30Rnd", "Glock19", "Mag_Glock_15Rnd"));
		m_Pools.Insert(MakePool("snipers", "Winchester70", "", "", "HuntingOptic", "Ammo_308Win", "Glock19", "Mag_Glock_15Rnd"));
		m_Pools.Insert(MakePool("freshies", "Mosin9130", "", "", "", "Ammo_762x54", "MKII", "Mag_MKII_10Rnd"));
		m_Pools.Insert(MakePool("juiced", "AKM", "AK_PlasticHndgrd", "AK_PlasticBttstck", "PSO1Optic", "Mag_AKM_30Rnd", "Deagle", "Mag_Deagle_9rnd"));
		m_Pools.Insert(MakeGunGamePool());
	}

	private DAFDMLoadoutPoolConfig MakeGunGamePool()
	{
		DAFDMLoadoutPoolConfig pool = MakePool("gungame", "Glock19", "", "", "", "Mag_Glock_15Rnd", "", "");
		pool.gunGameWeapons.Insert(MakeWeapon("Glock19", 0, "", "", "", "Mag_Glock_15Rnd"));
		pool.gunGameWeapons.Insert(MakeWeapon("CZ61", 0, "", "", "", "Mag_CZ61_20Rnd"));
		pool.gunGameWeapons.Insert(MakeWeapon("MP5K", 0, "MP5_PlasticHndgrd", "MP5k_StockBttstck", "", "Mag_MP5_30Rnd"));
		pool.gunGameWeapons.Insert(MakeWeapon("Mp133Shotgun", 0, "", "", "", "Ammo_12gaPellets"));
		pool.gunGameWeapons.Insert(MakeWeapon("AKS74U", 0, "", "", "", "Mag_AK74_30Rnd"));
		pool.gunGameWeapons.Insert(MakeWeapon("M4A1", 0, "M4_RISHndgrd", "M4_MPBttstck", "ACOGOptic", "Mag_STANAG_30Rnd"));
		pool.gunGameWeapons.Insert(MakeWeapon("Winchester70", 0, "", "", "HuntingOptic", "Ammo_308Win"));
		pool.gunGameWeapons.Insert(MakeWeapon("Deagle", 0, "", "", "", "Mag_Deagle_9rnd"));
		pool.gunGameWeapons.Insert(MakeWeapon("Mosin9130", 0, "", "", "", "Ammo_762x54"));
		pool.gunGameWeapons.Insert(MakeWeapon("MKII", 0, "", "", "", "Mag_MKII_10Rnd"));
		return pool;
	}

	private void ResolveWeaponPools(DAFDMLoadoutEntryConfig entry, string lastPrimaryType, string lastSecondaryType)
	{
		if (!entry)
			return;

		if (entry.primaryWeapons && entry.primaryWeapons.Count() > 0)
			entry.primary = ResolveWeaponFromPool(entry.primaryWeapons, 0, lastPrimaryType);

		if (entry.secondaryWeapons && entry.secondaryWeapons.Count() > 0)
			entry.secondary = ResolveWeaponFromPool(entry.secondaryWeapons, 1, lastSecondaryType);
	}

	private DAFDMWeaponPoolConfig PickWeightedWeapon(array<ref DAFDMWeaponPoolConfig> weapons)
	{
		int total = 0;
		foreach (DAFDMWeaponPoolConfig weapon: weapons)
		{
			if (weapon && weapon.weight > 0 && weapon.variants && weapon.variants.Count() > 0)
				total += weapon.weight;
		}

		if (total <= 0)
			return null;

		int roll = Math.RandomInt(0, total);
		int cursor = 0;
		foreach (DAFDMWeaponPoolConfig candidate: weapons)
		{
			if (!candidate || candidate.weight <= 0 || !candidate.variants || candidate.variants.Count() == 0)
				continue;

			cursor += candidate.weight;
			if (roll < cursor)
				return candidate;
		}

		return null;
	}

	private DAFDMLoadoutWeaponConfig ResolveWeaponFromPool(array<ref DAFDMWeaponPoolConfig> weapons, int quickbarSlot, string lastType)
	{
		DAFDMLoadoutWeaponConfig weapon = ResolveWeapon(PickWeightedWeapon(weapons), quickbarSlot, lastType);
		if (weapon && weapon.type == lastType && HasAlternativeWeaponType(weapons, lastType))
		{
			DAFDMLoadoutWeaponConfig rerolled = ResolveWeapon(PickWeightedWeapon(weapons), quickbarSlot, lastType);
			if (rerolled)
				weapon = rerolled;
		}

		return weapon;
	}

	private DAFDMLoadoutWeaponConfig ResolveWeapon(DAFDMWeaponPoolConfig poolWeapon, int quickbarSlot, string lastType)
	{
		if (!poolWeapon || !poolWeapon.variants || poolWeapon.variants.Count() == 0)
			return null;

		DAFDMLoadoutWeaponConfig weapon = new DAFDMLoadoutWeaponConfig();
		weapon.type = PickWeaponVariant(poolWeapon.variants, lastType);
		weapon.quickbarSlot = quickbarSlot;
		foreach (string variant: poolWeapon.variants)
		{
			if (variant != weapon.type)
				weapon.fallbackTypes.Insert(variant);
		}

		foreach (TStringArray attachmentChoices: poolWeapon.attachments)
		{
			if (attachmentChoices && attachmentChoices.Count() > 0)
				weapon.attachments.Insert(attachmentChoices.GetRandomElement());
		}

		bool loaded = false;
		foreach (string accessory: poolWeapon.accessories)
		{
			if (accessory == "")
				continue;

			if (!loaded)
			{
				weapon.loadedMagazines.Insert(accessory);
				loaded = true;
			}
			else
			{
				weapon.spareMagazines.Insert(accessory);
			}
		}

		return weapon;
	}

	private string PickWeaponVariant(TStringArray variants, string lastType)
	{
		if (!variants || variants.Count() == 0)
			return "";

		string picked = variants.GetRandomElement();
		if (picked == lastType && variants.Count() > 1)
			picked = variants.GetRandomElement();

		return picked;
	}

	private bool HasAlternativeWeaponType(array<ref DAFDMWeaponPoolConfig> weapons, string lastType)
	{
		if (!weapons || lastType == "")
			return false;

		foreach (DAFDMWeaponPoolConfig weaponPool: weapons)
		{
			if (!weaponPool || !weaponPool.variants)
				continue;

			foreach (string variant: weaponPool.variants)
			{
				if (variant != "" && variant != lastType)
					return true;
			}
		}

		return false;
	}

	private DAFDMLoadoutPoolConfig MakePool(string poolName, string primaryType, string attachment1, string attachment2, string optic, string primaryMag, string secondaryType, string secondaryMag)
	{
		DAFDMLoadoutPoolConfig pool = new DAFDMLoadoutPoolConfig();
		pool.name = poolName;

		DAFDMLoadoutEntryConfig entry = new DAFDMLoadoutEntryConfig();
		entry.name = poolName + "-default";
		entry.weight = 1;
		entry.primary = MakeWeapon(primaryType, 0, attachment1, attachment2, optic, primaryMag);
		entry.secondary = MakeWeapon(secondaryType, 1, "", "", "", secondaryMag);
		entry.outfit.Insert(MakeChoices("BDUJacket"));
		entry.outfit.Insert(MakeChoices("BDUPants"));
		entry.outfit.Insert(MakeChoices("AthleticShoes_Black"));
		entry.outfit.Insert(MakeChoices("PressVest_Blue"));
		entry.items.Insert(MakeItem("CombatKnife", 2));
		entry.items.Insert(MakeItem("Morphine", 3));
		entry.items.Insert(MakeItem("BandageDressing", 4));
		entry.items.Insert(MakeItem("SalineBagIV", 5));
		pool.entries.Insert(entry);
		return pool;
	}

	private DAFDMLoadoutWeaponConfig MakeWeapon(string type, int quickbarSlot, string attachment1, string attachment2, string attachment3, string magazine)
	{
		DAFDMLoadoutWeaponConfig weapon = new DAFDMLoadoutWeaponConfig();
		weapon.type = type;
		weapon.quickbarSlot = quickbarSlot;

		if (attachment1 != "")
			weapon.attachments.Insert(attachment1);
		if (attachment2 != "")
			weapon.attachments.Insert(attachment2);
		if (attachment3 != "")
			weapon.attachments.Insert(attachment3);

		if (magazine != "")
		{
			weapon.loadedMagazines.Insert(magazine);
			weapon.spareMagazines.Insert(magazine);
		}

		return weapon;
	}

	private DAFDMLoadoutItemConfig MakeItem(string type, int quickbarSlot)
	{
		DAFDMLoadoutItemConfig item = new DAFDMLoadoutItemConfig();
		item.type = type;
		item.quickbarSlot = quickbarSlot;
		return item;
	}

	private TStringArray MakeChoices(string type)
	{
		TStringArray choices = new TStringArray();
		choices.Insert(type);
		return choices;
	}
}
