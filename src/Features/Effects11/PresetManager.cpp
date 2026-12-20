#include "PresetManager.h"

PresetManager& PresetManager::GetSingleton()
{
	static PresetManager instance;
	return instance;
}

bool PresetManager::UseDataFolder() const
{
	return std::filesystem::exists("Data\\enbseries.ini") && std::filesystem::is_directory("Data\\enbseries");
}

std::filesystem::path PresetManager::GetENBSeriesPath() const
{
	if (UseDataFolder())
		return std::filesystem::absolute("Data\\enbseries");
	return std::filesystem::absolute("enbseries");
}

// ENBSeries keeps a preset's .fx files and textures in the game folder and only their .ini files in enbseries.
// The whole preset is read from one folder, so leftovers in the other one never mix into it.
std::filesystem::path PresetManager::GetEffectsPath() const
{
	auto enbseriesPath = GetENBSeriesPath();
	if (std::filesystem::exists(enbseriesPath / "enbeffect.fx"))
		return enbseriesPath;
	return std::filesystem::current_path();
}

std::filesystem::path PresetManager::GetENBSeriesIniPath() const
{
	if (UseDataFolder())
		return std::filesystem::absolute("Data\\enbseries.ini");
	return std::filesystem::absolute("enbseries.ini");
}
