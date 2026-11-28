modded class DayZGame
{
	private ref DAFVoiceSpeakerOverlay m_DAFVoiceSpeakerOverlay;

	override void AddVoiceNotification(VONStopSpeakingEventParams vonStartParams)
	{
		if (!m_DAFVoiceSpeakerOverlay)
			m_DAFVoiceSpeakerOverlay = new DAFVoiceSpeakerOverlay();

		if (m_DAFVoiceSpeakerOverlay.IsReady())
			m_DAFVoiceSpeakerOverlay.AddSpeaker(vonStartParams.param2, vonStartParams.param1);
		else
			super.AddVoiceNotification(vonStartParams);
	}

	override void RemoveVoiceNotification(VONStopSpeakingEventParams vonStopParams)
	{
		if (m_DAFVoiceSpeakerOverlay && m_DAFVoiceSpeakerOverlay.IsReady())
			m_DAFVoiceSpeakerOverlay.RemoveSpeaker(vonStopParams.param2, vonStopParams.param1);
		else
			super.RemoveVoiceNotification(vonStopParams);
	}
}
