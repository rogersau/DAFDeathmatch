class CustomMission : MissionServer
{
	void CustomMission()
	{
	}
};

Mission CreateCustomMission(string path)
{
	return new CustomMission();
}

void main()
{
	CreateHive();
	GetHive().InitOffline();
};
