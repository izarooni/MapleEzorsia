#pragma once
#include <Windows.h>

// v83 client functions, singletons and struct offsets, grouped by their class.

// ZRef<T>, the referenced object pointer follows the ZRefCounted slot
struct ZRef {
	void* padding;
	void* p;
};

namespace CWvsApp {
	// CWvsApp* TSingleton<CWvsApp>::ms_pInstance, main window handle at +4
	void** const instance = reinterpret_cast<void**>(0x00BE7B38);
}

namespace CWvsContext {
	// CWvsContext* TSingleton<CWvsContext>::ms_pInstance
	void** const instance = reinterpret_cast<void**>(0x00BE7918);

	typedef ZRef* (__fastcall* get_character_data_t)(void* ecx, void* edx, ZRef* result);
	const auto get_character_data = reinterpret_cast<get_character_data_t>(0x00425D0B); // CWvsContext::GetCharacterData

	typedef void(__fastcall* release_character_data_t)(ZRef* ecx, void* edx, int unused);
	const auto release_character_data = reinterpret_cast<release_character_data_t>(0x00428C44); // ZRef<CharacterData>::~ZRef
}

namespace CField {
	// g_pStage when it is a CField, null on the login screen, in the cash shop and in the MTS
	typedef void* (__cdecl* get_field_t)();
	const auto get_field = reinterpret_cast<get_field_t>(0x00437A0C);
}

namespace CharacterData {
	typedef ZRef* (__fastcall* get_item_t)(void* ecx, void* edx, ZRef* result, int nTI, int nPOS);
	const auto get_item = reinterpret_cast<get_item_t>(0x004282F7); // CharacterData::GetItem

	typedef void(__fastcall* release_item_t)(ZRef* ecx, void* edx, int unused);
	const auto release_item = reinterpret_cast<release_item_t>(0x00428A50); // ZRef<GW_ItemSlotBase>::~ZRef
}

namespace TSecType {
	typedef int(__fastcall* get_data_t)(void* ecx, void* edx);
	const auto get_data = reinterpret_cast<get_data_t>(0x0042873D); // TSecType<long>::GetData
}

namespace CUIToolTip {
	// shows the equipped item next to the hovered one, used by the NPC shop
	typedef void(__fastcall* show_item_tooltip_double_t)(void* ecx, void* edx, int x, int y, void* pEquipped, void* pItem, int bVertical, int nPrice);
	const auto show_item_tooltip_double = reinterpret_cast<show_item_tooltip_double_t>(0x008EBA5B);

	typedef void(__fastcall* show_item_tooltip_t)(void* ecx, void* edx, int x, int y, void* pItem, void* pInfo, int a6, int a7, int nPrice, int a9);
	const auto show_item_tooltip = reinterpret_cast<show_item_tooltip_t>(0x008F5B20);
}

typedef int(__cdecl* get_bodypart_from_item_t)(int nItemID, int nGender, int* anBodyPart, int bAll);
const auto get_bodypart_from_item = reinterpret_cast<get_bodypart_from_item_t>(0x004606A0);

// focuses an existing window by title, returns non-zero when one was found
typedef int(__cdecl* focus_window_t)(LPCSTR lpWindowName);
const auto focus_window = reinterpret_cast<focus_window_t>(0x00987A6A);

// the client resolves the browser through FindExecutable on a .htm file and WinExecs it, which picks Internet Explorer
typedef int(__cdecl* open_web_site_t)(const char* sUrl, LPCSTR lpWindowName);
const DWORD dwOpenWebSite = 0x00987ACE;
