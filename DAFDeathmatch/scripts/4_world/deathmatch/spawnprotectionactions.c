modded class ActionBase
{
	override void OnStartServer(ActionData action_data)
	{
		super.OnStartServer(action_data);

		if (action_data && action_data.m_Player)
		{
			DAFDeathmatch deathmatch = GetDAFDeathmatch();
			if (deathmatch)
				deathmatch.CancelSpawnProtection(action_data.m_Player, "action");
		}
	}
}
