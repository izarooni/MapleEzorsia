#include "stdafx.h"
#include "ItemCompare.h"
#include "ClientApi.h"

namespace {
	const int nItemIdOffset = 0x0C; // GW_ItemSlotBase::nItemID, a TSecType<long>
	const int nGenderOffset = 0x11; // CharacterData::characterStat.nGender
	const int nCoatBodyPart = 5; // shared by tops and overalls
	const int nOverallType = 105;

	// call sites of the single item tooltip that should compare against the equipped item instead
	const DWORD dwInventoryToolTipCall = 0x0081D972; // CUIItem::OnMouseMove
	const DWORD dwTradeToolTipCall = 0x007C2A3A; // CTradingRoomDlg::OnMouseMove

	int GetItemId(void* item) {
		return TSecType::get_data(static_cast<char*>(item) + nItemIdOffset, nullptr);
	}

	/// <summary>
	/// Mirrors the NPC shop hover (0x7541C7): when the hovered item is an equip and something is worn in its slot,
	/// shows both tooltips side by side. Returns false when there is nothing to compare against
	/// </summary>
	bool ShowComparison(void* tooltip, int x, int y, void* item, int price) {
		const int item_id = GetItemId(item);
		if (item_id / 1000000 != 1) return false;

		ZRef character_ref = {};
		CWvsContext::get_character_data(*CWvsContext::instance, nullptr, &character_ref);
		char* character = static_cast<char*>(character_ref.p);
		if (character_ref.p) CWvsContext::release_character_data(&character_ref, nullptr, 0);
		if (!character) return false;

		int body_part = 0;
		get_bodypart_from_item(item_id, static_cast<unsigned char>(character[nGenderOffset]), &body_part, 0);
		if (!body_part) return false;

		ZRef equipped_ref = {};
		CharacterData::get_item(character, nullptr, &equipped_ref, 1, -body_part);
		void* equipped = equipped_ref.p;
		if (!equipped) return false;

		// a top and an overall share the coat slot, the client only compares like with like
		bool comparable = body_part != nCoatBodyPart
			|| (GetItemId(equipped) / 10000 == nOverallType) == (item_id / 10000 == nOverallType);
		if (comparable) {
			CUIToolTip::show_item_tooltip_double(tooltip, nullptr, x, y, equipped, item, 0, price);
		}
		CharacterData::release_item(&equipped_ref, nullptr, 0);
		return comparable;
	}

	void __fastcall ShowItemToolTipHook(void* ecx, void* edx, int x, int y, void* item, void* info, int a6, int a7, int price, int a9) {
		if (item && ShowComparison(ecx, x, y, item, price)) return;
		CUIToolTip::show_item_tooltip(ecx, edx, x, y, item, info, a6, a7, price, a9);
	}

	void RedirectCall(DWORD address, void* target) {
		Memory::WriteInt(address + 1, reinterpret_cast<DWORD>(target) - (address + 5));
	}
}

void ItemCompare::ApplyMods() {
	RedirectCall(dwInventoryToolTipCall, ShowItemToolTipHook);
	RedirectCall(dwTradeToolTipCall, ShowItemToolTipHook);
	Logger::Info("[ItemCompare] Inventory and trade equip comparison tooltips enabled");
}
