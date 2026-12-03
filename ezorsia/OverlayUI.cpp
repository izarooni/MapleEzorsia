#include "stdafx.h"
#include "OverlayUI.h"
#include <cstdarg>
#include <memory>

namespace Ui {
	static std::vector<std::unique_ptr<Window>> windows_storage;
	static std::vector<Window*> windows;

	// column where Field values start, wide enough for most labels
	static const float fFieldValueColumn = 140.0f;

	Window& AddWindow(const char* title, std::function<void()> draw, WindowOptions options) {
		windows_storage.push_back(std::make_unique<Window>(Window{ title, std::move(draw), options, options.open }));
		windows.push_back(windows_storage.back().get());
		return *windows.back();
	}

	Window* FindWindowByTitle(const char* title) {
		for (Window* window : windows) {
			if (window->title == title) return window;
		}
		return nullptr;
	}

	std::vector<Window*>& Windows() {
		return windows;
	}

	void DrawWindows() {
		for (Window* window : windows) {
			if (!window->open) continue;

			const WindowOptions& options = window->options;
			ImGui::SetNextWindowSize(options.size, ImGuiCond_FirstUseEver);
			if (options.position.x >= 0 && options.position.y >= 0) {
				ImGui::SetNextWindowPos(options.position, ImGuiCond_FirstUseEver);
			}
			if (ImGui::Begin(window->title.c_str(), &window->open, options.flags)) {
				if (window->draw) window->draw();
			}
			ImGui::End();
		}
	}

	void Header(const char* text) {
		ImGui::Spacing();
		ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "%s", text);
		ImGui::Separator();
	}

	void Field(const char* label, const char* format, ...) {
		ImGui::TextUnformatted(label);
		ImGui::SameLine(fFieldValueColumn);
		va_list args;
		va_start(args, format);
		ImGui::TextV(format, args);
		va_end(args);
	}

	void Text(const char* format, ...) {
		va_list args;
		va_start(args, format);
		ImGui::TextWrappedV(format, args);
		va_end(args);
	}

	void TextColored(ImU32 color, const char* format, ...) {
		va_list args;
		va_start(args, format);
		ImGui::TextColoredV(ImGui::ColorConvertU32ToFloat4(color), format, args);
		va_end(args);
	}

	bool Button(const char* label, float width) {
		return ImGui::Button(label, ImVec2(width, 0));
	}

	bool Toggle(const char* label, bool* value) {
		return ImGui::Checkbox(label, value);
	}

	static int ResizeStringCallback(ImGuiInputTextCallbackData* data) {
		if (data->EventFlag == ImGuiInputTextFlags_CallbackResize) {
			auto* value = static_cast<std::string*>(data->UserData);
			value->resize(data->BufTextLen);
			data->Buf = &(*value)[0];
		}
		return 0;
	}

	bool InputText(const char* label, std::string& value, ImGuiInputTextFlags flags) {
		flags |= ImGuiInputTextFlags_CallbackResize;
		return ImGui::InputText(label, &value[0], value.capacity() + 1, flags, ResizeStringCallback, &value);
	}

	bool InputInt(const char* label, int* value, int min, int max) {
		const int before = *value;
		ImGui::InputInt(label, value);
		if (*value < min) *value = min;
		if (*value > max) *value = max;
		return *value != before;
	}

	bool SliderInt(const char* label, int* value, int min, int max) {
		return ImGui::SliderInt(label, value, min, max);
	}

	bool Combo(const char* label, int* index, const std::vector<std::string>& items) {
		const char* preview = *index >= 0 && *index < static_cast<int>(items.size()) ? items[*index].c_str() : "";
		bool changed = false;
		if (ImGui::BeginCombo(label, preview)) {
			for (int i = 0; i < static_cast<int>(items.size()); i++) {
				const bool selected = i == *index;
				if (ImGui::Selectable(items[i].c_str(), selected)) {
					changed = *index != i;
					*index = i;
				}
				if (selected) ImGui::SetItemDefaultFocus();
			}
			ImGui::EndCombo();
		}
		return changed;
	}

	void Tooltip(const char* text) {
		if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", text);
	}

	void SameLine() { ImGui::SameLine(); }
	void Separator() { ImGui::Separator(); }
	void Spacing() { ImGui::Spacing(); }
}
