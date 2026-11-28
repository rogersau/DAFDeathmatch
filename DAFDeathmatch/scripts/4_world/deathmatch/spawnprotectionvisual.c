class DAFDMSpawnProtectionLight extends PointLightBase
{
	void DAFDMSpawnProtectionLight()
	{
		SetVisibleDuringDaylight(true);
		SetRadiusTo(3.5);
		SetBrightnessTo(0.8);
		SetAmbientColor(0.08, 0.35, 1.0);
		SetDiffuseColor(0.08, 0.45, 1.0);
		SetCastShadow(false);
		SetFlareVisible(true);
	}
}

class DAFDMSpawnProtectionAuraLight extends PointLightBase
{
	void DAFDMSpawnProtectionAuraLight()
	{
		SetVisibleDuringDaylight(true);
		SetRadiusTo(2.2);
		SetBrightnessTo(1.8);
		SetAmbientColor(0.05, 0.3, 1.0);
		SetDiffuseColor(0.12, 0.55, 1.0);
		SetCastShadow(false);
		SetFlareVisible(true);
	}

	void SetPulse(float brightness)
	{
		SetBrightnessTo(brightness);
	}
}

class DAFDMSpawnProtectionMarker
{
	private static const float FULL_ALPHA_DISTANCE = 25.0;
	private static const float MAX_DISTANCE = 60.0;
	private PlayerBase m_Player;
	private Widget m_Root;
	private DAFDMSpawnProtectionAuraLight m_AuraLight;
	private int m_NextLineOfSightCheck;
	private bool m_HasLineOfSight;

	void DAFDMSpawnProtectionMarker(PlayerBase player)
	{
		m_Player = player;
		m_HasLineOfSight = false;
		m_Root = GetGame().GetWorkspace().CreateWidgets("DAFDeathmatch/assets/spawnprotectionmarker.layout", null);
		m_AuraLight = DAFDMSpawnProtectionAuraLight.Cast(ScriptedLightBase.CreateLight(DAFDMSpawnProtectionAuraLight, player.GetPosition(), 0.1));
		if (m_AuraLight)
			m_AuraLight.AttachOnObject(player, "0 1.25 0");

		GetGame().GetCallQueue(CALL_CATEGORY_GUI).CallLater(this.Update, 50, true);
		Update();
	}

	void ~DAFDMSpawnProtectionMarker()
	{
		Destroy();
	}

	void Destroy()
	{
		if (!GetGame() || !GetGame().GetCallQueue(CALL_CATEGORY_GUI))
			return;
		GetGame().GetCallQueue(CALL_CATEGORY_GUI).Remove(this.Update);
		if (m_Root)
		{
			m_Root.Unlink();
			m_Root = null;
		}
		if (m_AuraLight)
		{
			m_AuraLight.Destroy();
			m_AuraLight = null;
		}
		m_Player = null;
	}

	void Update()
	{
		PlayerBase localPlayer = PlayerBase.Cast(GetGame().GetPlayer());
		if (!m_Player || !m_Player.IsAlive() || !localPlayer)
		{
			if (m_Root)
				m_Root.Show(false);
			return;
		}

		float pulse = 1.35 + (Math.Sin(GetGame().GetTime() * 0.006) * 0.55);
		if (m_AuraLight)
			m_AuraLight.SetPulse(pulse);

		float distance = vector.Distance(localPlayer.GetPosition(), m_Player.GetPosition());
		vector screenPosition = GetGame().GetScreenPosRelative(m_Player.GetPosition() + "0 2.25 0");
		int now = GetGame().GetTime();
		if (now >= m_NextLineOfSightCheck)
		{
			m_HasLineOfSight = !MiscGameplayFunctions.IsObjectObstructed(m_Player);
			m_NextLineOfSightCheck = now + 100;
		}
		bool visible = localPlayer != m_Player && distance <= MAX_DISTANCE && m_HasLineOfSight && screenPosition[2] > 0 && screenPosition[0] > 0 && screenPosition[0] < 1 && screenPosition[1] > 0 && screenPosition[1] < 1;
		if (!m_Root)
			return;

		m_Root.Show(visible);
		if (!visible)
			return;

		float alpha = 1.0;
		if (distance > FULL_ALPHA_DISTANCE)
			alpha = Math.Lerp(1.0, 0.25, (distance - FULL_ALPHA_DISTANCE) / (MAX_DISTANCE - FULL_ALPHA_DISTANCE));
		m_Root.SetAlpha(alpha);
		m_Root.SetPos(screenPosition[0] - 0.02, screenPosition[1] - 0.07);
	}
}

modded class PlayerBase
{
	private bool m_DAFDM_SpawnProtected;
	private DAFDMSpawnProtectionLight m_DAFDM_SpawnProtectionLight;
	private ref DAFDMSpawnProtectionMarker m_DAFDM_SpawnProtectionMarker;

	override void Init()
	{
		super.Init();
		RegisterNetSyncVariableBool("m_DAFDM_SpawnProtected");
	}

	void DAFDM_SetSpawnProtected(bool protectedState)
	{
		if (!GetGame() || !GetGame().IsServer() || m_DAFDM_SpawnProtected == protectedState)
			return;

		m_DAFDM_SpawnProtected = protectedState;
		SetSynchDirty();
	}

	bool DAFDM_IsSpawnProtected()
	{
		return m_DAFDM_SpawnProtected;
	}

	override void OnVariablesSynchronized()
	{
		super.OnVariablesSynchronized();
		DAFDM_UpdateSpawnProtectionVisual();
	}

	private void DAFDM_UpdateSpawnProtectionVisual()
	{
		if (!GetGame() || GetGame().IsDedicatedServer())
			return;

		if (m_DAFDM_SpawnProtected)
		{
			if (!m_DAFDM_SpawnProtectionLight)
			{
				m_DAFDM_SpawnProtectionLight = DAFDMSpawnProtectionLight.Cast(ScriptedLightBase.CreateLight(DAFDMSpawnProtectionLight, GetPosition(), 0.1));
				if (m_DAFDM_SpawnProtectionLight)
					m_DAFDM_SpawnProtectionLight.AttachOnObject(this, "0 1.1 0");
			}
			if (!m_DAFDM_SpawnProtectionMarker)
				m_DAFDM_SpawnProtectionMarker = new DAFDMSpawnProtectionMarker(this);
		}
		else
		{
			if (m_DAFDM_SpawnProtectionLight)
			{
				m_DAFDM_SpawnProtectionLight.Destroy();
				m_DAFDM_SpawnProtectionLight = null;
			}
			if (m_DAFDM_SpawnProtectionMarker)
			{
				m_DAFDM_SpawnProtectionMarker.Destroy();
				m_DAFDM_SpawnProtectionMarker = null;
			}
		}

		if (GetGame().GetPlayer() == this)
			PlayerBase.DAFDM_SetSpawnProtectionHud(m_DAFDM_SpawnProtected);
	}
}
