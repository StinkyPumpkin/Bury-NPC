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
#include "SettingsMenu.h"
#include "PromptManager.h"
#include "RespectManager.h"
#include "PickupManager.h"

#include <ShlObj.h>       // SHGetKnownFolderPath (log dir resolve — 1170 gotcha)
#include <KnownFolders.h>
#include <filesystem>

namespace
{
	// SKSE::log::log_directory() returns a bogus path on the 1.6.1170 runtime
	// (…\Skyrim.INI\SKSE\), so no log file appears. Resolve Documents ourselves.
	std::filesystem::path ResolveLogDirectory()
	{
		wchar_t* docs = nullptr;
		std::filesystem::path p;
		if (SUCCEEDED(::SHGetKnownFolderPath(FOLDERID_Documents, KF_FLAG_DEFAULT, nullptr, &docs))) {
			p = docs;
			::CoTaskMemFree(docs);
		} else if (const wchar_t* up = _wgetenv(L"USERPROFILE")) {
			p = std::filesystem::path(up) / "Documents";
		}
		p /= "My Games";
		p /= "Skyrim Special Edition";
		p /= "SKSE";
		return p;
	}

	void InitLogger()
	{
		auto path = ResolveLogDirectory();
		std::error_code ec;
		std::filesystem::create_directories(path, ec);
		path /= std::format("{}.log", Plugin::NAME);
		try {
			auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path.string(), true);
			auto log = std::make_shared<spdlog::logger>(Plugin::NAME, std::move(sink));
			log->set_level(spdlog::level::info);
			log->flush_on(spdlog::level::info);
			spdlog::set_default_logger(std::move(log));
			spdlog::set_pattern("[%H:%M:%S] [%l] %v");
		} catch (...) {}
	}

	void MessageHandler(SKSE::MessagingInterface::Message* a_msg)
	{
		switch (a_msg->type) {
		case SKSE::MessagingInterface::kPostLoad:
			SettingsMenu::Register();  // optional SKSE Menu Framework page
			break;
		case SKSE::MessagingInterface::kDataLoaded:
			PFR::Settings::GetSingleton().Load();
			RespectManager::OnDataLoaded();
			PickupManager::Init();
			PromptManager::Init();
			break;
		case SKSE::MessagingInterface::kPreLoadGame:
		case SKSE::MessagingInterface::kNewGame:
			RespectManager::OnGameReset();
			PromptManager::OnGameReset();
			break;
		default:
			break;
		}
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	InitLogger();
	// The plugin owns its logger; NG 9.x would otherwise open a second <plugin>.log.
	SKSE::Init(a_skse, { .log = false });

	logger::info("{} v{} loaded (CommonLibSSE-NG {}, game {})", Plugin::NAME, Plugin::VERSION,
		BTB_COMMONLIB_VERSION, REL::Module::get().version().string());

	// Cosave callbacks must be registered at load, before any save is read.
	PickupManager::RegisterSerialization();

	SKSE::GetMessagingInterface()->RegisterListener(MessageHandler);
	return true;
}
