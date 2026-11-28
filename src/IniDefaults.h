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

// The commented default BuryTakeBodies.ini, one entry per setting, and the two things done
// with it: write the whole file when it is missing, and add the settings an existing file
// lacks (an ini from an older version) without touching any line already in it.
// Standard library only, so it can be tested outside the game.

#include <cctype>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace PFR::IniDefaults
{
	struct Entry
	{
		const char* section;
		const char* key;
		const char* comment;  // the lines written above the key ("" = none); may start with "\n"
		const char* value;    // must match the default in Settings.h
		bool        addIfMissing;  // false = no longer used, only kept in a fresh file
	};

	inline constexpr const char* kHeader =
		"; ============================================================================\n"
		"; Quick presets:\n"
		";   LITE  (no shovel, instant):  requiresShovel=false  buryAnimation=false\n"
		";   FULL  (shovel gate + dig):   requiresShovel=true   buryAnimation=true\n"
		"; shiftGatesPrompts is independent of the above (see below).\n"
		"; ============================================================================\n";

	inline constexpr Entry kEntries[] = {
		{ "General", "debug",
			"; enable verbose logging to BuryTakeBodies.log\n",
			"false", true },
		{ "General", "shiftGatesPrompts",
			"; shiftGatesPrompts = true: the two tap/hold prompts appear only WHILE you hold\n"
			"; the reveal modifier (graveDestroyModifier, LShift by default) - so a corpse\n"
			"; stays clean (showing just its default, e.g. a loot-menu mod) until you hold\n"
			"; Shift. false = prompts always shown on a corpse.\n",
			"true", true },
		{ "General", "hideQuickLootWhileRevealing",
			"; while Shift is held on a corpse, QuickLoot IE's loot list is hidden\n"
			"; so the E tap (Resurrect) / hold (Take) never also picks a loot item. Released = QuickLoot comes back.\n",
			"true", true },

		{ "Bury", "requiresShovel",
			"; requiresShovel = true: burying (the HOLD on the layToRest key) needs a vanilla\n"
			"; shovel (Shovel01 0xF5D05 / Shovel02 0xF5D06) - hold without one and you get a\n"
			"; \"need a shovel\" notice. Lay to Rest (the TAP) is unaffected. false = no shovel needed.\n",
			"true", true },
		{ "Bury", "buryAnimation",
			"; buryAnimation = true: play the vanilla smelter-shovel \"dig\" animation when you\n"
			"; Bury (menu-less isSmelter furniture). false = grave appears instantly.\n",
			"true", true },
		{ "Bury", "buryAnimationDelay",
			"; seconds the dig animation plays before the grave appears + body is removed.\n",
			"4.0", true },

		{ "Hotkeys", "layToRestKeyboard",
			"; TWO keys, each a TAP/HOLD prompt (revealed while you hold Shift on a corpse):\n"
			";   layToRest key  - TAP = Lay to Rest,  HOLD = Bury with Gravestone\n"
			";   resurrect key  - TAP = Resurrect,    HOLD = Take Body\n"
			"; On one of this mod's graves (Shift held) the layToRest key = Edit Epitaph.\n"
			"; DX scancodes: F = 33 (0x21), E = 18 (0x12). Gamepad -1 = disabled.\n"
			"; A key set to -1 (keyboard AND gamepad) removes that whole prompt line.\n",
			"33", true },
		{ "Hotkeys", "layToRestGamepad", "", "-1", true },
		{ "Hotkeys", "resurrectKeyboard", "", "18", true },
		{ "Hotkeys", "resurrectGamepad", "", "-1", true },
		{ "Hotkeys", "revealGamepad",
			"; CONTROLLER: revealGamepad is the button you HOLD to reveal the prompts (the\n"
			"; controller's Shift); layToRestGamepad / resurrectGamepad are then tapped or held\n"
			"; like F / E. Codes: 266 D-Up, 267 D-Down, 268 D-Left, 269 D-Right, 270 Start,\n"
			"; 271 Back, 272 LS click, 273 RS click, 274 LB, 275 RB, 276 A, 277 B, 278 X,\n"
			"; 279 Y, 280 LT, 281 RT. -1 = off. The button keeps its normal game action too.\n",
			"-1", true },
		{ "Hotkeys", "buryKeyboard",
			"; buryKeyboard / collectKeyboard are NO LONGER USED - Bury is the HOLD of the\n"
			"; layToRest key, and Take Body is the HOLD of the resurrect key.\n",
			"19", false },
		{ "Hotkeys", "buryGamepad", "", "-1", false },
		{ "Hotkeys", "collectKeyboard", "", "20", false },
		{ "Hotkeys", "collectGamepad", "", "-1", false },

		{ "Collect", "collectEnabled",
			"; false = holding the resurrect key no longer takes the body. With Resurrect\n"
			"; also off, that key's prompt is hidden entirely.\n",
			"true", true },
		{ "Collect", "followersCarryBodies",
			"; true = you can hand a carried body to a follower: bodies don't count against the\n"
			"; follower's carry limit while you trade with them. false = the game's normal limit\n"
			"; applies, and most followers refuse a body (\"can't carry any more\").\n",
			"true", true },

		{ "Resurrect", "resurrectEnabled",
			"; false = tapping the resurrect key no longer resurrects; the prompt then reads\n"
			"; \"Take Body (hold)\" only.\n",
			"true", true },

		{ "Grave", "useDisplayName",
			"; useDisplayName = true engraves the runtime name (Real Names / rename mods).\n"
			"; false = base-object name (\"Bandit\") like stock Pay Your Respects.\n",
			"true", true },
		{ "Grave", "graveDestroyEnabled",
			"\n"
			"; Destroy a grave you placed: look at it, HOLD the modifier (reveal), then HOLD\n"
			"; the key to dig it out. Hidden until you hold the modifier so the epitaph\n"
			"; stays clean. DX scancodes: LShift = 42, E = 18. Only affects this mod's graves.\n"
			"; A buried PERSON's grave reads \"Dig Up\" instead: everything they carried was\n"
			"; kept, and digging brings up their remains to loot (needs a shovel like Bury).\n"
			"; graveDestroyEnabled = false hides Destroy Grave only; Dig Up stays available.\n",
			"true", true },
		{ "Grave", "graveDestroyModifier", "", "42", true },
		{ "Grave", "graveDestroyKey", "", "18", true },
		{ "Grave", "graveDestroyGamepad",
			"; controller button for Destroy Grave / Dig Up (hold revealGamepad first). -1 = off.\n",
			"-1", true },
	};

	namespace detail
	{
		inline bool SameName(std::string_view a, std::string_view b)
		{
			if (a.size() != b.size()) {
				return false;
			}
			for (std::size_t i = 0; i < a.size(); ++i) {
				if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) {
					return false;
				}
			}
			return true;
		}

		inline std::string_view Trim(std::string_view s)
		{
			while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) {
				s.remove_prefix(1);
			}
			while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) {
				s.remove_suffix(1);
			}
			return s;
		}

		// "[Name]" -> "Name"; anything else -> empty.
		inline std::string_view SectionName(std::string_view line)
		{
			line = Trim(line);
			if (line.size() < 2 || line.front() != '[') {
				return {};
			}
			const auto close = line.find(']');
			if (close == std::string_view::npos) {
				return {};
			}
			return Trim(line.substr(1, close - 1));
		}

		inline bool IsKeyLine(std::string_view line)
		{
			line = Trim(line);
			return !line.empty() && line.front() != ';' && line.front() != '#' && line.front() != '[' &&
			       line.find('=') != std::string_view::npos;
		}

		// The entry as it is written: its comment, then "key = value". One line per element.
		inline void AppendEntryLines(const Entry& a_entry, std::vector<std::string>& a_out)
		{
			std::string_view comment = a_entry.comment;
			while (!comment.empty()) {
				const auto nl = comment.find('\n');
				a_out.emplace_back(comment.substr(0, nl));
				if (nl == std::string_view::npos) {
					break;
				}
				comment.remove_prefix(nl + 1);
			}
			a_out.push_back(std::string(a_entry.key) + " = " + a_entry.value);
		}
	}

	// The whole default file (written when BuryTakeBodies.ini is missing).
	inline std::string BuildDefaultFile()
	{
		std::string out = kHeader;
		std::string_view section;
		for (const auto& entry : kEntries) {
			if (section != entry.section) {
				section = entry.section;
				out += "\n[";
				out += entry.section;
				out += "]\n";
			}
			std::vector<std::string> lines;
			detail::AppendEntryLines(entry, lines);
			for (const auto& line : lines) {
				out += line;
				out += '\n';
			}
		}
		return out;
	}

	// a_text = the existing file. a_isPresent(section, key) = the ini already has that key.
	// Returns the file with every missing setting (addIfMissing) added: after the last key of
	// its section, or in a new section at the end. Lines already in the file are kept as they
	// are; the file's own line ending is kept. a_added gets "Section/key" for each one added;
	// when it stays empty the returned text equals a_text and nothing needs writing.
	template <class IsPresent>
	std::string AddMissing(const std::string& a_text, IsPresent&& a_isPresent, std::vector<std::string>& a_added)
	{
		a_added.clear();

		std::vector<const Entry*> missing;
		for (const auto& entry : kEntries) {
			if (entry.addIfMissing && !a_isPresent(entry.section, entry.key)) {
				missing.push_back(&entry);
			}
		}
		if (missing.empty()) {
			return a_text;
		}

		const std::string eol = (a_text.find("\r\n") != std::string::npos || a_text.find('\n') == std::string::npos) ? "\r\n" : "\n";

		// split into lines (without their line ending)
		std::vector<std::string> lines;
		{
			std::size_t start = 0;
			while (start < a_text.size()) {
				auto nl = a_text.find('\n', start);
				if (nl == std::string::npos) {
					nl = a_text.size();
				}
				std::string line = a_text.substr(start, nl - start);
				if (!line.empty() && line.back() == '\r') {
					line.pop_back();
				}
				lines.push_back(std::move(line));
				start = nl + 1;
			}
		}

		// for each section in the file: the line to insert after (its last key line, or its
		// header when it has no keys). A section written twice uses its last copy.
		struct Anchor
		{
			std::string name;
			std::size_t line;
		};
		std::vector<Anchor> anchors;
		Anchor* current = nullptr;
		for (std::size_t i = 0; i < lines.size(); ++i) {
			std::string_view view = lines[i];
			if (i == 0 && view.size() >= 3 && view.substr(0, 3) == "\xEF\xBB\xBF") {
				view.remove_prefix(3);  // UTF-8 byte order mark
			}
			const auto name = detail::SectionName(view);
			if (!name.empty()) {
				current = nullptr;
				for (auto& anchor : anchors) {
					if (detail::SameName(anchor.name, name)) {
						current = &anchor;
						break;
					}
				}
				if (!current) {
					anchors.push_back({ std::string(name), i });
					current = &anchors.back();
				} else {
					current->line = i;
				}
				continue;
			}
			if (current && detail::IsKeyLine(view)) {
				current->line = i;
			}
		}

		// missing settings grouped by section, in the default file's order
		struct Block
		{
			std::string_view section;
			std::vector<const Entry*> entries;
		};
		std::vector<Block> blocks;
		for (const auto* entry : missing) {
			Block* block = nullptr;
			for (auto& b : blocks) {
				if (b.section == entry->section) {
					block = &b;
					break;
				}
			}
			if (!block) {
				blocks.push_back({ entry->section, {} });
				block = &blocks.back();
			}
			block->entries.push_back(entry);
			a_added.push_back(std::string(entry->section) + "/" + entry->key);
		}

		// insert into existing sections, bottom of the file first so line numbers stay valid
		struct Insert
		{
			std::size_t after;
			std::vector<std::string> lines;
		};
		std::vector<Insert> inserts;
		std::vector<std::string> tail;
		for (const auto& block : blocks) {
			std::vector<std::string> add;
			for (const auto* entry : block.entries) {
				detail::AppendEntryLines(*entry, add);
			}
			const Anchor* anchor = nullptr;
			for (const auto& a : anchors) {
				if (detail::SameName(a.name, block.section)) {
					anchor = &a;
					break;
				}
			}
			if (anchor) {
				inserts.push_back({ anchor->line, std::move(add) });
			} else {
				tail.emplace_back();
				tail.push_back("[" + std::string(block.section) + "]");
				tail.insert(tail.end(), add.begin(), add.end());
			}
		}
		for (std::size_t i = 0; i < inserts.size(); ++i) {
			for (std::size_t j = i + 1; j < inserts.size(); ++j) {
				if (inserts[j].after > inserts[i].after) {
					std::swap(inserts[i], inserts[j]);
				}
			}
		}
		for (auto& insert : inserts) {
			lines.insert(lines.begin() + static_cast<std::ptrdiff_t>(insert.after + 1), insert.lines.begin(), insert.lines.end());
		}
		while (!lines.empty() && detail::Trim(lines.back()).empty() && !tail.empty()) {
			lines.pop_back();  // one blank line before an added section, not several
		}
		lines.insert(lines.end(), tail.begin(), tail.end());

		std::string out;
		for (const auto& line : lines) {
			out += line;
			out += eol;
		}
		return out;
	}

	// a_text = the existing file. Returns it with [a_section] a_key set to a_value (the settings
	// page saves through this). Only that key's line changes: its spelling, the spaces around
	// "=" and every other line are kept. A key written twice changes on its last line (the one
	// SimpleIni reads). A key the file does not have yet is added like AddMissing adds it.
	inline std::string SetValue(const std::string& a_text, std::string_view a_section, std::string_view a_key, std::string_view a_value)
	{
		const std::string eol = (a_text.find("\r\n") != std::string::npos || a_text.find('\n') == std::string::npos) ? "\r\n" : "\n";

		std::vector<std::string> lines;
		{
			std::size_t start = 0;
			while (start < a_text.size()) {
				auto nl = a_text.find('\n', start);
				if (nl == std::string::npos) {
					nl = a_text.size();
				}
				std::string line = a_text.substr(start, nl - start);
				if (!line.empty() && line.back() == '\r') {
					line.pop_back();
				}
				lines.push_back(std::move(line));
				start = nl + 1;
			}
		}

		std::size_t found = std::string::npos;
		bool inSection = false;
		for (std::size_t i = 0; i < lines.size(); ++i) {
			std::string_view view = lines[i];
			if (i == 0 && view.size() >= 3 && view.substr(0, 3) == "\xEF\xBB\xBF") {
				view.remove_prefix(3);
			}
			const auto name = detail::SectionName(view);
			if (!name.empty()) {
				inSection = detail::SameName(name, a_section);
				continue;
			}
			if (!inSection || !detail::IsKeyLine(view)) {
				continue;
			}
			const auto eq = view.find('=');
			if (detail::SameName(detail::Trim(view.substr(0, eq)), a_key)) {
				found = i;
			}
		}

		if (found == std::string::npos) {
			// not in the file: add it (with its comment when it is one of ours), then set it
			bool known = false;
			for (const auto& entry : kEntries) {
				if (detail::SameName(entry.section, a_section) && detail::SameName(entry.key, a_key)) {
					known = true;
					break;
				}
			}
			if (known) {
				std::vector<std::string> added;
				const auto withKey = AddMissing(
					a_text,
					[&](const char* s, const char* k) { return !(detail::SameName(s, a_section) && detail::SameName(k, a_key)); },
					added);
				if (!added.empty()) {
					return SetValue(withKey, a_section, a_key, a_value);
				}
			}
			// unknown key (or a no-longer-used one): append it in a [Section] block at the end
			// (SimpleIni merges a repeated section, so this reads fine either way)
			std::string out = a_text;
			if (!out.empty() && out.back() != '\n') {
				out += eol;
			}
			out += eol + "[" + std::string(a_section) + "]" + eol;
			out += std::string(a_key) + " = " + std::string(a_value) + eol;
			return out;
		}

		// keep "key<spaces>=<spaces>", replace the rest
		std::string& line = lines[found];
		const auto eq = line.find('=');
		auto valueStart = eq + 1;
		while (valueStart < line.size() && (line[valueStart] == ' ' || line[valueStart] == '\t')) {
			++valueStart;
		}
		if (valueStart == eq + 1) {
			line = line.substr(0, eq + 1) + std::string(a_value);
		} else {
			line = line.substr(0, valueStart) + std::string(a_value);
		}

		const bool endedWithNewline = !a_text.empty() && a_text.back() == '\n';
		std::string out;
		for (std::size_t i = 0; i < lines.size(); ++i) {
			out += lines[i];
			if (i + 1 < lines.size() || endedWithNewline) {
				out += eol;
			}
		}
		return out;
	}
}
