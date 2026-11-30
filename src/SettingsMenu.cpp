// Bury - Take Bodies - SKSE corpse prompts
// Copyright (C) 2026 StinkyPumpkin
// SPDX-License-Identifier: GPL-3.0-or-later
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation, either version 3 of the
// License, or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without
// even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
// General Public License for more details.
//
// You should have received a copy of the GNU General Public License along with this program. If
// not, see <https://www.gnu.org/licenses/>.

#include "pch.h"
#include "SettingsMenu.h"
#include "Settings.h"
#include "PromptManager.h"

#include <chrono>

#include "SKSEMenuFramework.h"

namespace
{
	using PFR::Settings;

	// One key setting: what the page shows, where it lives in the ini, which Settings value.
	struct KeySetting
	{
		const char*                  label;
		const char*                  section;
		const char*                  key;
		std::atomic<int32_t> Settings::*value;
		bool                         canUnmap;
	};

	enum KeyRow : int
	{
		kNoRow = -1,
		kReveal = 0,
		kLay,
		kResurrect,
		kGrave,
		kKeyRows
	};

	const KeySetting kKeys[kKeyRows] = {
		// no Unmap: with "prompts only while holding Reveal" on, no reveal key = no prompts at all
		{ "Reveal the prompts (hold)", "Grave", "graveDestroyModifier", &Settings::graveDestroyModifier, false },
		{ "Lay to Rest (tap) / Bury (hold)", "Hotkeys", "layToRestKeyboard", &Settings::layKeyboard, true },
		{ "Resurrect (tap) / Take Body (hold)", "Hotkeys", "resurrectKeyboard", &Settings::resurrectKeyboard, true },
		{ "Destroy Grave / Dig Up (hold)", "Grave", "graveDestroyKey", &Settings::graveDestroyKey, true },
	};

	const KeySetting kPads[] = {
		{ "Reveal the prompts (hold)", "Hotkeys", "revealGamepad", &Settings::revealGamepad, true },
		{ "Lay to Rest / Bury", "Hotkeys", "layToRestGamepad", &Settings::layGamepad, true },
		{ "Resurrect / Take Body", "Hotkeys", "resurrectGamepad", &Settings::resurrectGamepad, true },
		{ "Destroy Grave / Dig Up", "Grave", "graveDestroyGamepad", &Settings::graveDestroyGamepad, true },
	};

	// SKSE gamepad key codes 266-281, in order; index 0 = off (-1).
	const char* const kPadNames[] = { "Off", "D-pad up", "D-pad down", "D-pad left", "D-pad right", "Start", "Back",
		"Left stick click", "Right stick click", "LB", "RB", "A", "B", "X", "Y", "LT", "RT" };
	constexpr int kPadNameCount = static_cast<int>(std::size(kPadNames));
	constexpr int32_t kFirstPadCode = 266;
	constexpr int32_t kLastPadCode = 281;

	std::string KeyName(int32_t a_code)
	{
		switch (a_code) {
		case 0x01: return "Esc";
		case 0x02: return "1";
		case 0x03: return "2";
		case 0x04: return "3";
		case 0x05: return "4";
		case 0x06: return "5";
		case 0x07: return "6";
		case 0x08: return "7";
		case 0x09: return "8";
		case 0x0A: return "9";
		case 0x0B: return "0";
		case 0x0C: return "-";
		case 0x0D: return "=";
		case 0x0E: return "Backspace";
		case 0x0F: return "Tab";
		case 0x10: return "Q";
		case 0x11: return "W";
		case 0x12: return "E";
		case 0x13: return "R";
		case 0x14: return "T";
		case 0x15: return "Y";
		case 0x16: return "U";
		case 0x17: return "I";
		case 0x18: return "O";
		case 0x19: return "P";
		case 0x1A: return "[";
		case 0x1B: return "]";
		case 0x1C: return "Enter";
		case 0x1D: return "LCtrl";
		case 0x1E: return "A";
		case 0x1F: return "S";
		case 0x20: return "D";
		case 0x21: return "F";
		case 0x22: return "G";
		case 0x23: return "H";
		case 0x24: return "J";
		case 0x25: return "K";
		case 0x26: return "L";
		case 0x27: return ";";
		case 0x28: return "'";
		case 0x29: return "`";
		case 0x2A: return "LShift";
		case 0x2B: return "\\";
		case 0x2C: return "Z";
		case 0x2D: return "X";
		case 0x2E: return "C";
		case 0x2F: return "V";
		case 0x30: return "B";
		case 0x31: return "N";
		case 0x32: return "M";
		case 0x33: return ",";
		case 0x34: return ".";
		case 0x35: return "/";
		case 0x36: return "RShift";
		case 0x37: return "Num*";
		case 0x38: return "LAlt";
		case 0x39: return "Space";
		case 0x3A: return "CapsLock";
		case 0x3B: return "F1";
		case 0x3C: return "F2";
		case 0x3D: return "F3";
		case 0x3E: return "F4";
		case 0x3F: return "F5";
		case 0x40: return "F6";
		case 0x41: return "F7";
		case 0x42: return "F8";
		case 0x43: return "F9";
		case 0x44: return "F10";
		case 0x45: return "NumLock";
		case 0x46: return "ScrollLock";
		case 0x47: return "Num7";
		case 0x48: return "Num8";
		case 0x49: return "Num9";
		case 0x4A: return "Num-";
		case 0x4B: return "Num4";
		case 0x4C: return "Num5";
		case 0x4D: return "Num6";
		case 0x4E: return "Num+";
		case 0x4F: return "Num1";
		case 0x50: return "Num2";
		case 0x51: return "Num3";
		case 0x52: return "Num0";
		case 0x53: return "Num.";
		case 0x57: return "F11";
		case 0x58: return "F12";
		case 0x64: return "F13";
		case 0x65: return "F14";
		case 0x66: return "F15";
		case 0x67: return "F16";
		case 0x68: return "F17";
		case 0x69: return "F18";
		case 0x6A: return "F19";
		case 0x6B: return "F20";
		case 0x6C: return "F21";
		case 0x6D: return "F22";
		case 0x6E: return "F23";
		case 0x76: return "F24";
		case 0x9C: return "NumEnter";
		case 0x9D: return "RCtrl";
		case 0xB5: return "Num/";
		case 0xB8: return "RAlt";
		case 0xC7: return "Home";
		case 0xC8: return "Up";
		case 0xC9: return "PgUp";
		case 0xCB: return "Left";
		case 0xCD: return "Right";
		case 0xCF: return "End";
		case 0xD0: return "Down";
		case 0xD1: return "PgDn";
		case 0xD2: return "Insert";
		case 0xD3: return "Delete";
		default: break;
		}
		if (a_code < 0) {
			return "Off";
		}
		return std::format("Key {}", a_code);
	}

	// ---- press-to-bind, the way PEM / TFCam / DefeatMenu do it ----------------------------
	// SKSE Menu Framework takes the keyboard while its menu is open, so an engine input sink
	// never sees the key; it is caught through SKSEMenuFramework::AddInputEvent instead.
	std::atomic<int>          g_armedRow{ kNoRow };  // the key row waiting for a key
	std::atomic<int32_t>      g_caughtKey{ -1 };     // the key caught for it
	std::atomic<std::int64_t> g_lastRenderMs{ 0 };   // the page was drawn this recently

	std::int64_t NowMs()
	{
		using namespace std::chrono;
		return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
	}

	bool __stdcall OnMenuInput(RE::InputEvent* a_event)
	{
		if (g_armedRow.load() == kNoRow || !a_event) {
			return false;
		}
		// The menu was closed while a row waited for a key: forget it, so the next key in the
		// game is not swallowed.
		if (NowMs() - g_lastRenderMs.load() > 500) {
			g_armedRow.store(kNoRow);
			return false;
		}
		for (auto* e = a_event; e; e = e->next) {
			if (e->GetEventType() != RE::INPUT_EVENT_TYPE::kButton) {
				continue;
			}
			auto* button = e->AsButtonEvent();
			if (!button || !button->IsDown() || button->GetDevice() != RE::INPUT_DEVICE::kKeyboard) {
				continue;
			}
			const auto code = static_cast<int32_t>(button->GetIDCode());
			if (code == 0x01) {
				// SKSE Menu Framework closes its window on Esc before the mods see the key, so
				// Esc can only cancel together with closing; the page says to click again instead.
				g_armedRow.store(kNoRow);
			} else {
				g_caughtKey.store(code);
			}
			return true;  // the key does not also reach the menu
		}
		return false;
	}

	// Shown prompts point at the key arrays: rebuild them on the main thread.
	void QueuePromptRefresh()
	{
		if (auto* tasks = SKSE::GetTaskInterface()) {
			tasks->AddTask([] { PromptManager::RefreshHotkeys(); });
		}
	}

	void SetKey(const KeySetting& a_setting, int32_t a_code)
	{
		auto& settings = Settings::GetSingleton();
		if ((settings.*a_setting.value).exchange(a_code) == a_code) {
			return;
		}
		settings.Save(a_setting.section, a_setting.key, a_code);
		QueuePromptRefresh();
	}

	void TakeCaughtKey()
	{
		const int row = g_armedRow.load();
		if (row == kNoRow) {
			return;
		}
		const int32_t code = g_caughtKey.exchange(-1);
		if (code < 0) {
			return;
		}
		g_armedRow.store(kNoRow);
		SetKey(kKeys[row], code);
	}

	float LabelWidth()
	{
		return ImGuiMCP::GetFontSize() * 17.0f;
	}

	void KeyRowUI(int a_row)
	{
		const auto& setting = kKeys[a_row];
		const int32_t code = (Settings::GetSingleton().*setting.value).load();
		const bool waiting = g_armedRow.load() == a_row;

		ImGuiMCP::PushID(setting.key);
		ImGuiMCP::AlignTextToFramePadding();
		ImGuiMCP::Text("%s", setting.label);
		ImGuiMCP::SameLine(LabelWidth());
		const std::string button = (waiting ? std::string("Press a key...") : KeyName(code)) + "##bind";
		if (ImGuiMCP::Button(button.c_str(), ImGuiMCP::ImVec2{ ImGuiMCP::GetFontSize() * 7.0f, 0.0f })) {
			if (waiting) {
				g_armedRow.store(kNoRow);
			} else {
				g_caughtKey.store(-1);
				g_armedRow.store(a_row);
			}
		}
		if (setting.canUnmap) {
			ImGuiMCP::SameLine();
			if (ImGuiMCP::SmallButton("Unmap")) {
				if (waiting) {
					g_armedRow.store(kNoRow);
				}
				SetKey(setting, -1);
			}
		}
		if (waiting) {
			ImGuiMCP::SameLine();
			ImGuiMCP::TextDisabled("click it again to cancel");
		}
		ImGuiMCP::PopID();
	}

	void PadRowUI(const KeySetting& a_setting)
	{
		const int32_t code = (Settings::GetSingleton().*a_setting.value).load();
		int index = (code >= kFirstPadCode && code <= kLastPadCode) ? code - kFirstPadCode + 1 : 0;

		ImGuiMCP::PushID(a_setting.key);
		ImGuiMCP::AlignTextToFramePadding();
		ImGuiMCP::Text("%s", a_setting.label);
		ImGuiMCP::SameLine(LabelWidth());
		ImGuiMCP::SetNextItemWidth(ImGuiMCP::GetFontSize() * 9.0f);
		if (ImGuiMCP::Combo("##pad", &index, kPadNames, kPadNameCount)) {
			SetKey(a_setting, index == 0 ? -1 : kFirstPadCode + index - 1);
		}
		if (code >= 0 && index == 0) {
			ImGuiMCP::SameLine();
			ImGuiMCP::TextDisabled("(the ini has %d)", code);
		}
		ImGuiMCP::PopID();
	}

	void Toggle(const char* a_label, const char* a_section, const char* a_key, std::atomic<bool>& a_value, bool a_refreshPrompts = false)
	{
		bool value = a_value.load();
		if (ImGuiMCP::Checkbox(a_label, &value)) {
			a_value.store(value);
			Settings::GetSingleton().Save(a_section, a_key, value);
			if (a_refreshPrompts) {
				QueuePromptRefresh();
			}
		}
	}

	void Warning(const char* a_text)
	{
		ImGuiMCP::TextColored(ImGuiMCP::ImVec4{ 1.0f, 0.75f, 0.3f, 1.0f }, "%s", a_text);
	}

	void __stdcall RenderSettings()
	{
		g_lastRenderMs.store(NowMs());
		TakeCaughtKey();
		auto& s = Settings::GetSingleton();

		ImGuiMCP::SeparatorText("Keys");
		ImGuiMCP::TextDisabled("Click a key, then press the new one. Click it again to cancel. Unmap hides that prompt.");
		for (int row = 0; row < kKeyRows; ++row) {
			KeyRowUI(row);
		}
		ImGuiMCP::AlignTextToFramePadding();
		ImGuiMCP::Text("Edit Epitaph on a grave");
		ImGuiMCP::SameLine(LabelWidth());
		ImGuiMCP::TextDisabled("uses the Lay to Rest key");

		const int32_t reveal = s.graveDestroyModifier.load();
		const int32_t lay = s.layKeyboard.load();
		const int32_t resurrect = s.resurrectKeyboard.load();
		const int32_t grave = s.graveDestroyKey.load();
		if (lay >= 0 && lay == resurrect) {
			Warning("Lay to Rest and Resurrect are on the same key - give them different keys.");
		}
		if (reveal >= 0 && (reveal == lay || reveal == resurrect || reveal == grave)) {
			Warning("The reveal key is also an action key - give them different keys.");
		}

		ImGuiMCP::SeparatorText("Controller");
		ImGuiMCP::TextDisabled("Pick a button. Every button keeps its normal game action too.");
		for (const auto& pad : kPads) {
			PadRowUI(pad);
		}

		ImGuiMCP::SeparatorText("Prompts");
		Toggle("Show the prompts only while holding Reveal", "General", "shiftGatesPrompts", s.shiftGatesPrompts, true);
		Toggle("Hide QuickLoot while holding Reveal", "General", "hideQuickLootWhileRevealing", s.hideQuickLootWhileRevealing);

		ImGuiMCP::SeparatorText("Bury");
		Toggle("Needs a shovel", "Bury", "requiresShovel", s.buryRequiresShovel);
		Toggle("Dig animation", "Bury", "buryAnimation", s.buryAnimation);
		ImGuiMCP::BeginDisabled(!s.buryAnimation.load());
		float delay = s.buryAnimationDelay.load();
		ImGuiMCP::SetNextItemWidth(ImGuiMCP::GetFontSize() * 12.0f);
		if (ImGuiMCP::SliderFloat("Dig time (seconds)", &delay, 1.0f, 10.0f, "%.1f")) {
			s.buryAnimationDelay.store(delay);
		}
		if (ImGuiMCP::IsItemDeactivatedAfterEdit()) {
			s.Save("Bury", "buryAnimationDelay", std::format("{:.1f}", s.buryAnimationDelay.load()));
		}
		ImGuiMCP::EndDisabled();
		Toggle("Engrave the name shown in game (Real Names and rename mods)", "Grave", "useDisplayName", s.useDisplayName);

		ImGuiMCP::SeparatorText("Take Body and Resurrect");
		Toggle("Take Body", "Collect", "collectEnabled", s.collectEnabled, true);
		Toggle("Resurrect", "Resurrect", "resurrectEnabled", s.resurrectEnabled, true);

		ImGuiMCP::SeparatorText("Graves");
		Toggle("Destroy Grave (Dig Up always stays)", "Grave", "graveDestroyEnabled", s.graveDestroyEnabled, true);

		ImGuiMCP::SeparatorText("Other");
		bool debug = s.debug.load();
		if (ImGuiMCP::Checkbox("Debug log", &debug)) {
			s.debug.store(debug);
			s.Save("General", "debug", debug);
			s.ApplyLogLevel();
		}

		ImGuiMCP::Spacing();
		ImGuiMCP::TextDisabled("Saved to SKSE/Plugins/BuryTakeBodies.ini as you change it. Changes apply at once.");
	}
}

void SettingsMenu::Register()
{
	if (!SKSEMenuFramework::IsInstalled() || !GetModuleHandleW(L"SKSEMenuFramework")) {
		logger::info("SettingsMenu: SKSE Menu Framework not installed - settings stay in BuryTakeBodies.ini");
		return;
	}
	SKSEMenuFramework::SetSection("Bury - Take Bodies");
	SKSEMenuFramework::AddSectionItem("Settings", RenderSettings);
	SKSEMenuFramework::AddInputEvent(OnMenuInput);
	logger::info("SettingsMenu: settings page added to SKSE Menu Framework");
}
