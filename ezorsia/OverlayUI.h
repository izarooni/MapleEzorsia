#pragma once
#include <functional>
#include <string>
#include <vector>
#include "imgui/imgui.h"

/// <summary>
/// Small layer over ImGui for building overlay windows.
///
/// Register a window once (e.g. from Overlay::RegisterWindows) and draw its contents in the callback:
///
///     Ui::AddWindow("My Window", [] {
///         Ui::Header("Stats");
///         Ui::Field("Level", "%d", level);
///         if (Ui::Button("Do something")) { ... }
///     });
///
/// Every registered window is listed in the main overlay menu where it can be opened and closed.
/// </summary>
namespace Ui {
	struct WindowOptions {
		ImVec2 size = ImVec2(320, 0);       // initial size, 0 = fit to content on that axis
		ImVec2 position = ImVec2(-1, -1);   // initial position, negative = let ImGui place it
		bool open = false;                  // open when the overlay is first shown
		bool show_in_menu = true;           // list it in the main menu
		ImGuiWindowFlags flags = 0;
	};

	struct Window {
		std::string title;
		std::function<void()> draw;
		WindowOptions options;
		bool open;
	};

	/// <summary>Registers a window. The returned reference stays valid for the life of the process</summary>
	Window& AddWindow(const char* title, std::function<void()> draw, WindowOptions options = WindowOptions());

	/// <summary>Finds a registered window by title, null when none matches</summary>
	Window* FindWindowByTitle(const char* title);

	/// <summary>Draws every open window, called once per frame by the overlay</summary>
	void DrawWindows();

	/// <summary>All registered windows in registration order</summary>
	std::vector<Window*>& Windows();

	// ---- components ----

	/// <summary>Bold-ish section title followed by a separator</summary>
	void Header(const char* text);

	/// <summary>"label   value" row, the value is printf formatted and aligned to a common column</summary>
	void Field(const char* label, const char* format, ...);

	/// <summary>Plain or colored text, printf formatted</summary>
	void Text(const char* format, ...);
	void TextColored(ImU32 color, const char* format, ...);

	/// <summary>Button, width 0 = fit to label, -1 = fill the row. Returns true when clicked</summary>
	bool Button(const char* label, float width = 0);

	/// <summary>Checkbox bound to a bool. Returns true when changed</summary>
	bool Toggle(const char* label, bool* value);

	/// <summary>Text input bound to a std::string, grows as needed. Returns true when edited
	/// (or, with ImGuiInputTextFlags_EnterReturnsTrue, when Enter is pressed)</summary>
	bool InputText(const char* label, std::string& value, ImGuiInputTextFlags flags = 0);

	/// <summary>Integer input clamped to [min, max]. Returns true when changed</summary>
	bool InputInt(const char* label, int* value, int min, int max);

	/// <summary>Integer slider. Returns true when changed</summary>
	bool SliderInt(const char* label, int* value, int min, int max);

	/// <summary>Drop-down list. Returns true when the selection changed</summary>
	bool Combo(const char* label, int* index, const std::vector<std::string>& items);

	/// <summary>Shows a tooltip while the previous component is hovered</summary>
	void Tooltip(const char* text);

	/// <summary>Places the next component on the same line as the previous one</summary>
	void SameLine();

	void Separator();
	void Spacing();
}
