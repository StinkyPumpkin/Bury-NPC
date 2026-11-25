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
#include "Settings.h"

#include <fstream>

namespace PFR
{
	Settings& Settings::GetSingleton()
	{
		static Settings instance;
		return instance;
	}

	namespace
	{
		// 2026-09-26: the ini is no longer shipped (a redeploy would reset the user's values).
		// The defaults live in Settings.h; this commented copy of them is written once, on the
		// first run that finds the file missing (under MO2 it lands in overwrite).
		constexpr const char* kDefaultIni = R"INI(; ============================================================================
; Quick presets:
;   LITE  (no shovel, instant):  requiresShovel=false  buryAnimation=false
;   FULL  (shovel gate + dig):   requiresShovel=true   buryAnimation=true
; shiftGatesPrompts is independent of the above (see below).
; ============================================================================

[General]
; enable verbose logging to BuryTakeBodies.log
debug = false
; shiftGatesPrompts = true: the two tap/hold prompts appear only WHILE you hold
; the reveal modifier (graveDestroyModifier, LShift by default) - so a corpse
; stays clean (showing just its default, e.g. a loot-menu mod) until you hold
; Shift. false = prompts always shown on a corpse.
shiftGatesPrompts = true
; while Shift is held on a corpse, QuickLoot IE's loot list is hidden (3.x request API)
; so the E tap (Resurrect) / hold (Take) never also picks a loot item. Released = QuickLoot comes back.
hideQuickLootWhileRevealing = true

[Bury]
; requiresShovel = true: burying (the HOLD on the layToRest key) needs a vanilla
; shovel (Shovel01 0xF5D05 / Shovel02 0xF5D06) - hold without one and you get a
; "need a shovel" notice. Lay to Rest (the TAP) is unaffected. false = no shovel needed.
requiresShovel = true
; buryAnimation = true: play the vanilla smelter-shovel "dig" animation when you
; Bury (menu-less isSmelter furniture). false = grave appears instantly.
buryAnimation = true
; seconds the dig animation plays before the grave appears + body is removed.
buryAnimationDelay = 4.0

[Hotkeys]
; TWO keys, each a TAP/HOLD prompt (revealed while you hold Shift on a corpse):
;   layToRest key  - TAP = Lay to Rest,  HOLD = Bury with Gravestone
;   resurrect key  - TAP = Resurrect,    HOLD = Take Body
; On one of this mod's graves (Shift held) the layToRest key = Edit Epitaph.
; DX scancodes: F = 33 (0x21), E = 18 (0x12). Gamepad -1 = disabled.
; A key set to -1 (keyboard AND gamepad) removes that whole prompt line.
layToRestKeyboard = 33
layToRestGamepad = -1
resurrectKeyboard = 18
resurrectGamepad = -1
; CONTROLLER: revealGamepad is the button you HOLD to reveal the prompts (the
; controller's Shift); layToRestGamepad / resurrectGamepad are then tapped or held
; like F / E. Codes: 266 D-Up, 267 D-Down, 268 D-Left, 269 D-Right, 270 Start,
; 271 Back, 272 LS click, 273 RS click, 274 LB, 275 RB, 276 A, 277 B, 278 X,
; 279 Y, 280 LT, 281 RT. -1 = off. The button keeps its normal game action too.
revealGamepad = -1
; buryKeyboard / collectKeyboard are NO LONGER USED - Bury is the HOLD of the
; layToRest key, and Take Body is the HOLD of the resurrect key.
buryKeyboard = 19
buryGamepad = -1
collectKeyboard = 20
collectGamepad = -1

[Collect]
; false = holding the resurrect key no longer takes the body. With Resurrect
; also off, that key's prompt is hidden entirely.
collectEnabled = true
; true = you can hand a carried body to a follower: bodies don't count against the
; follower's carry limit while you trade with them. false = the game's normal limit
; applies, and most followers refuse a body ("can't carry any more").
followersCarryBodies = true

[Resurrect]
; false = tapping the resurrect key no longer resurrects; the prompt then reads
; "Take Body (hold)" only.
resurrectEnabled = true
; true  = the actor comes back fully re-equipped (like console "resurrect 1").
; false = they keep their current (possibly looted) inventory.
resurrectResetInventory = true

[Grave]
; useDisplayName = true engraves the runtime name (Real Names / rename mods).
; false = base-object name ("Bandit") like stock Pay Your Respects.
useDisplayName = true

; Destroy a grave you placed: look at it, HOLD the modifier (reveal), then HOLD
; the key to dig it out. Hidden until you hold the modifier so the epitaph
; stays clean. DX scancodes: LShift = 42, E = 18. Only affects this mod's graves.
; A buried PERSON's grave reads "Dig Up" instead: everything they carried was
; kept, and digging brings up their remains to loot (needs a shovel like Bury).
; graveDestroyEnabled = false hides Destroy Grave only; Dig Up stays available.
graveDestroyEnabled = true
graveDestroyModifier = 42
graveDestroyKey = 18
; controller button for Destroy Grave / Dig Up (hold revealGamepad first). -1 = off.
graveDestroyGamepad = -1
)INI";

		void WriteDefaultIniIfMissing(const std::filesystem::path& a_path)
		{
			std::error_code ec;
			if (std::filesystem::exists(a_path, ec)) {
				return;
			}
			std::filesystem::create_directories(a_path.parent_path(), ec);
			std::ofstream out(a_path, std::ios::out | std::ios::trunc);
			if (!out) {
				logger::warn("Settings: could not create {} - using built-in defaults", a_path.string());
				return;
			}
			out << kDefaultIni;
			logger::info("Settings: {} was missing - wrote the defaults", a_path.string());
		}
	}

	void Settings::Load()
	{
		const wchar_t* path = L"Data/SKSE/Plugins/BuryTakeBodies.ini";

		WriteDefaultIniIfMissing(std::filesystem::path(path));

		CSimpleIniA ini;
		ini.SetUnicode();
		if (ini.LoadFile(path) < 0) {
			logger::info("Settings: no ini found, using defaults");
			return;
		}

		debug.store(ini.GetBoolValue("General", "debug", debug.load()));

		layKeyboard.store(static_cast<int32_t>(
			ini.GetLongValue("Hotkeys", "layToRestKeyboard", layKeyboard.load())));
		layGamepad.store(static_cast<int32_t>(
			ini.GetLongValue("Hotkeys", "layToRestGamepad", layGamepad.load())));
		buryKeyboard.store(static_cast<int32_t>(
			ini.GetLongValue("Hotkeys", "buryKeyboard", buryKeyboard.load())));
		buryGamepad.store(static_cast<int32_t>(
			ini.GetLongValue("Hotkeys", "buryGamepad", buryGamepad.load())));
		collectKeyboard.store(static_cast<int32_t>(
			ini.GetLongValue("Hotkeys", "collectKeyboard", collectKeyboard.load())));
		collectGamepad.store(static_cast<int32_t>(
			ini.GetLongValue("Hotkeys", "collectGamepad", collectGamepad.load())));

		collectEnabled.store(
			ini.GetBoolValue("Collect", "collectEnabled", collectEnabled.load()));
		followersCarryBodies.store(
			ini.GetBoolValue("Collect", "followersCarryBodies", followersCarryBodies.load()));

		resurrectKeyboard.store(static_cast<int32_t>(
			ini.GetLongValue("Hotkeys", "resurrectKeyboard", resurrectKeyboard.load())));
		resurrectGamepad.store(static_cast<int32_t>(
			ini.GetLongValue("Hotkeys", "resurrectGamepad", resurrectGamepad.load())));
		revealGamepad.store(static_cast<int32_t>(
			ini.GetLongValue("Hotkeys", "revealGamepad", revealGamepad.load())));
		resurrectEnabled.store(
			ini.GetBoolValue("Resurrect", "resurrectEnabled", resurrectEnabled.load()));
		resurrectResetInventory.store(
			ini.GetBoolValue("Resurrect", "resurrectResetInventory", resurrectResetInventory.load()));

		graveDestroyEnabled.store(
			ini.GetBoolValue("Grave", "graveDestroyEnabled", graveDestroyEnabled.load()));
		graveDestroyModifier.store(static_cast<int32_t>(
			ini.GetLongValue("Grave", "graveDestroyModifier", graveDestroyModifier.load())));
		graveDestroyKey.store(static_cast<int32_t>(
			ini.GetLongValue("Grave", "graveDestroyKey", graveDestroyKey.load())));
		graveDestroyGamepad.store(static_cast<int32_t>(
			ini.GetLongValue("Grave", "graveDestroyGamepad", graveDestroyGamepad.load())));

		useDisplayName.store(
			ini.GetBoolValue("Grave", "useDisplayName", useDisplayName.load()));

		buryRequiresShovel.store(
			ini.GetBoolValue("Bury", "requiresShovel", buryRequiresShovel.load()));
		buryAnimation.store(
			ini.GetBoolValue("Bury", "buryAnimation", buryAnimation.load()));
		buryAnimationDelay.store(static_cast<float>(
			ini.GetDoubleValue("Bury", "buryAnimationDelay", buryAnimationDelay.load())));
		shiftGatesPrompts.store(
			ini.GetBoolValue("General", "shiftGatesPrompts", shiftGatesPrompts.load()));
		hideQuickLootWhileRevealing.store(
			ini.GetBoolValue("General", "hideQuickLootWhileRevealing", hideQuickLootWhileRevealing.load()));

		// debug = true has to raise the log level, or every logger::debug line is dropped.
		if (auto log = spdlog::default_logger()) {
			const auto level = debug.load() ? spdlog::level::debug : spdlog::level::info;
			log->set_level(level);
			log->flush_on(level);
		}

		logger::info(
			"Settings: layKB={} buryKB={} collectKB={} collectEnabled={} "
			"useDisplayName={} debug={}",
			layKeyboard.load(), buryKeyboard.load(), collectKeyboard.load(),
			collectEnabled.load(), useDisplayName.load(), debug.load());
	}
}
