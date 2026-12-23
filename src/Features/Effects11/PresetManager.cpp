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

// ENBSeries looks for .fx files and textures in enbseries first, then in the folder that holds it (enbdev notes, v0.197).
// The ENBSeries download puts its default .fx files in the game folder, so a preset inside enbseries has to win over them.
// The whole preset is read from one folder, so the defaults never mix into it.
std::filesystem::path PresetManager::GetEffectsPath() const
{
	auto enbseriesPath = GetENBSeriesPath();
	auto presetRoot = enbseriesPath.parent_path();
	if (!std::filesystem::exists(enbseriesPath / "enbeffect.fx") && std::filesystem::exists(presetRoot / "enbeffect.fx"))
		return presetRoot;
	return enbseriesPath;
}

std::filesystem::path PresetManager::GetENBSeriesIniPath() const
{
	if (UseDataFolder())
		return std::filesystem::absolute("Data\\enbseries.ini");
	return std::filesystem::absolute("enbseries.ini");
}
