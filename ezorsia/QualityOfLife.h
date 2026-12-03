#pragma once
class QualityOfLife {
public:
	/// <summary>
	/// Opens web pages in the default browser, keeps Enter from closing NPC shops, stops the login password
	/// leaking to the clipboard and keeps character select from crashing in GetAdaptersInfo
	/// </summary>
	static void ApplyMods();
};
