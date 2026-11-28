class DAFDMGunGameTierPopup
{
	private static ref DAFDMGunGameTierPopup s_Current;
	private Widget m_Root;
	private TextWidget m_Title;
	private TextWidget m_Detail;

	void DAFDMGunGameTierPopup(string text, bool playSound)
	{
		m_Root = GetGame().GetWorkspace().CreateWidgets("DAFDeathmatch/assets/gungametierpopup.layout", null);
		if (!m_Root)
			return;

		m_Title = TextWidget.Cast(m_Root.FindAnyWidget("GunGameTierTitle"));
		m_Detail = TextWidget.Cast(m_Root.FindAnyWidget("GunGameTierDetail"));
		if (m_Title)
			m_Title.SetText("WEAPON ADVANCED");
		if (m_Detail)
			m_Detail.SetText(text);

		if (playSound && GetGame().GetPlayer())
			SEffectManager.PlaySoundOnObject("UI_Menu_Select_SoundSet", GetGame().GetPlayer());

		GetGame().GetCallQueue(CALL_CATEGORY_GUI).CallLater(this.Destroy, 2200, false);
	}

	static void Show(string text, bool playSound)
	{
		if (s_Current)
			s_Current.Destroy();

		s_Current = new DAFDMGunGameTierPopup(text, playSound);
	}

	void Destroy()
	{
		GetGame().GetCallQueue(CALL_CATEGORY_GUI).Remove(this.Destroy);
		if (m_Root)
		{
			m_Root.Unlink();
			m_Root = null;
		}
		if (s_Current == this)
			s_Current = null;
	}
}
