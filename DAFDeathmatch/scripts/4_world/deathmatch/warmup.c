/**
 * DAFDMLowPopWarmup owns the low-population warmup modifier.
 *
 * Extracted from the DAFDeathmatch god class. Previously four state fields
 * (m_WarmupActive, m_WarmupTickStarted, m_WarmupActivationDueTime,
 * m_WarmupInfected) and ~300 lines of warmup logic lived in the manager
 * beside death drops, loadouts, and arena walls.
 *
 * Warmup is a server-owned round modifier, not a separate round mode
 * (CONTEXT.md "Low-Pop Warmup"). Normal rounds keep running; this module
 * adds target-practice helpers (non-damaging infected, unlimited ammo) while
 * population is too low for real PvP.
 *
 * It owns its state and mutates the world (spawns/culls infected, refills
 * magazines). Round state it needs (active arena, round-active flag, player
 * count) is passed in per call so the module has no back-reference into the
 * manager's round lifecycle. The HUD broadcast is deliberately NOT owned
 * here: Evaluate/Tick return whether state changed, and the manager decides
 * whether to push a HUD update. That keeps the broadcast seam in the manager.
 *
 * Test dummies never count as real players for anchor selection or ammo
 * refill; their ids are passed in via ignorePlayerIds.
 */
class DAFDMWarmupStrafeTarget
{
	ZombieBase infected;
	vector laneStart;
	vector laneEnd;
	int direction = 1;
}

class DAFDMLowPopWarmup
{
	private ref DAFDMSettings m_Settings;
	private bool m_Active = false;
	private bool m_TickStarted = false;
	private int m_ActivationDueTime = 0;
	private bool m_StrafeEnabled = false;
	private ref array<ZombieBase> m_Infected = new array<ZombieBase>();
	private ref array<ref DAFDMWarmupStrafeTarget> m_StrafeTargets = new array<ref DAFDMWarmupStrafeTarget>();

	void DAFDMLowPopWarmup(DAFDMSettings settings)
	{
		m_Settings = settings;
	}

	/** Start the recurring evaluation tick. Call once at server start. */
	void StartTick(DAFDeathmatch manager)
	{
		if (m_TickStarted)
			return;

		m_TickStarted = true;
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(manager.WarmupTick, m_Settings.warmupTickSeconds * 1000, true);
	}

	void RestartTick(DAFDeathmatch manager)
	{
		if (!manager)
			return;

		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(manager.WarmupTick);
		m_TickStarted = false;
		StartTick(manager);
	}

	void StopTick(DAFDeathmatch manager)
	{
		if (!manager)
			return;

		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(manager.WarmupTick);
		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).Remove(this.ApplyInfectedMovement);
		m_TickStarted = false;
		m_ActivationDueTime = 0;
		m_Active = false;
		Cleanup();
	}

	/**
	 * Recurring tick. Re-evaluates warmup state, then (if active and a round is
	 * running in an arena) maintains infected and refills ammo. Returns true
	 * when HUD-relevant state may have changed, so the caller can broadcast.
	 */
	bool Tick(int playerCount, bool roundActive, DAFDMArena arena, array<string> ignorePlayerIds, string source)
	{
		bool changed = Evaluate(playerCount, roundActive, arena, ignorePlayerIds, source);

		if (m_Active && roundActive && arena)
		{
			MaintainInfected(arena, ignorePlayerIds);
			MoveStrafingTargets(arena);
			RefillAmmo(ignorePlayerIds);
		}

		return changed;
	}

	/**
	 * Re-evaluate whether warmup should be active given the current player
	 * count. Activates immediately when crossing up out of low-pop is reversed;
	 * deactivates immediately when population rises above the threshold but only
	 * arms the activation timer (does not activate) when population drops.
	 * Returns true when active/pending state changed.
	 */
	bool Evaluate(int playerCount, bool roundActive, DAFDMArena arena, array<string> ignorePlayerIds, string source)
	{
		bool shouldWarmup = m_Settings.enableLowPopWarmup && playerCount > 0 && playerCount <= m_Settings.warmupPlayerThreshold;
		if (!shouldWarmup)
		{
			m_ActivationDueTime = 0;
			m_StrafeEnabled = false;
			if (m_Active)
			{
				Deactivate(source, playerCount);
				return true;
			}

			return false;
		}

		if (m_Active)
			return false;

		int now = GetGame().GetTime();
		if (m_ActivationDueTime <= 0)
		{
			m_ActivationDueTime = now + (m_Settings.warmupActivateDelaySeconds * 1000);
			PrintFormat("DAFDeathmatch: low-pop warmup pending source=%1 players=%2 delay=%3s", source, playerCount, m_Settings.warmupActivateDelaySeconds);
			return true;
		}

		if (now >= m_ActivationDueTime)
		{
			Activate(source, playerCount, arena, ignorePlayerIds);
			return true;
		}

		return false;
	}

	bool IsActive()
	{
		return m_Active;
	}

	bool IsPending()
	{
		return !m_Active && m_ActivationDueTime > 0;
	}

	bool IsStrafingEnabled()
	{
		return m_StrafeEnabled;
	}

	string GetTargetModeString()
	{
		if (m_StrafeEnabled)
			return "strafing";

		return "infected";
	}

	void SetStrafingEnabled(bool enabled, DAFDMArena arena, array<string> ignorePlayerIds)
	{
		if (m_StrafeEnabled == enabled)
			return;

		m_StrafeEnabled = enabled;
		Cleanup();

		if (m_Active && arena)
			MaintainInfected(arena, ignorePlayerIds);
	}

	bool ShouldBlockInfectedDamage(EntityAI source)
	{
		return m_Active && source && source.IsInherited(DayZInfected);
	}

	string GetStatusString()
	{
		if (m_Active)
			return "Warmup Mode";

		return "";
	}

	int GetActiveInfectedCount()
	{
		CullInfected();
		return m_Infected.Count();
	}

	/** Delete all warmup infected. Called at round end/cleanup. */
	void Cleanup()
	{
		for (int i = m_Infected.Count() - 1; i >= 0; i--)
		{
			ZombieBase infected = m_Infected[i];
			if (infected && !infected.ToDelete())
				GetGame().ObjectDelete(infected);
		}

		m_Infected.Clear();
		m_StrafeTargets.Clear();
	}

	private void Activate(string source, int playerCount, DAFDMArena arena, array<string> ignorePlayerIds)
	{
		if (m_Active)
			return;

		m_Active = true;
		m_ActivationDueTime = 0;
		PrintFormat("DAFDeathmatch: low-pop warmup activated source=%1 players=%2 threshold=%3", source, playerCount, m_Settings.warmupPlayerThreshold);
		MaintainInfected(arena, ignorePlayerIds);
		RefillAmmo(ignorePlayerIds);
	}

	private void Deactivate(string source, int playerCount)
	{
		if (!m_Active)
			return;

		m_Active = false;
		m_ActivationDueTime = 0;
		Cleanup();
		PrintFormat("DAFDeathmatch: low-pop warmup deactivated source=%1 players=%2 threshold=%3", source, playerCount, m_Settings.warmupPlayerThreshold);
	}

	private void MaintainInfected(DAFDMArena arena, array<string> ignorePlayerIds)
	{
		CullInfected();

		if (m_Settings.warmupInfectedTargetCount <= 0 || !arena || arena.m_Underground)
			return;

		while (m_Infected.Count() < m_Settings.warmupInfectedTargetCount)
		{
			if (!SpawnInfected(arena, ignorePlayerIds))
				return;
		}
	}

	private void CullInfected()
	{
		for (int i = m_Infected.Count() - 1; i >= 0; i--)
		{
			ZombieBase infected = m_Infected[i];
			if (!infected || infected.ToDelete() || !infected.IsAlive())
			{
				if (infected && !infected.ToDelete())
					GetGame().ObjectDelete(infected);

				RemoveStrafeTarget(infected);
				m_Infected.Remove(i);
			}
		}
	}

	private void RemoveStrafeTarget(ZombieBase infected)
	{
		if (!infected)
			return;

		for (int i = m_StrafeTargets.Count() - 1; i >= 0; i--)
		{
			DAFDMWarmupStrafeTarget target = m_StrafeTargets[i];
			if (!target || target.infected == infected)
				m_StrafeTargets.Remove(i);
		}
	}

	private void MoveStrafingTargets(DAFDMArena arena)
	{
		if (!m_StrafeEnabled)
			return;

		float step = m_Settings.warmupStrafingSpeedMetersPerSecond * m_Settings.warmupTickSeconds;
		if (step <= 0)
			return;

		for (int i = m_StrafeTargets.Count() - 1; i >= 0; i--)
		{
			DAFDMWarmupStrafeTarget target = m_StrafeTargets[i];
			if (!target || !target.infected || target.infected.ToDelete() || !target.infected.IsAlive())
			{
				m_StrafeTargets.Remove(i);
				continue;
			}

			MoveStrafingTarget(target, arena, step);
		}
	}

	private void MoveStrafingTarget(DAFDMWarmupStrafeTarget target, DAFDMArena arena, float step)
	{
		vector current = target.infected.GetPosition();
		vector destination = target.laneEnd;
		if (target.direction < 0)
			destination = target.laneStart;

		float dx = destination[0] - current[0];
		float dz = destination[2] - current[2];
		float distance = Math.Sqrt((dx * dx) + (dz * dz));
		vector nextPosition;

		if (distance <= step || distance <= 0.05)
		{
			nextPosition = destination;
			target.direction = target.direction * -1;
		}
		else
		{
			nextPosition = Vector(current[0] + ((dx / distance) * step), current[1], current[2] + ((dz / distance) * step));
		}

		nextPosition = ClampPositionToArena(nextPosition, arena);
		nextPosition = DAFDMArena.SnapToGround(nextPosition);
		target.infected.SetPosition(nextPosition);
		if (vector.Distance(current, nextPosition) > 0.05)
			target.infected.SetDirection(vector.Direction(current, nextPosition));
	}

	private bool SpawnInfected(DAFDMArena arena, array<string> ignorePlayerIds)
	{
		vector position = PickInfectedPosition(arena, ignorePlayerIds);
		string infectedType = PickInfectedType();
		Object spawnedObject = GetGame().CreateObjectEx(infectedType, position, ECE_INITAI | ECE_PLACE_ON_SURFACE);
		if (!spawnedObject)
		{
			PrintFormat("DAFDeathmatch: failed to spawn warmup infected type=%1 at %2", infectedType, position.ToString(true));
			return false;
		}

		ZombieBase infected = ZombieBase.Cast(spawnedObject);
		if (!infected)
		{
			PrintFormat("DAFDeathmatch: warmup infected type=%1 did not create a ZombieBase", infectedType);
			GetGame().ObjectDelete(spawnedObject);
			return false;
		}

		m_Infected.Insert(infected);
		ApplyInfectedMovement(infected);
		if (m_StrafeEnabled)
			RegisterStrafeTarget(infected, position, arena, ignorePlayerIds);

		GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.ApplyInfectedMovement, 500, false, infected);
		return true;
	}

	private string PickInfectedType()
	{
		if (m_Settings && m_Settings.warmupInfectedTypes && m_Settings.warmupInfectedTypes.Count() > 0)
		{
			string type = m_Settings.warmupInfectedTypes.GetRandomElement();
			if (GetGame().ConfigIsExisting("CfgVehicles " + type))
				return type;
		}

		if (m_Settings && m_Settings.warmupInfectedType != "" && GetGame().ConfigIsExisting("CfgVehicles " + m_Settings.warmupInfectedType))
			return m_Settings.warmupInfectedType;

		return "ZmbM_CitizenASkinny_Brown";
	}

	private void RegisterStrafeTarget(ZombieBase infected, vector position, DAFDMArena arena, array<string> ignorePlayerIds)
	{
		if (!infected || !arena)
			return;

		vector anchor = GetAnchorPosition(arena, ignorePlayerIds);
		vector radial = Vector(position[0] - anchor[0], 0, position[2] - anchor[2]);
		radial = radial.Normalized();

		if (radial[0] == 0 && radial[2] == 0)
			radial = Vector(1, 0, 0);

		vector lateral = Vector(-radial[2], 0, radial[0]);
		float halfLane = m_Settings.warmupStrafingLaneMeters * 0.5;

		DAFDMWarmupStrafeTarget target = new DAFDMWarmupStrafeTarget();
		target.infected = infected;
		target.laneStart = ClampPositionToArena(Vector(position[0] - (lateral[0] * halfLane), position[1], position[2] - (lateral[2] * halfLane)), arena);
		target.laneEnd = ClampPositionToArena(Vector(position[0] + (lateral[0] * halfLane), position[1], position[2] + (lateral[2] * halfLane)), arena);
		target.laneStart = DAFDMArena.SnapToGround(target.laneStart);
		target.laneEnd = DAFDMArena.SnapToGround(target.laneEnd);
		target.direction = 1;
		m_StrafeTargets.Insert(target);

		infected.SetPosition(target.laneStart);
		if (vector.Distance(target.laneStart, target.laneEnd) > 0.05)
			infected.SetDirection(vector.Direction(target.laneStart, target.laneEnd));
	}

	private void ApplyInfectedMovement(ZombieBase infected)
	{
		if (!infected || infected.ToDelete())
			return;

		DayZInfectedInputController controller = infected.GetInputController();
		if (controller)
			controller.OverrideMovementSpeed(true, m_Settings.warmupInfectedMovementSpeed);
	}

	private vector PickInfectedPosition(DAFDMArena arena, array<string> ignorePlayerIds)
	{
		vector anchor = GetAnchorPosition(arena, ignorePlayerIds);
		float angle = Math.RandomFloatInclusive(0, Math.PI * 2);
		float distance = Math.RandomFloatInclusive(m_Settings.warmupInfectedMinSpawnDistance, m_Settings.warmupInfectedMaxSpawnDistance);
		vector position = Vector(anchor[0] + (Math.Cos(angle) * distance), anchor[1], anchor[2] + (Math.Sin(angle) * distance));
		position = ClampPositionToArena(position, arena);
		return DAFDMArena.SnapToGround(position);
	}

	private vector GetAnchorPosition(DAFDMArena arena, array<string> ignorePlayerIds)
	{
		PlayerBase player = GetAnchorPlayer(ignorePlayerIds);
		if (player)
			return player.GetPosition();

		if (arena)
			return arena.GetCenter();

		return "0 0 0";
	}

	private PlayerBase GetAnchorPlayer(array<string> ignorePlayerIds)
	{
		array<Man> players = new array<Man>();
		GetGame().GetPlayers(players);

		foreach (Man man: players)
		{
			PlayerBase player = PlayerBase.Cast(man);
			if (player && player.GetIdentity() && player.IsAlive() && !IsIgnored(player, ignorePlayerIds))
				return player;
		}

		return null;
	}

	private vector ClampPositionToArena(vector position, DAFDMArena arena)
	{
		if (!arena)
			return position;

		vector center = arena.GetCenter();
		if (arena.IsRectangular())
		{
			float halfX = (arena.GetXSize() * 0.5) - 5;
			float halfZ = (arena.GetZSize() * 0.5) - 5;
			if (halfX > 1)
				position[0] = Math.Clamp(position[0], center[0] - halfX, center[0] + halfX);
			if (halfZ > 1)
				position[2] = Math.Clamp(position[2], center[2] - halfZ, center[2] + halfZ);

			return position;
		}

		float radius = arena.GetRadius() - 5;
		if (radius <= 1)
			return position;

		float dx = position[0] - center[0];
		float dz = position[2] - center[2];
		float distance = Math.Sqrt((dx * dx) + (dz * dz));
		if (distance <= radius || distance <= 0.1)
			return position;

		position[0] = center[0] + ((dx / distance) * radius);
		position[2] = center[2] + ((dz / distance) * radius);
		return position;
	}

	private void RefillAmmo(array<string> ignorePlayerIds)
	{
		if (!m_Settings.warmupUnlimitedAmmo)
			return;

		array<Man> players = new array<Man>();
		GetGame().GetPlayers(players);

		foreach (Man man: players)
		{
			PlayerBase player = PlayerBase.Cast(man);
			if (player && player.GetIdentity() && player.IsAlive() && !IsIgnored(player, ignorePlayerIds))
				RefillPlayerMagazines(player);
		}
	}

	private bool IsIgnored(PlayerBase player, array<string> ignorePlayerIds)
	{
		if (!player || !player.GetIdentity() || !ignorePlayerIds)
			return false;

		return ignorePlayerIds.Find(player.GetIdentity().GetId()) >= 0;
	}

	private void RefillPlayerMagazines(PlayerBase player)
	{
		bool changed = false;
		array<EntityAI> items = new array<EntityAI>();
		player.GetInventory().EnumerateInventory(InventoryTraversalType.LEVELORDER, items);

		EntityAI inHands = player.GetHumanInventory().GetEntityInHands();
		foreach (EntityAI item: items)
		{
			changed = RefillMagazine(item, inHands, false) || changed;
		}

		changed = RefillMagazine(inHands, inHands, false) || changed;
		if (changed)
			player.SetSynchDirty();
	}

	private bool RefillMagazine(EntityAI item, EntityAI inHands, bool allowWeaponMagazine)
	{
		bool changed = false;
		Weapon_Base weapon = Weapon_Base.Cast(item);
		if (weapon)
		{
			bool isHeldWeapon = item == inHands;
			for (int muzzle = 0; muzzle < weapon.GetMuzzleCount(); muzzle++)
			{
				if (!isHeldWeapon)
					changed = RefillMagazine(weapon.GetMagazine(muzzle), inHands, true) || changed;
			}

			if (changed)
			{
				weapon.SetSynchDirty();
				weapon.Synchronize();
			}
		}

		Magazine magazine = Magazine.Cast(item);
		if (!magazine)
			return changed;

		if (!allowWeaponMagazine && Weapon_Base.Cast(magazine.GetHierarchyParent()))
			return changed;

		if (magazine.GetAmmoCount() >= magazine.GetAmmoMax())
			return changed;

		magazine.ServerSetAmmoMax();
		magazine.SetSynchDirty();
		changed = true;
		return changed;
	}
}
