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

namespace RespectManager
{
	// Cache forms once the game data is loaded.
	void OnDataLoaded();

	// Short flavour of the original mod: NO explosion (removed).  Plays the
	// turn-undead sound and teleports the body to the
	// vanilla dead-body cleanup cell so it vanishes.
	void ExecuteLayToRest(RE::FormID a_refID);

	// Bury with a Pay-Your-Respects gravestone + engraved memorial.
	// Shows a category message box, places PYR's grave activator at the
	// body, writes DeadName + Memorial onto its Papyrus script, then removes
	// the body.  DeadName uses GetDisplayName() so Real Names shows.
	void ExecuteBury(RE::FormID a_refID);

	// True if the player carries a vanilla shovel (Shovel01 0xF5D05 /
	// Shovel02 0xF5D06 in Skyrim.esm).  Gates the Bury prompt.
	bool PlayerHasShovel();

	// True if the ref is a dead actor that can be brought back (excludes ash
	// piles and non-actors).  Gates the Resurrect prompt.
	bool CanResurrect(RE::TESObjectREFR* a_ref);
	// An ash pile: an activator the engine links to the actor it came from
	// (ExtraAshPileRef). Never true for an actor, alive or dead.
	bool IsAshPile(RE::TESObjectREFR* a_ref);

	// A dead draugr this mod raised from a grave: never resurrected.
	bool IsRaisedRemains(RE::TESObjectREFR* a_ref);
	// A burial urn this mod dug up: a container (no physics) that can be buried
	// again (hold F) or picked up (hold E) like a body.
	bool IsUrnRef(RE::TESObjectREFR* a_ref);
	// Pick Up on an ash pile: the ashes are gathered into a burial urn ("Ashes of
	// <Name>", with what they carried; quest items go to the player) and the urn
	// is carried like a body. False when the ref is not an ash pile.
	bool PickUpAshPile(RE::FormID a_refID);
	// Put a carried urn down after its token was dropped: on the ground in front
	// of the player's feet (the dropped token is no guide - it can hang in the air
	// or sink into the terrain).
	void SetUrnDownBeforePlayer(RE::FormID a_urnID);

	// Bring a dead actor back to life (RE::Actor::Resurrect).
	void ExecuteResurrect(RE::FormID a_refID);

	// True if the ref is a gravestone THIS mod placed (base == our grave
	// activator).  Used to show the Destroy Grave prompt only on our graves.
	bool IsOurGrave(RE::TESObjectREFR* a_ref);

	// Remove a gravestone this mod placed. A grave holding a person's
	// remains is dug up instead: the remains come back at the grave.
	void DestroyGrave(RE::FormID a_graveID);
	// True when the grave holds a person's remains (the prompt then reads Dig Up).
	bool GraveHasRemains(RE::FormID a_graveID);
	// Re-open the epitaph box on one of our graves, filled with its current
	// epitaph; confirming re-engraves it (empty = "Here lies <Name>").
	void ExecuteEditEpitaph(RE::FormID a_graveID);
	// New game / load: drop work that still holds FormIDs from the old game.
	void OnGameReset();
}
