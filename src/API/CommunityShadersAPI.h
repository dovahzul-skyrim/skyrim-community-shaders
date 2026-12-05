#pragma once

#include <cstddef>
#include <cstdint>

/**
 * Cross-plugin API for other SKSE plugins, header-only on the consumer side.
 *
 * After SKSE sends kPostLoad, look up the export and ask for an interface:
 *
 *   auto request = reinterpret_cast<CommunityShadersAPI::RequestPluginAPI>(
 *       GetProcAddress(GetModuleHandleW(L"CommunityShaders.dll"), "RequestPluginAPI"));
 *   auto* api = request ? static_cast<CommunityShadersAPI::ICommunityShadersInterface001*>(
 *       request(CommunityShadersAPI::InterfaceVersion::V1)) : nullptr;
 *
 * Every call runs on the game's main thread.
 */
namespace CommunityShadersAPI
{
	enum class InterfaceVersion : std::uint8_t
	{
		V1,
		V2
	};

	struct ICommunityShadersInterface001
	{
		/**
		 * Writes the settings of a loaded feature, by short name, as a JSON object into
		 * a_buffer. Returns the size the JSON needs, its terminating NUL included, or 0 when
		 * no loaded feature has that name. Nothing is written when a_size is too small.
		 */
		virtual std::size_t GetFeatureSettings(const char* a_feature, char* a_buffer, std::size_t a_size) = 0;

		/**
		 * Merges a JSON object into the settings of a loaded feature: keys it names change,
		 * every other setting keeps its value. The change applies at once and is not saved;
		 * it reaches disk only if the settings are saved later. Returns false when no loaded
		 * feature has that name or the JSON is not an object the feature accepts.
		 */
		virtual bool SetFeatureSettings(const char* a_feature, const char* a_settingsJson) = 0;
	};

	/**
	 * V1 plus what a plugin needs to run its own settings screen: the feature's runtime
	 * state, saving, and turning a feature off at boot. Ask with InterfaceVersion::V2.
	 */
	struct ICommunityShadersInterface002 : ICommunityShadersInterface001
	{
		/**
		 * Writes the state of a feature, by short name, as a JSON object into a_buffer,
		 * whether it loaded or not: "loaded", "disabledAtBoot", plus what the feature reports
		 * about the machine it runs on (Upscaling: "dlssAvailable",
		 * "frameGenerationAvailable", "frameGenerationActive", "refreshRate", "isWindowed").
		 * Returns the size the JSON needs, its terminating NUL included, or 0 when no feature
		 * has that name. Nothing is written when a_size is too small.
		 */
		virtual std::size_t GetFeatureState(const char* a_feature, char* a_buffer, std::size_t a_size) = 0;

		/**
		 * Writes the current settings of a loaded feature into SettingsUser.json, leaving every
		 * other entry of the file as it was. Returns false when no loaded feature has that name
		 * or the file could not be read or written.
		 */
		virtual bool SaveFeatureSettings(const char* a_feature) = 0;

		/**
		 * Keeps a feature from loading on the next start, or lets it load again, and writes
		 * the choice to "Disable at Boot" of SettingsUser.json. A loaded feature keeps running
		 * until then. Returns false when no feature has that name or the file could not be
		 * written.
		 */
		virtual bool SetFeatureDisabledAtBoot(const char* a_feature, bool a_isDisabled) = 0;

		/**
		 * Tells Community Shaders that the calling plugin draws a menu of its own over the
		 * game, or that it closed. While it is open, Community Shaders treats the game as in a
		 * menu, as it does for the game's own menus: frame generation stands down unless
		 * "Frame Generation in Menus" is on.
		 */
		virtual void SetExternalMenuOpen(bool a_isOpen) = 0;
	};

	using RequestPluginAPI = void* (*)(InterfaceVersion a_version);
}
