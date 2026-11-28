modded class MissionGameplay
{
	private Widget m_DAFMapBallot;
	private int m_DAFBallotGeneration;
	private int m_DAFBallotOptions;

	override void OnInit()
	{
		super.OnInit();
		DayZGame.Event_OnRPC.Insert(DAFReceiveMapBallot);
	}

	override void OnMissionFinish()
	{
		DayZGame.Event_OnRPC.Remove(DAFReceiveMapBallot);
		DAFCloseMapBallot();
		super.OnMissionFinish();
	}

	private void DAFCloseMapBallot()
	{
		if (m_DAFMapBallot)
			m_DAFMapBallot.Unlink();
		m_DAFMapBallot = null;
		m_DAFBallotOptions = 0;
	}

	private void DAFReceiveMapBallot(PlayerIdentity sender, Object target, int rpcType, ParamsReadContext ctx)
	{
		if (rpcType != DAFRPC.RPC_MAP_BALLOT || target)
			return;
		Param4<int, TStringArray, array<int>, int> state;
		if (!ctx.Read(state) || !state.param2 || !state.param3)
			return;
		m_DAFBallotGeneration = state.param1;
		m_DAFBallotOptions = state.param2.Count();
		if (m_DAFBallotOptions < 2 || m_DAFBallotOptions > 3 || state.param3.Count() != m_DAFBallotOptions)
		{
			DAFCloseMapBallot();
			return;
		}
		if (!m_DAFMapBallot)
			m_DAFMapBallot = GetGame().GetWorkspace().CreateWidgets("DAFDeathmatch/assets/mapballot.layout");
		if (!m_DAFMapBallot)
			return;
		for (int i = 0; i < 3; i++)
		{
			int key = i + 1;
			TextWidget row = TextWidget.Cast(m_DAFMapBallot.FindAnyWidget("Map" + key.ToString()));
			if (!row)
				continue;
			row.Show(i < m_DAFBallotOptions);
			if (i >= m_DAFBallotOptions)
				continue;
			string unit = "votes";
			if (state.param3[i] == 1)
				unit = "vote";
			string label = string.Format("[%1]   %2   %3 %4", key, state.param2[i], state.param3[i], unit);
			row.SetColor(ARGB(255, 255, 255, 255));
			if (key == state.param4)
			{
				row.SetColor(ARGB(255, 83, 218, 228));
				label += "   YOUR PICK";
			}
			row.SetText(label);
		}
	}

	override void OnKeyPress(int key)
	{
		UIScriptedMenu menu = GetUIManager().GetMenu();
		if (m_DAFMapBallot && key >= KeyCode.KC_1 && key < KeyCode.KC_1 + m_DAFBallotOptions && (!menu || menu.GetID() == MENU_INGAME) && !EditBoxWidget.Cast(GetFocus()))
		{
			DAFRPC.PickMap(m_DAFBallotGeneration, key - KeyCode.KC_1 + 1);
			return;
		}
		super.OnKeyPress(key);
	}
}
