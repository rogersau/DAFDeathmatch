modded class PluginManager
{
	override void Init()
	{
		super.Init();
#ifdef DIAG_DEVELOPER
		// The public diagnostic build calls both plugins from vanilla code,
		// although vanilla only registers them for the internal debug build.
		if (m_PluginRegister.Find(PluginConfigDebugProfile) < 0)
			RegisterPlugin("PluginConfigDebugProfile", true, true);
		if (m_PluginRegister.Find(PluginInventoryDebug) < 0)
			RegisterPlugin("PluginInventoryDebug", true, true);
#endif
		RegisterPlugin("KillFeedHandle", false, true);
	}
}
