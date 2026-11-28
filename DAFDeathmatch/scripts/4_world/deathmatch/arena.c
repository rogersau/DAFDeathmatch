enum DAFDMArenaPositionStatus
{
	INSIDE,
	TAKING_DAMAGE,
	INSTANT_KILL
}

class DAFDMPropConfig
{
	string type;
	ref array<float> position = new array<float>();
	ref array<float> orientation = new array<float>();
}

class DAFDMArenaConfig
{
	string name;
	ref array<float> center = new array<float>();
	float radius = 250;
	bool rectangular = false;
	float xSize = 0;
	float zSize = 0;
	int minimumPlayers = 0;
	int maximumPlayers = 0;
	ref array<ref array<float>> playerSpawns = new array<ref array<float>>();
	bool disableWalls = false;
	bool underground = false;
	ref array<ref DAFDMPropConfig> props = new array<ref DAFDMPropConfig>();
}

class DAFDMArena
{
	string m_Name;
	vector m_Center;
	float m_Radius;
	bool m_Rectangular;
	float m_XSize;
	float m_ZSize;
	int m_MinimumPlayers;
	int m_MaximumPlayers;
	ref array<vector> m_PlayerSpawns;
	bool m_DisableWalls;
	bool m_Underground;
	ref array<ref DAFDMPropConfig> m_Props;

	void DAFDMArena(string name, vector center, float radius, bool rectangular = false, float xSize = 0, float zSize = 0, int minimumPlayers = 0, int maximumPlayers = 0)
	{
		m_Name = name;
		m_Center = center;
		m_Radius = radius;
		m_Rectangular = rectangular;
		m_XSize = xSize;
		m_ZSize = zSize;
		m_MinimumPlayers = minimumPlayers;
		m_MaximumPlayers = maximumPlayers;
		m_PlayerSpawns = new array<vector>();
		m_DisableWalls = false;
		m_Props = new array<ref DAFDMPropConfig>();
	}

	string GetName()
	{
		return m_Name;
	}

	vector GetCenter()
	{
		return m_Center;
	}

	float GetRadius()
	{
		return m_Radius;
	}

	bool IsRectangular()
	{
		return m_Rectangular;
	}

	bool HasValidGeometry()
	{
		if (m_Underground && m_PlayerSpawns.Count() == 0)
			return false;
		if (m_Rectangular)
			return m_XSize > 0 && m_ZSize > 0;

		return m_Radius > 0;
	}

	float GetXSize()
	{
		return m_XSize;
	}

	float GetZSize()
	{
		return m_ZSize;
	}

	int GetMinimumPlayers()
	{
		return m_MinimumPlayers;
	}

	int GetMaximumPlayers()
	{
		return m_MaximumPlayers;
	}

	bool FitsPlayerCount(int playerCount)
	{
		if (m_MinimumPlayers > 0 && playerCount < m_MinimumPlayers)
			return false;

		if (m_MaximumPlayers > 0 && playerCount > m_MaximumPlayers)
			return false;

		return true;
	}

	bool IsOverMaximumPlayers(int playerCount)
	{
		return m_MaximumPlayers > 0 && playerCount > m_MaximumPlayers;
	}

	bool ContainsPosition(vector position, float margin = 0)
	{
		if (margin < 0)
			margin = 0;

		if (m_Rectangular)
		{
			float halfX = Math.Max(0, (m_XSize * 0.5) - margin);
			float halfZ = Math.Max(0, (m_ZSize * 0.5) - margin);
			return position[0] >= m_Center[0] - halfX && position[0] <= m_Center[0] + halfX && position[2] >= m_Center[2] - halfZ && position[2] <= m_Center[2] + halfZ;
		}

		return DistanceFromCenter(position) <= Math.Max(0, m_Radius - margin);
	}

	float DistanceFromCenter(vector position)
	{
		return vector.Distance(Vector(m_Center[0], 0, m_Center[2]), Vector(position[0], 0, position[2]));
	}

	DAFDMArenaPositionStatus GetPositionStatus(PlayerBase player, float killDistance)
	{
		if (!player)
			return DAFDMArenaPositionStatus.INSIDE;

		if (killDistance < 0)
			killDistance = 0;

		vector position = player.GetPosition();
		if (m_Rectangular)
		{
			float halfX = m_XSize * 0.5;
			float halfZ = m_ZSize * 0.5;
			float minX = m_Center[0] - halfX;
			float maxX = m_Center[0] + halfX;
			float minZ = m_Center[2] - halfZ;
			float maxZ = m_Center[2] + halfZ;

			if (position[0] < (minX - killDistance) || position[0] > (maxX + killDistance) || position[2] < (minZ - killDistance) || position[2] > (maxZ + killDistance))
				return DAFDMArenaPositionStatus.INSTANT_KILL;

			if (position[0] < minX || position[0] > maxX || position[2] < minZ || position[2] > maxZ)
				return DAFDMArenaPositionStatus.TAKING_DAMAGE;

			return DAFDMArenaPositionStatus.INSIDE;
		}

		float distance = DistanceFromCenter(position);
		if (distance > (m_Radius + killDistance))
			return DAFDMArenaPositionStatus.INSTANT_KILL;

		if (distance > m_Radius)
			return DAFDMArenaPositionStatus.TAKING_DAMAGE;

		return DAFDMArenaPositionStatus.INSIDE;
	}

	vector GetRandomPlayerSpawn()
	{
		if (m_PlayerSpawns.Count() == 0)
			return SnapToGround(m_Center);

		return PrepareConfiguredSpawn(m_PlayerSpawns.GetRandomElement());
	}

	array<vector> GetPlayerSpawns()
	{
		return m_PlayerSpawns;
	}

	vector GetRandomGroundPosition(float boundaryMargin = 0)
	{
		float x;
		float z;
		if (m_Rectangular)
		{
			float halfX = Math.Max(0, (m_XSize * 0.5) - boundaryMargin);
			float halfZ = Math.Max(0, (m_ZSize * 0.5) - boundaryMargin);
			x = m_Center[0] + Math.RandomFloatInclusive(-halfX, halfX);
			z = m_Center[2] + Math.RandomFloatInclusive(-halfZ, halfZ);
		}
		else
		{
			float usableRadius = Math.Max(0, m_Radius - boundaryMargin);
			float angle = Math.RandomFloatInclusive(0, Math.PI2);
			float distance = Math.Sqrt(Math.RandomFloatInclusive(0, 1)) * usableRadius;
			x = m_Center[0] + (Math.Cos(angle) * distance);
			z = m_Center[2] + (Math.Sin(angle) * distance);
		}

		return SnapToGround(Vector(x, 0, z));
	}

	void FaceCenter(PlayerBase player)
	{
		if (!player)
			return;

		vector inward = m_Center - player.GetPosition();
		inward[1] = 0;
		if (inward.LengthSq() > 0.01)
			player.SetDirection(inward.Normalized());
	}

	static vector SnapToGround(vector position)
	{
		position[1] = GetGame().SurfaceY(position[0], position[2]);
		return position;
	}

	static vector PrepareConfiguredSpawn(vector position)
	{
		// Authored spawns may be on roofs, platforms, or upper floors. Their
		// non-zero elevation is authoritative. Zero remains the explicit
		// terrain-height sentinel used by the generated default configuration.
		if (Math.AbsFloat(position[1]) < 0.01)
			position = SnapToGround(position);
		return position + "0 0.1 0";
	}

	void DisableWalls()
	{
		m_DisableWalls = true;
	}

	bool IsWallsDisabled()
	{
		return m_DisableWalls;
	}

	void Prepare(array<Object> objects)
	{
		foreach (DAFDMPropConfig entry : m_Props)
		{
			if (!entry || entry.type == "")
				continue;
			Object spawned = GetGame().CreateObjectEx(entry.type, VectorFromArray(entry.position), ECE_PLACE_ON_SURFACE);
			if (!spawned)
				continue;
			spawned.SetOrientation(VectorFromArray(entry.orientation));
			objects.Insert(spawned);
		}
	}

	void WarningSounds(float distance = 500)
	{
		float extent = m_Radius;
		if (m_Rectangular)
			extent = 0.5 * Math.Sqrt(m_XSize * m_XSize + m_ZSize * m_ZSize);
		float bearing = Math.RandomFloat(0, Math.PI2);
		vector offset = Vector(Math.Cos(bearing), 0, Math.Sin(bearing)) * (extent + distance);
		DAFRPC.SendArtilleryWarning(SnapToGround(m_Center + offset));
	}

	// Each panel sits at the midpoint of a chord. Dividing each edge evenly
	// closes the seam on perimeters that aren't multiples of the panel length.
	private void AddPanel(array<Object> enclosure, string type, vector start, vector finish)
	{
		vector midpoint = SnapToGround((start + finish) * 0.5);
		float depth = GetGame().GetWaterDepth(midpoint);
		midpoint[1] = midpoint[1] + Math.Max(0, depth - 0.75);
		Object segment = GetGame().CreateObjectEx(type, midpoint, ECE_KEEPHEIGHT);
		if (!segment)
			return;

		vector heading = (finish - start).VectorToAngles();
		segment.SetOrientation(Vector(heading[0] - 90, 0, 0));
		enclosure.Insert(segment);
	}

	private void LineEdge(array<Object> enclosure, string type, vector start, vector finish)
	{
		int count = Math.Max(1, Math.Ceil(vector.Distance(start, finish) / 20.0));
		vector step = (finish - start) * (1.0 / count);
		vector here = start;
		for (int panel = 0; panel < count; panel++)
		{
			vector endPoint = here + step;
			AddPanel(enclosure, type, here, endPoint);
			here = endPoint;
		}
	}

	void Enclose(array<Object> enclosure, string wallType)
	{
		if (m_DisableWalls)
			return;

		if (m_Rectangular)
		{
			vector east = Vector(m_XSize, 0, 0);
			vector north = Vector(0, 0, m_ZSize);
			vector corner = m_Center - (east + north) * 0.5;
			LineEdge(enclosure, wallType, corner, corner + east);
			LineEdge(enclosure, wallType, corner + east, corner + east + north);
			LineEdge(enclosure, wallType, corner + east + north, corner + north);
			LineEdge(enclosure, wallType, corner + north, corner);
			return;
		}

		int sides = Math.Max(3, Math.Ceil(m_Radius * Math.PI2 / 20.0));
		vector last = m_Center + Vector(0, 0, m_Radius);
		for (int side = 1; side <= sides; side++)
		{
			float theta = side * Math.PI2 / sides;
			vector next = m_Center + Vector(-Math.Sin(theta), 0, Math.Cos(theta)) * m_Radius;
			AddPanel(enclosure, wallType, last, next);
			last = next;
		}
	}

	static DAFDMArena FromConfig(DAFDMArenaConfig config)
	{
		if (!config)
			return null;

		float radius = config.radius;
		if (radius <= 0)
			radius = Math.Sqrt((config.xSize * config.xSize) + (config.zSize * config.zSize)) * 0.5;

		DAFDMArena arena = new DAFDMArena(config.name, VectorFromArray(config.center), radius, config.rectangular, config.xSize, config.zSize, config.minimumPlayers, config.maximumPlayers);
		arena.m_Underground = config.underground;

		if (!config.playerSpawns)
			config.playerSpawns = new array<ref array<float>>();
		if (!config.props)
			config.props = new array<ref DAFDMPropConfig>();

		foreach (array<float> spawn: config.playerSpawns)
		{
			vector position = VectorFromArray(spawn);
			if (config.underground && Math.AbsFloat(position[1]) < 0.01)
			{
				PrintFormat("DAFDeathmatch config warning: underground arena '%1' ignored a spawn without a floor height", config.name);
				continue;
			}
			if (!arena.ContainsPosition(position))
			{
				PrintFormat("DAFDeathmatch config warning: arena '%1' ignored spawn outside its geometry at %2", config.name, position.ToString(true));
				continue;
			}

			bool duplicate = false;
			foreach (vector existing: arena.m_PlayerSpawns)
			{
				if (vector.Distance(existing, position) <= 1.0)
				{
					duplicate = true;
					break;
				}
			}
			if (duplicate)
			{
				PrintFormat("DAFDeathmatch config warning: arena '%1' ignored duplicate spawn at %2", config.name, position.ToString(true));
				continue;
			}

			arena.m_PlayerSpawns.Insert(position);
		}

		if (config.disableWalls || config.underground)
			arena.DisableWalls();

		arena.m_Props = config.props;

		return arena;
	}

	static vector VectorFromArray(array<float> values)
	{
		if (!values || values.Count() < 3)
			return "0 0 0";

		return Vector(values[0], values[1], values[2]);
	}
}

class DAFDMArenaRegistry
{
	private ref array<ref DAFDMArena> m_Arenas = new array<ref DAFDMArena>();

	bool Load()
	{
		array<ref DAFDMArenaConfig> configs = new array<ref DAFDMArenaConfig>();

		if (!FileExist(DAFDMFilenames.DIRECTORY))
			MakeDirectory(DAFDMFilenames.DIRECTORY);

		if (FileExist(DAFDMFilenames.ARENAS_JSON))
		{
			string loadError;
			if (!JsonFileLoader<ref array<ref DAFDMArenaConfig>>.LoadFile(DAFDMFilenames.ARENAS_JSON, configs, loadError))
			{
				Print("DAFDeathmatch: arena reload failed; keeping the last usable registry. " + loadError);
				return false;
			}
		}
		else
		{
			FillDefaultArenaConfigs(configs);
			JsonFileLoader<ref array<ref DAFDMArenaConfig>>.JsonSaveFile(DAFDMFilenames.ARENAS_JSON, configs);
		}

		array<ref DAFDMArena> loadedArenas = new array<ref DAFDMArena>();
		foreach (DAFDMArenaConfig config: configs)
		{
			if (config && config.name != "")
			{
				DAFDMArena arena = DAFDMArena.FromConfig(config);
				if (arena && arena.HasValidGeometry())
					loadedArenas.Insert(arena);
				else
					PrintFormat("DAFDeathmatch: skipped arena %1 because its geometry is invalid", config.name);
			}
		}

		if (loadedArenas.Count() == 0)
		{
			Print("DAFDeathmatch: arena reload produced no usable arenas; keeping the last usable registry");
			return false;
		}

		m_Arenas = loadedArenas;

		PrintFormat("DAFDeathmatch: loaded %1 arenas", m_Arenas.Count());
		return true;
	}

	DAFDMArena PickArena(DAFDMSettings settings, int playerCount = 0)
	{
		if (m_Arenas.Count() == 0)
			return null;

		if (settings)
		{
			array<ref DAFDMArena> rotation = new array<ref DAFDMArena>();
			foreach (string arenaName: settings.arenaRotation)
			{
				DAFDMArena arena = GetByName(arenaName);
				if (arena && !IsExcluded(settings, arena.GetName()) && arena.FitsPlayerCount(playerCount))
					rotation.Insert(arena);
			}

			if (rotation.Count() > 0)
				return rotation.GetRandomElement();
		}

		array<ref DAFDMArena> allowed = new array<ref DAFDMArena>();
		foreach (DAFDMArena candidate: m_Arenas)
		{
			if (candidate && (!settings || !IsExcluded(settings, candidate.GetName())) && candidate.FitsPlayerCount(playerCount))
				allowed.Insert(candidate);
		}

		if (allowed.Count() > 0)
			return allowed.GetRandomElement();

		return null;
	}

	DAFDMArena PickArenaForRound(DAFDMSettings settings, DAFDMRoundTypeConfig roundType, int playerCount = 0)
	{
		if (m_Arenas.Count() == 0)
			return null;

		if (roundType && roundType.arenaNames && roundType.arenaNames.Count() > 0)
		{
			array<ref DAFDMArena> allowed = new array<ref DAFDMArena>();
			foreach (string allowedName: roundType.arenaNames)
			{
				DAFDMArena allowedArena = GetByName(allowedName);
				if (allowedArena && (!settings || !IsExcluded(settings, allowedArena.GetName())) && allowedArena.FitsPlayerCount(playerCount))
					allowed.Insert(allowedArena);
			}

			if (allowed.Count() > 0)
				return allowed.GetRandomElement();

			return null;
		}

		return PickArena(settings, playerCount);
	}

	bool HasArenaForPlayerCount(DAFDMSettings settings, DAFDMRoundTypeConfig roundType, int playerCount)
	{
		if (m_Arenas.Count() == 0)
			return false;

		if (roundType && roundType.arenaNames && roundType.arenaNames.Count() > 0)
		{
			foreach (string allowedName: roundType.arenaNames)
			{
				DAFDMArena allowedArena = GetByName(allowedName);
				if (allowedArena && (!settings || !IsExcluded(settings, allowedArena.GetName())) && allowedArena.FitsPlayerCount(playerCount))
					return true;
			}

			return false;
		}

		foreach (DAFDMArena candidate: m_Arenas)
		{
			if (candidate && (!settings || !IsExcluded(settings, candidate.GetName())) && candidate.FitsPlayerCount(playerCount))
				return true;
		}

		return false;
	}

	bool IsArenaEligibleForRound(DAFDMSettings settings, DAFDMRoundTypeConfig roundType, DAFDMArena arena, int playerCount)
	{
		if (!arena || IsExcluded(settings, arena.GetName()) || !arena.FitsPlayerCount(playerCount))
			return false;

		if (!roundType || !roundType.arenaNames || roundType.arenaNames.Count() == 0)
			return true;

		string arenaName = arena.GetName();
		arenaName.ToLower();
		foreach (string allowedName: roundType.arenaNames)
		{
			allowedName.ToLower();
			if (allowedName == arenaName)
				return true;
		}

		return false;
	}

	DAFDMArena GetByName(string name)
	{
		string requested = name;
		requested.ToLower();
		foreach (DAFDMArena arena: m_Arenas)
		{
			if (!arena)
				continue;

			string candidate = arena.GetName();
			candidate.ToLower();
			if (candidate == requested)
				return arena;
		}

		return null;
	}

	int Count()
	{
		return m_Arenas.Count();
	}

	array<ref DAFDMArena> GetAll()
	{
		return m_Arenas;
	}

	bool IsExcluded(DAFDMSettings settings, string arenaName)
	{
		return settings && settings.excludedArenas && settings.excludedArenas.Find(arenaName) >= 0;
	}

	private void FillDefaultArenaConfigs(array<ref DAFDMArenaConfig> configs)
	{
		if (DAFDMFilenames.IsNamalsk())
		{
			string rosterError;
			if (!JsonFileLoader<ref array<ref DAFDMArenaConfig>>.LoadFile(DAFDMFilenames.NAMALSK_ROSTER_JSON, configs, rosterError))
				Print("DAFDeathmatch: failed to load Namalsk rotation: " + rosterError);

			DAFDMArenaConfig a3 = new DAFDMArenaConfig();
			string error;
			if (JsonFileLoader<DAFDMArenaConfig>.LoadFile(DAFDMFilenames.NAMALSK_A3_JSON, a3, error))
				configs.Insert(a3);
			else
				Print("DAFDeathmatch: failed to load bundled Namalsk A3 arena: " + error);
			if (configs.Count() > 0)
				return;
		}

		DAFDMArenaConfig config = new DAFDMArenaConfig();
		config.name = "default";
		config.center.Insert(7500);
		config.center.Insert(0);
		config.center.Insert(7500);
		config.radius = 250;

		array<float> spawn = new array<float>();
		spawn.Insert(7500);
		spawn.Insert(0);
		spawn.Insert(7500);
		config.playerSpawns.Insert(spawn);

		array<float> secondSpawn = {7550, 0, 7500};
		config.playerSpawns.Insert(secondSpawn);

		configs.Insert(config);
	}
}
