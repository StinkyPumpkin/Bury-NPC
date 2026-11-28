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

#include "IniDefaults.h"

#include <fstream>
#include <iterator>
#include <mutex>

namespace PFR
{
	Settings& Settings::GetSingleton()
	{
		static Settings instance;
		return instance;
	}

	namespace
	{
		constexpr const wchar_t* kIniPath = L"Data/SKSE/Plugins/BuryTakeBodies.ini";

		// 2026-09-26: the ini is no longer shipped (a redeploy would reset the user's values).
		// The defaults live in Settings.h; IniDefaults.h holds the commented copy of them.
		// A missing (or empty) file is written whole on the first run - under MO2 it lands in
		// overwrite. An existing file (from an older version, or the user's own copy) only gets
		// the settings it lacks added; no line already in it is changed.
		bool ReadWholeFile(const std::filesystem::path& a_path, std::string& a_text)
		{
			std::ifstream in(a_path, std::ios::in | std::ios::binary);
			if (!in) {
				return false;
			}
			a_text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
			return !in.bad();
		}

		bool IsBlank(const std::string& a_text)
		{
			std::string_view view = a_text;
			if (view.size() >= 3 && view.substr(0, 3) == "\xEF\xBB\xBF") {
				view.remove_prefix(3);
			}
			return view.find_first_not_of(" \t\r\n") == std::string_view::npos;
		}

		void WriteDefaultIniIfMissing(const std::filesystem::path& a_path)
		{
			std::error_code ec;
			if (std::filesystem::exists(a_path, ec)) {
				std::string text;
				if (!ReadWholeFile(a_path, text) || !IsBlank(text)) {
					return;
				}
			}
			std::filesystem::create_directories(a_path.parent_path(), ec);
			std::ofstream out(a_path, std::ios::out | std::ios::trunc);
			if (!out) {
				logger::warn("Settings: could not create {} - using built-in defaults", a_path.string());
				return;
			}
			out << IniDefaults::BuildDefaultFile();
			logger::info("Settings: {} was missing - wrote the defaults", a_path.string());
		}

		void AddMissingSettings(const std::filesystem::path& a_path, const CSimpleIniA& a_ini)
		{
			std::string text;
			if (!ReadWholeFile(a_path, text)) {
				return;
			}
			std::vector<std::string> added;
			const auto merged = IniDefaults::AddMissing(
				text,
				[&](const char* a_section, const char* a_key) { return a_ini.GetValue(a_section, a_key, nullptr) != nullptr; },
				added);
			if (added.empty()) {
				return;
			}
			// Written in place (not a temp file + rename): under MO2 a write to an existing
			// file stays in the mod that holds it, a renamed new file would land in overwrite.
			std::ofstream out(a_path, std::ios::out | std::ios::binary | std::ios::trunc);
			if (!out) {
				logger::warn("Settings: could not add {} missing settings to {} - they use their defaults", added.size(), a_path.string());
				return;
			}
			out << merged;
			out.close();
			std::string list;
			for (const auto& name : added) {
				if (!list.empty()) {
					list += ", ";
				}
				list += name;
			}
			logger::info("Settings: added {} missing settings to {} (defaults): {}", added.size(), a_path.string(), list);
		}
	}

	void Settings::Load()
	{
		const wchar_t* path = kIniPath;

		WriteDefaultIniIfMissing(std::filesystem::path(path));

		CSimpleIniA ini;
		ini.SetUnicode();
		if (ini.LoadFile(path) < 0) {
			logger::info("Settings: no ini found, using defaults");
			return;
		}

		AddMissingSettings(std::filesystem::path(path), ini);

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

		ApplyLogLevel();

		logger::info(
			"Settings: layKB={} buryKB={} collectKB={} collectEnabled={} "
			"useDisplayName={} debug={}",
			layKeyboard.load(), buryKeyboard.load(), collectKeyboard.load(),
			collectEnabled.load(), useDisplayName.load(), debug.load());
	}

	void Settings::ApplyLogLevel()
	{
		if (auto log = spdlog::default_logger()) {
			const auto level = debug.load() ? spdlog::level::debug : spdlog::level::info;
			log->set_level(level);
			log->flush_on(level);
		}
	}

	void Settings::Save(const char* a_section, const char* a_key, const std::string& a_value)
	{
		static std::mutex lock;
		const std::scoped_lock guard(lock);

		const std::filesystem::path path(kIniPath);
		WriteDefaultIniIfMissing(path);
		std::string text;
		if (!ReadWholeFile(path, text)) {
			logger::warn("Settings: could not read {} - [{}] {} = {} only lasts until the game closes", path.string(), a_section, a_key, a_value);
			return;
		}
		const auto changed = IniDefaults::SetValue(text, a_section, a_key, a_value);
		if (changed == text) {
			return;
		}
		// in place, like AddMissingSettings: under MO2 the file stays in the mod that holds it
		std::ofstream out(path, std::ios::out | std::ios::binary | std::ios::trunc);
		if (!out) {
			logger::warn("Settings: could not write {} - [{}] {} = {} only lasts until the game closes", path.string(), a_section, a_key, a_value);
			return;
		}
		out << changed;
		out.close();
		logger::info("Settings: [{}] {} = {} (settings page)", a_section, a_key, a_value);
	}
}
