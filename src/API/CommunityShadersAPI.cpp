#include "CommunityShadersAPI.h"
#include "PendingSettings.h"

#include "Feature.h"
#include "Globals.h"
#include "State.h"
#include "Utils/FileSystem.h"

namespace
{
	struct PendingSettings
	{
		Feature* feature;
		json patch;
	};

	std::mutex pendingLock;
	std::vector<PendingSettings> pending;

	// The feature's settings as they will be once the pending changes are applied.
	json GetSettings(Feature* a_feature)
	{
		json settings;
		a_feature->SaveSettings(settings);
		std::scoped_lock lock(pendingLock);
		for (const auto& change : pending) {
			if (change.feature == a_feature)
				settings.merge_patch(change.patch);
		}
		return settings;
	}

	Feature* FindAnyFeature(const char* a_feature)
	{
		if (!a_feature)
			return nullptr;
		for (auto* feature : Feature::GetFeatureList()) {
			if (feature->GetShortName() == a_feature)
				return feature;
		}
		return nullptr;
	}

	std::size_t WriteJson(const json& a_json, char* a_buffer, std::size_t a_size)
	{
		const std::string text = a_json.dump();
		const std::size_t needed = text.size() + 1;
		if (a_buffer && a_size >= needed)
			std::memcpy(a_buffer, text.c_str(), needed);
		return needed;
	}

	// Read, changed by a_change and written back, so the user's other entries stay as they are.
	bool UpdateUserSettings(const std::function<void(json&)>& a_change)
	{
		const auto path = Util::PathHelpers::GetSettingsUserPath();
		json settings = json::object();
		std::error_code ec;
		if (std::filesystem::exists(path, ec)) {
			std::ifstream in(path);
			settings = json::parse(in, nullptr, false);
			if (settings.is_discarded() || !settings.is_object()) {
				logger::warn("[API] {} is not a JSON object, left unchanged", path.string());
				return false;
			}
		}
		a_change(settings);
		try {
			std::filesystem::create_directories(path.parent_path());
			std::ofstream out(path);
			if (!out.is_open()) {
				logger::warn("[API] Could not open {} for writing", path.string());
				return false;
			}
			out << settings.dump(1);
		} catch (const std::exception& e) {
			logger::warn("[API] Could not write {}: {}", path.string(), e.what());
			return false;
		}
		return true;
	}

	struct Interface002 final : CommunityShadersAPI::ICommunityShadersInterface002
	{
		std::size_t GetFeatureSettings(const char* a_feature, char* a_buffer, std::size_t a_size) override
		{
			auto* feature = a_feature ? Feature::FindFeatureByShortName(a_feature) : nullptr;
			if (!feature)
				return 0;
			const std::string text = GetSettings(feature).dump();
			const std::size_t needed = text.size() + 1;
			if (a_buffer && a_size >= needed)
				std::memcpy(a_buffer, text.c_str(), needed);
			return needed;
		}

		bool SetFeatureSettings(const char* a_feature, const char* a_settingsJson) override
		{
			auto* feature = a_feature ? Feature::FindFeatureByShortName(a_feature) : nullptr;
			if (!feature || !a_settingsJson)
				return false;
			const json patch = json::parse(a_settingsJson, nullptr, false);
			if (patch.is_discarded() || !patch.is_object()) {
				logger::warn("[API] Ignored settings for {} that are not a JSON object", a_feature);
				return false;
			}
			std::scoped_lock lock(pendingLock);
			pending.push_back({ feature, patch });
			return true;
		}

		std::size_t GetFeatureState(const char* a_feature, char* a_buffer, std::size_t a_size) override
		{
			auto* feature = FindAnyFeature(a_feature);
			if (!feature)
				return 0;
			json state = json::object();
			if (feature->loaded)
				feature->SaveApiState(state);
			state["loaded"] = feature->loaded;
			state["disabledAtBoot"] = globals::state->IsFeatureDisabled(feature->GetShortName());
			return WriteJson(state, a_buffer, a_size);
		}

		bool SaveFeatureSettings(const char* a_feature) override
		{
			auto* feature = a_feature ? Feature::FindFeatureByShortName(a_feature) : nullptr;
			if (!feature)
				return false;
			const json settings = GetSettings(feature);
			const bool saved = UpdateUserSettings([&](json& a_user) { a_user[feature->GetName()] = settings; });
			if (saved)
				logger::info("[API] {} settings saved", a_feature);
			return saved;
		}

		bool SetFeatureDisabledAtBoot(const char* a_feature, bool a_isDisabled) override
		{
			auto* feature = FindAnyFeature(a_feature);
			if (!feature)
				return false;
			const auto name = feature->GetShortName();
			globals::state->SetFeatureDisabled(name, a_isDisabled);
			return UpdateUserSettings([&](json& a_user) {
				auto& disabled = a_user["Disable at Boot"];
				if (!disabled.is_object())
					disabled = json::object();
				disabled[name] = a_isDisabled;
			});
		}

		void SetExternalMenuOpen(bool a_isOpen) override
		{
			globals::state->isExternalMenuOpen = a_isOpen;
		}
	};
}

void CommunityShadersAPI::ApplyPendingSettings()
{
	std::vector<PendingSettings> changes;
	{
		std::scoped_lock lock(pendingLock);
		changes.swap(pending);
	}
	for (const auto& change : changes) {
		json previous;
		change.feature->SaveSettings(previous);
		json settings = previous;
		settings.merge_patch(change.patch);
		try {
			change.feature->LoadSettings(settings);
			logger::info("[API] {} settings changed: {}", change.feature->GetShortName(), change.patch.dump());
		} catch (const std::exception& e) {
			logger::warn("[API] {} refused settings {}: {}", change.feature->GetShortName(), change.patch.dump(), e.what());
			change.feature->LoadSettings(previous);
		}
	}
}

extern "C" __declspec(dllexport) void* RequestPluginAPI(CommunityShadersAPI::InterfaceVersion a_version)
{
	static Interface002 interface002;
	switch (a_version) {
	case CommunityShadersAPI::InterfaceVersion::V1:
		return static_cast<CommunityShadersAPI::ICommunityShadersInterface001*>(&interface002);
	case CommunityShadersAPI::InterfaceVersion::V2:
		return static_cast<CommunityShadersAPI::ICommunityShadersInterface002*>(&interface002);
	}
	return nullptr;
}
