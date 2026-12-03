#include "stdafx.h"
#include "QualityOfLife.h"
#include "ClientApi.h"

#include <shellapi.h>
#pragma comment(lib, "shell32.lib")

#pragma region default browser
static auto open_web_site = reinterpret_cast<open_web_site_t>(dwOpenWebSite);

static int __cdecl OpenWebSiteHook(const char* sUrl, LPCSTR lpWindowName) {
	char* app = static_cast<char*>(*CWvsApp::instance);
	if (app) {
		ShowWindow(*reinterpret_cast<HWND*>(app + 4), SW_MINIMIZE);
	}
	if (lpWindowName && focus_window(lpWindowName)) {
		return 1;
	}
	ShellExecuteA(nullptr, "open", sUrl, nullptr, nullptr, SW_SHOWNORMAL);
	return 0;
}
#pragma endregion

#pragma region GetAdaptersInfo
// CLogin::GetLocalMacAddressWithHDDSerialNo (0x5FCDED) runs from CLogin::SendSelectCharPacket. Its GetAdaptersInfo call
// goes through IPHLPAPI's delay-load stubs, and on some systems every IPHLPAPI delay import fails to resolve by
// character select: the stub jumps to 0 and the client dies. The adapter list is read once while the DLL loads and the
// client's call is answered from that copy, so IPHLPAPI is never entered at character select.
// A failed read leaves an empty list instead of the uninitialized stack buffer.
static const DWORD dwGetAdaptersInfoCall = 0x005FCE2D; // call GetAdaptersInfo (E8 rel32)
typedef DWORD(WINAPI* get_adapters_info_t)(void* adapterInfo, PULONG sizePointer);

// IP_ADAPTER_INFO is 640 bytes; Next is its first field and the client only reads Type, AddressLength and Address
static const size_t nAdapterInfoSize = 640;
static BYTE* cached_adapters = nullptr;
static size_t cached_adapter_count = 0;

static DWORD WINAPI SafeGetAdaptersInfo(void* adapterInfo, PULONG sizePointer) {
	memset(adapterInfo, 0, *sizePointer);
	size_t count = min(cached_adapter_count, *sizePointer / nAdapterInfoSize);
	BYTE* out = static_cast<BYTE*>(adapterInfo);
	for (size_t i = 0; i < count; i++) {
		BYTE* entry = out + i * nAdapterInfoSize;
		memcpy(entry, cached_adapters + i * nAdapterInfoSize, nAdapterInfoSize);
		*reinterpret_cast<BYTE**>(entry) = i + 1 < count ? entry + nAdapterInfoSize : nullptr;
	}
	return count ? NO_ERROR : ERROR_NO_DATA;
}

static void CacheAdaptersInfo() {
	HMODULE iphlpapi = LoadLibraryA("iphlpapi.dll");
	auto get_adapters_info = iphlpapi ? reinterpret_cast<get_adapters_info_t>(GetProcAddress(iphlpapi, "GetAdaptersInfo")) : nullptr;
	if (!get_adapters_info) {
		Logger::Warn("[QoL] GetAdaptersInfo unavailable, character select sends no MAC address");
		return;
	}

	ULONG size = 0;
	if (get_adapters_info(nullptr, &size) != ERROR_BUFFER_OVERFLOW || size == 0) return;
	BYTE* list = static_cast<BYTE*>(malloc(size));
	if (!list) return;
	if (get_adapters_info(list, &size) == NO_ERROR) {
		size_t count = 0;
		for (BYTE* a = list; a; a = *reinterpret_cast<BYTE**>(a)) count++;
		cached_adapters = static_cast<BYTE*>(malloc(count * nAdapterInfoSize));
		if (cached_adapters) {
			size_t i = 0;
			for (BYTE* a = list; a; a = *reinterpret_cast<BYTE**>(a), i++) {
				memcpy(cached_adapters + i * nAdapterInfoSize, a, nAdapterInfoSize);
			}
			cached_adapter_count = count;
		}
	}
	free(list);
	Logger::Info("[QoL] Cached %u network adapters for character select", (unsigned)cached_adapter_count);
}
#pragma endregion

void QualityOfLife::ApplyMods() {
	// open web pages in the system default browser instead of Internet Explorer
	Memory::SetHook(true, reinterpret_cast<void**>(&open_web_site), OpenWebSiteHook);
	Logger::Info("[QoL] Web pages open in the default browser");

	// CShopDlg::OnKey (0x7543C8) only swallows Enter/Esc when [this+0BCh] is set; otherwise it falls through
	// to CDialog::OnKey, which treats Enter as OK and closes the shop. Rewritten (same 27 bytes) to check for
	// Enter first and return, then run the original check unchanged so Esc behaves as before.
	// Sub-dialogs (e.g. the quantity prompt) have their own OnKey, so Enter still confirms there.
	static const BYTE shop_on_key[27] = {
		0x83, 0x7D, 0x08, 0x0D,                    // cmp dword ptr [ebp+8], 0Dh
		0x74, 0x20,                                // jz  0x7543F1 (return)
		0x83, 0xB9, 0xBC, 0x00, 0x00, 0x00, 0x00,  // cmp dword ptr [ecx+0BCh], 0
		0x74, 0x0C,                                // jz  0x7543E6 (CDialog::OnKey)
		0xF6, 0x45, 0x0F, 0x80,                    // test byte ptr [ebp+0Fh], 80h
		0x75, 0x06,                                // jnz 0x7543E6
		0x83, 0x7D, 0x08, 0x1B,                    // cmp dword ptr [ebp+8], 1Bh
		0x74, 0x0B                                 // jz  0x7543F1
	};
	memcpy(reinterpret_cast<void*>(0x007543CB), shop_on_key, sizeof(shop_on_key));
	Logger::Info("[QoL] Enter no longer closes the NPC shop");

	// CCtrlEdit text insert (0x4CA115): typing over a selection deleted it via sub_4CACDA(this, 1), which also copies
	// the selection to the clipboard. After a failed login the password field is fully selected, so the next keystroke
	// leaked the typed password to the clipboard. push 1 -> push 0 (Ctrl+C / Ctrl+X are unaffected)
	Memory::WriteByte(0x004CA151 + 1, 0x00);
	Logger::Info("[QoL] Typing over selected text no longer copies it to the clipboard");

	CacheAdaptersInfo();
	Memory::WriteInt(dwGetAdaptersInfoCall + 1, reinterpret_cast<DWORD>(&SafeGetAdaptersInfo) - (dwGetAdaptersInfoCall + 5));
}
