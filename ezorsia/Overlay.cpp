#include "stdafx.h"
#include "Overlay.h"
#include "OverlayUI.h"
#include "ClientApi.h"
#include "Client.h"

#include <d3d9.h>
#include "imgui/imgui.h"
#include "imgui/imgui_impl_dx9.h"
#include "imgui/imgui_impl_win32.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static bool visible = false;
static bool imgui_initialized = false;
static HWND window_handle = nullptr;
static WNDPROC original_window_proc = nullptr;

// vtable indices
static const int nIDirect3D9_CreateDevice = 16;
static const int nIDirect3DDevice9_Reset = 16;
static const int nIDirect3DDevice9_Present = 17;

typedef IDirect3D9* (WINAPI* direct3d_create9_t)(UINT);
typedef HRESULT(WINAPI* create_device_t)(IDirect3D9*, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS*, IDirect3DDevice9**);
typedef HRESULT(WINAPI* reset_t)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
typedef HRESULT(WINAPI* present_t)(IDirect3DDevice9*, const RECT*, const RECT*, HWND, const RGNDATA*);

static direct3d_create9_t direct3d_create9 = nullptr;
static create_device_t create_device = nullptr;
static reset_t reset = nullptr;
static present_t present = nullptr;

static void* GetVirtualFunction(void* instance, int index) {
	return (*reinterpret_cast<void***>(instance))[index];
}

#pragma region windows
static bool show_demo_window = false;

void Overlay::RegisterWindows() {
	// main menu, lists every other registered window
	Ui::WindowOptions menu_options;
	menu_options.size = ImVec2(260, 0);
	menu_options.position = ImVec2(10, 10);
	menu_options.open = true;
	menu_options.show_in_menu = false;
	menu_options.flags = ImGuiWindowFlags_AlwaysAutoResize;
	Ui::AddWindow("Ezorsia", [] {
		Ui::Header("Windows");
		for (Ui::Window* window : Ui::Windows()) {
			if (window->options.show_in_menu) Ui::Toggle(window->title.c_str(), &window->open);
		}
		Ui::Toggle("ImGui Demo", &show_demo_window);
		Ui::Tooltip("Every ImGui widget with its source, a reference for building windows");
		Ui::Spacing();
		if (Ui::Button("Hide overlay", -1)) Overlay::Toggle();
	}, menu_options);

	Ui::AddWindow("Client", [] {
		const ImGuiIO& io = ImGui::GetIO();
		Ui::Header("Display");
		Ui::Field("Resolution", "%dx%d", Client::m_nGameWidth, Client::m_nGameHeight);
		Ui::Field("Frame rate", "%.0f fps", io.Framerate);
		Ui::Header("Session");
		Ui::Field("In a field", "%s", CField::get_field() ? "yes" : "no");
	});
}
#pragma endregion

#pragma region toggle key
struct ToggleKey {
	UINT vk;
	bool ctrl, shift, alt;
};
static ToggleKey toggle_key = { VK_F12, false, false, false };

static std::string ToLower(std::string text) {
	for (char& c : text) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
	return text;
}

static std::string Trim(const std::string& text) {
	const size_t begin = text.find_first_not_of(" \t");
	if (begin == std::string::npos) return "";
	return text.substr(begin, text.find_last_not_of(" \t") - begin + 1);
}

static UINT ParseKeyName(const std::string& name) {
	if (name.empty()) return 0;
	const std::string key = ToLower(name);

	if (key.size() == 1) {
		const char c = key[0];
		if (c >= 'a' && c <= 'z') return 'A' + (c - 'a');
		if (c >= '0' && c <= '9') return c;
		const SHORT scan = VkKeyScanA(c); // symbols, by the current keyboard layout
		if (scan != -1 && (scan & 0xFF00) == 0) return scan & 0xFF; // reject symbols that need shift (e.g. '?')
		return 0;
	}
	if (key.size() > 2 && key[0] == '0' && key[1] == 'x') {
		const unsigned long code = strtoul(key.c_str(), nullptr, 16);
		return code > 0 && code < 0xFF ? code : 0;
	}
	if (key[0] == 'f' && key.size() <= 3 && isdigit(static_cast<unsigned char>(key[1]))) {
		const int n = atoi(key.c_str() + 1);
		return n >= 1 && n <= 24 ? VK_F1 + n - 1 : 0;
	}
	if (key.size() == 7 && key.compare(0, 6, "numpad") == 0 && isdigit(static_cast<unsigned char>(key[6]))) {
		return VK_NUMPAD0 + (key[6] - '0');
	}

	static const struct { const char* name; UINT vk; } names[] = {
		{ "insert", VK_INSERT }, { "ins", VK_INSERT }, { "delete", VK_DELETE }, { "del", VK_DELETE },
		{ "home", VK_HOME }, { "end", VK_END }, { "pageup", VK_PRIOR }, { "pgup", VK_PRIOR },
		{ "pagedown", VK_NEXT }, { "pgdn", VK_NEXT }, { "up", VK_UP }, { "down", VK_DOWN },
		{ "left", VK_LEFT }, { "right", VK_RIGHT }, { "tab", VK_TAB }, { "space", VK_SPACE },
		{ "enter", VK_RETURN }, { "backspace", VK_BACK }, { "escape", VK_ESCAPE }, { "esc", VK_ESCAPE },
		{ "pause", VK_PAUSE }, { "scrolllock", VK_SCROLL }, { "capslock", VK_CAPITAL },
		{ "slash", VK_OEM_2 }, { "backslash", VK_OEM_5 }, { "tilde", VK_OEM_3 }, { "grave", VK_OEM_3 },
		{ "minus", VK_OEM_MINUS }, { "equals", VK_OEM_PLUS }, { "comma", VK_OEM_COMMA }, { "period", VK_OEM_PERIOD },
		{ "semicolon", VK_OEM_1 }, { "quote", VK_OEM_7 }, { "lbracket", VK_OEM_4 }, { "rbracket", VK_OEM_6 },
		{ "multiply", VK_MULTIPLY }, { "add", VK_ADD }, { "subtract", VK_SUBTRACT }, { "divide", VK_DIVIDE },
		{ "decimal", VK_DECIMAL },
	};
	for (const auto& entry : names) {
		if (key == entry.name) return entry.vk;
	}
	return 0;
}

bool Overlay::SetToggleKey(const std::string& binding) {
	ToggleKey parsed = { 0, false, false, false };
	size_t start = 0;
	while (true) {
		const size_t plus = binding.find('+', start + 1); // start + 1 so a lone "+" stays a key name
		const std::string part = Trim(binding.substr(start, plus == std::string::npos ? std::string::npos : plus - start));
		const std::string lower = ToLower(part);
		if (plus == std::string::npos) {
			parsed.vk = ParseKeyName(part);
			break;
		}
		if (lower == "ctrl" || lower == "control") parsed.ctrl = true;
		else if (lower == "shift") parsed.shift = true;
		else if (lower == "alt") parsed.alt = true;
		else return false;
		start = plus + 1;
	}
	if (parsed.vk == 0 || parsed.vk == VK_CONTROL || parsed.vk == VK_SHIFT || parsed.vk == VK_MENU) return false;

	toggle_key = parsed;
	return true;
}

static bool IsToggleKey(WPARAM vk) {
	return vk == toggle_key.vk
		&& ((GetKeyState(VK_CONTROL) & 0x8000) != 0) == toggle_key.ctrl
		&& ((GetKeyState(VK_SHIFT) & 0x8000) != 0) == toggle_key.shift
		&& ((GetKeyState(VK_MENU) & 0x8000) != 0) == toggle_key.alt;
}
#pragma endregion

static LRESULT CALLBACK HookWindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	// the toggle key (overlay_key in config.ini) is swallowed so the game never sees it,
	// unless an overlay text box is focused and wants the keystroke
	static bool swallow_keyup = false;
	if ((uMsg == WM_KEYDOWN || uMsg == WM_SYSKEYDOWN) && IsToggleKey(wParam)
		&& !(visible && imgui_initialized && ImGui::GetIO().WantTextInput)) {
		if (!(lParam & 0x40000000)) Overlay::Toggle(); // ignore auto-repeat
		swallow_keyup = true;
		// TranslateMessage already queued the key's character, drop it so it doesn't reach the game's text boxes
		MSG pending;
		PeekMessageA(&pending, hWnd, WM_CHAR, WM_SYSDEADCHAR, PM_REMOVE);
		return 0;
	}
	if ((uMsg == WM_KEYUP || uMsg == WM_SYSKEYUP) && swallow_keyup && wParam == toggle_key.vk) {
		swallow_keyup = false;
		return 0;
	}

	if (visible && imgui_initialized) {
		ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam);

		const ImGuiIO& io = ImGui::GetIO();
		const bool is_mouse = uMsg >= WM_MOUSEFIRST && uMsg <= WM_MOUSELAST;
		const bool is_keyboard = uMsg >= WM_KEYFIRST && uMsg <= WM_KEYLAST;
		if ((is_mouse && io.WantCaptureMouse) || (is_keyboard && io.WantCaptureKeyboard)) {
			return 0;
		}
	}

	return CallWindowProcA(original_window_proc, hWnd, uMsg, wParam, lParam);
}

static void InitializeImGui(IDirect3DDevice9* device) {
	D3DDEVICE_CREATION_PARAMETERS params;
	if (FAILED(device->GetCreationParameters(&params)) || params.hFocusWindow == nullptr) {
		Logger::Warn("[Overlay] Failed to get the device window");
		return;
	}
	window_handle = params.hFocusWindow;

	ImGui::CreateContext();
	ImGui::GetIO().IniFilename = nullptr; // don't write imgui.ini into the client folder
	ImGui::StyleColorsDark();
	ImGui_ImplWin32_Init(window_handle);
	ImGui_ImplDX9_Init(device);

	// the client's window is ANSI, subclass it with the ANSI functions so WM_CHAR stays in its code page
	original_window_proc = reinterpret_cast<WNDPROC>(SetWindowLongPtrA(window_handle, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(HookWindowProc)));
	if (original_window_proc == nullptr) {
		Logger::Warn("[Overlay] Failed SetWindowLongPtr (%d)", GetLastError());
	}

	imgui_initialized = true;
	Logger::Info("[Overlay] ImGui initialized");
}

static HRESULT WINAPI HookPresent(IDirect3DDevice9* device, const RECT* src, const RECT* dest, HWND dest_window, const RGNDATA* dirty) {
	if (!imgui_initialized) InitializeImGui(device);

	if (imgui_initialized && visible) {
		ImGui_ImplDX9_NewFrame();
		ImGui_ImplWin32_NewFrame();
		ImGui::GetIO().MouseDrawCursor = true; // the client hides the system cursor
		ImGui::NewFrame();

		Ui::DrawWindows();
		if (show_demo_window) ImGui::ShowDemoWindow(&show_demo_window);

		ImGui::EndFrame();
		if (SUCCEEDED(device->BeginScene())) {
			ImGui::Render();
			ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
			device->EndScene();
		}
	}

	return present(device, src, dest, dest_window, dirty);
}

static HRESULT WINAPI HookReset(IDirect3DDevice9* device, D3DPRESENT_PARAMETERS* params) {
	if (imgui_initialized) ImGui_ImplDX9_InvalidateDeviceObjects();
	HRESULT result = reset(device, params);
	if (imgui_initialized && SUCCEEDED(result)) ImGui_ImplDX9_CreateDeviceObjects();
	return result;
}

static HRESULT WINAPI HookCreateDevice(IDirect3D9* d3d, UINT adapter, D3DDEVTYPE type, HWND focus_window, DWORD flags, D3DPRESENT_PARAMETERS* params, IDirect3DDevice9** out_device) {
	HRESULT result = create_device(d3d, adapter, type, focus_window, flags, params, out_device);
	if (SUCCEEDED(result) && present == nullptr) {
		present = reinterpret_cast<present_t>(GetVirtualFunction(*out_device, nIDirect3DDevice9_Present));
		reset = reinterpret_cast<reset_t>(GetVirtualFunction(*out_device, nIDirect3DDevice9_Reset));
		Memory::SetHook(true, reinterpret_cast<void**>(&present), HookPresent);
		Memory::SetHook(true, reinterpret_cast<void**>(&reset), HookReset);
		Logger::Info("[Overlay] IDirect3DDevice9 hooked");
	}
	return result;
}

static IDirect3D9* WINAPI HookDirect3DCreate9(UINT sdk_version) {
	IDirect3D9* d3d = direct3d_create9(sdk_version);
	if (d3d != nullptr && create_device == nullptr) {
		create_device = reinterpret_cast<create_device_t>(GetVirtualFunction(d3d, nIDirect3D9_CreateDevice));
		Memory::SetHook(true, reinterpret_cast<void**>(&create_device), HookCreateDevice);
		Logger::Info("[Overlay] IDirect3D9::CreateDevice hooked");
	}
	return d3d;
}

void Overlay::Toggle() {
	visible = !visible;
	if (visible) {
		// the menu is the only way back to the other windows, so it comes back if it was closed
		if (Ui::Window* menu = Ui::FindWindowByTitle("Ezorsia")) menu->open = true;
	}
	Logger::Info("[Overlay] %s", visible ? "Shown" : "Hidden");
}

bool Overlay::IsVisible() {
	return visible;
}

void Overlay::Install() {
	RegisterWindows();

	HMODULE d3d9 = LoadLibraryA("d3d9.dll");
	if (d3d9 == nullptr) {
		Logger::Warn("[Overlay] Failed to load d3d9.dll");
		return;
	}

	direct3d_create9 = reinterpret_cast<direct3d_create9_t>(GetProcAddress(d3d9, "Direct3DCreate9"));
	if (direct3d_create9 == nullptr) {
		Logger::Warn("[Overlay] Failed to find Direct3DCreate9");
		return;
	}

	Memory::SetHook(true, reinterpret_cast<void**>(&direct3d_create9), HookDirect3DCreate9);
	Logger::Info("[Overlay] Direct3DCreate9 hooked (requires d3d8to9 as d3d8.dll)");
}
