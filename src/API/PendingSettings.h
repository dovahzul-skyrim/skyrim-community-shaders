#pragma once

namespace CommunityShadersAPI
{
	// Applies the settings plugins changed through the API since the last frame.
	// Called between frames, where the settings menu changes them too: a feature
	// switched mid-frame would draw with resources made for the old settings.
	void ApplyPendingSettings();
}
