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

// ENBSeries keeps a preset's .fx files and textures in the game folder and only their .ini files in enbseries,
// so a file missing from the enbseries folder is looked up in the game folder, as ENBSeries does
std::filesystem::path PresetManager::ResolvePresetFile(const std::filesystem::path& a_name) const
{
	auto inPreset = GetENBSeriesPath() / a_name;
	if (std::filesystem::exists(inPreset))
		return inPreset;

	auto inGame = std::filesystem::absolute(a_name);
	if (std::filesystem::exists(inGame))
		return inGame;

	return inPreset;
}

std::filesystem::path PresetManager::GetENBSeriesIniPath() const
{
	if (UseDataFolder())
		return std::filesystem::absolute("Data\\enbseries.ini");
	return std::filesystem::absolute("enbseries.ini");
}
