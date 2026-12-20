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

// ENBSeries reads a preset's .fx files and textures from the folder that holds enbseries and only their .ini files
// from enbseries. That folder wins, as in ENBSeries; enbseries itself still serves presets packed entirely inside it.
// The whole preset is read from one folder, so leftovers in the other one never mix into it.
std::filesystem::path PresetManager::GetEffectsPath() const
{
	auto enbseriesPath = GetENBSeriesPath();
	auto presetRoot = enbseriesPath.parent_path();
	if (std::filesystem::exists(presetRoot / "enbeffect.fx"))
		return presetRoot;
	return enbseriesPath;
}

std::filesystem::path PresetManager::GetENBSeriesIniPath() const
{
	if (UseDataFolder())
		return std::filesystem::absolute("Data\\enbseries.ini");
	return std::filesystem::absolute("enbseries.ini");
}
