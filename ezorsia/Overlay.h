#pragma once
#include <Windows.h>
#include <string>

/// <summary>
/// ImGui overlay drawn on top of the game.
///
/// The v83 client renders through Direct3D 8, so the overlay needs the d3d8to9 wrapper
/// (https://github.com/crosire/d3d8to9) saved as d3d8.dll in the client folder. The wrapper turns the client's
/// device into a Direct3D 9 device, which this hooks to draw ImGui. Without the wrapper the overlay stays inactive.
/// </summary>
class Overlay {
public:
	/// <summary>Hooks d3d9!Direct3DCreate9 so ImGui attaches to the game's device once it is created</summary>
	static void Install();

	/// <summary>
	/// Sets the key that toggles the overlay, from a config.ini binding such as "F12", "Ctrl+O" or "Shift+Insert".
	/// Accepts letters, digits, F1-F24, named keys (Insert, Home, PageUp, Tab, Space, Numpad0, ...),
	/// single symbols ("/", "`") and hex virtual key codes ("0x7B"). Returns false if the binding can't be parsed
	/// </summary>
	static bool SetToggleKey(const std::string& binding);

	/// <summary>Shows or hides the overlay</summary>
	static void Toggle();

	static bool IsVisible();

private:
	/// <summary>Registers the windows listed in the overlay menu, add your own here (see OverlayUI.h)</summary>
	static void RegisterWindows();
};
