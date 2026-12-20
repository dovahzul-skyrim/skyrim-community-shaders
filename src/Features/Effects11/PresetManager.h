#pragma once

#include <filesystem>
#include <string>

class PresetManager
{
public:
	static PresetManager& GetSingleton();

	std::filesystem::path GetENBSeriesPath() const;
	std::filesystem::path GetENBSeriesIniPath() const;
	std::filesystem::path ResolvePresetFile(const std::filesystem::path& a_name) const;

private:
	bool UseDataFolder() const;
};
