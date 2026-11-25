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

namespace PickupManager
{
	// Registered at plugin load — installs the SKSE cosave callbacks so
	// carried-corpse names/weights survive save/reload (fixes the original
	// "resets to Collected Corpse / weight 1" bug).
	void RegisterSerialization();

	// Called on kDataLoaded — enumerates the corpse MiscObject slots + the
	// holding-cell marker from BuryTakeBodies.esp, caches ActorTypeNPC, and
	// installs the container-changed sink used to detect drops.
	void Init();

	// Pick the body up: name a free corpse token after it, stash the body in
	// the holding cell, and add the token to the player.
	void ExecuteCollect(RE::FormID a_refID);
	// A carry slot is free (up to 50 bodies / urns at once).
	bool HasFreeSlot();

	// The persistent marker in our holding cell (BuryTakeBodies.esp 0x801), or null.
	RE::TESObjectREFR* GetHoldingMarker();

	// Buried people: their remains wait in the holding cell and can be dug up
	// from its grave. Saved in the cosave with the carried bodies.
	void RegisterBuriedBody(RE::FormID a_graveID, RE::FormID a_bodyID);
	bool HasBuriedBody(RE::FormID a_graveID);
	// Returns the body and forgets the link (0 when the grave holds none).
	RE::FormID TakeBuriedBody(RE::FormID a_graveID);
}
