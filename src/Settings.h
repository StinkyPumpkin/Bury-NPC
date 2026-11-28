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

#pragma once

namespace PFR
{
	// Simple ini-backed config.  No MCM, no perk gate (removed from the
	// original Press F when forking).  Two hold actions on two keys.
	struct Settings
	{
		static Settings& GetSingleton();

		void Load();

		// Writes one setting into BuryTakeBodies.ini (the SKSE Menu Framework page saves
		// through this). Only that key's line changes. Any thread.
		void Save(const char* a_section, const char* a_key, const std::string& a_value);
		void Save(const char* a_section, const char* a_key, bool a_value) { Save(a_section, a_key, std::string(a_value ? "true" : "false")); }
		void Save(const char* a_section, const char* a_key, int32_t a_value) { Save(a_section, a_key, std::to_string(a_value)); }

		// debug = true raises the log level, or every logger::debug line is dropped.
		void ApplyLogLevel();

		std::atomic<bool> debug{ false };

		// DX scancodes.  F = 0x21 (33), R = 0x13 (19) by default.
		std::atomic<int32_t> layKeyboard{ 33 };
		std::atomic<int32_t> layGamepad{ -1 };
		std::atomic<int32_t> buryKeyboard{ 19 };
		std::atomic<int32_t> buryGamepad{ -1 };

		// Pick-up-body hold action.  T = 0x14 (20).
		std::atomic<int32_t> collectKeyboard{ 20 };
		std::atomic<int32_t> collectGamepad{ -1 };
		std::atomic<bool>    collectEnabled{ true };
		// true = a carried body doesn't count against a follower's carry limit in the
		// trade menu, so it can be handed over ("<Name> can't carry any more" otherwise).
		std::atomic<bool>    followersCarryBodies{ true };

		// Resurrect/Take pair key (tap = Resurrect, hold = Take Body).  E = 0x12 (18).
		std::atomic<int32_t> resurrectKeyboard{ 18 };
		std::atomic<int32_t> resurrectGamepad{ -1 };
		// Controller button held to reveal the prompts (the controller's Shift).
		// SKSE gamepad keycode 266-281; -1 = none.
		std::atomic<int32_t> revealGamepad{ -1 };
		std::atomic<bool>    resurrectEnabled{ true };

		// Destroy-grave: hold this MODIFIER while looking at one of our graves
		// to reveal a "Destroy Grave" hold prompt on graveDestroyKey.  Hidden
		// otherwise so the epitaph stays clean.  LShift = 0x2A (42), E = 0x12 (18).
		std::atomic<bool>    graveDestroyEnabled{ true };
		std::atomic<int32_t> graveDestroyModifier{ 42 };
		std::atomic<int32_t> graveDestroyKey{ 18 };
		// Controller button for Destroy Grave / Dig Up (held with revealGamepad).
		std::atomic<int32_t> graveDestroyGamepad{ -1 };

		// When true the grave engraves the runtime display name
		// (Real Names / any rename mod).  When false, the base-object name
		// ("Bandit") like stock Pay Your Respects.
		std::atomic<bool> useDisplayName{ true };

		// Bury requires a vanilla shovel (Shovel01 0xF5D05 / Shovel02 0xF5D06)
		// in the player's inventory.  The Bury prompt is hidden without one;
		// Lay to Rest and Pick Up Body are unaffected.
		std::atomic<bool> buryRequiresShovel{ true };

		// Play the smelter-shovel "dig" animation on Bury (vanilla isSmelter
		// furniture PFR_BuryAnimMarker) before the grave appears.
		std::atomic<bool>  buryAnimation{ true };
		std::atomic<float> buryAnimationDelay{ 4.0f };  // seconds the dig plays

		// Gate the corpse action prompts behind the reveal modifier (Shift):
		// with this ON, the Lay/Bury/PickUp prompts appear only WHILE the modifier
		// is held — so a corpse shows just its default (e.g. a loot-menu mod) until
		// you hold Shift.  OFF = prompts always shown on a corpse.  Reuses
		// graveDestroyModifier as the key.
		std::atomic<bool> shiftGatesPrompts{ true };

		// While the reveal modifier is held on a corpse, ask QuickLoot IE to hide its
		// loot menu (3.x request API: DisableLootMenu/EnableLootMenu) so the E tap
		// (Resurrect) and hold (Take) cannot also drive the loot list. Released =
		// QuickLoot comes straight back. No effect if QuickLoot IE is not installed.
		std::atomic<bool> hideQuickLootWhileRevealing{ true };

	private:
		Settings() = default;
	};
}
