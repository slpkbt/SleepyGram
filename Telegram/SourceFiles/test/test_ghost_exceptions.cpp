/*
This file is part of SleepyGram Desktop.

For license and copyright information please follow this link:
https://github.com/slpkbt/SleepyGram/blob/dev/LEGAL
*/
#if defined _DEBUG || defined TDESKTOP_RELEASE_TEST_HARNESS

#include "test/test_ghost_exceptions.h"

#include "ayu/ayu_settings.h"
#include "ayu/ghost_exceptions.h"
#include "test/test_log.h"
#include "test/test_runner.h"

#include <vector>

namespace Test {

void AppendGhostExceptionsSelfTest(not_null<Runner*> runner) {
	runner->add({
		.name = u"ghost exceptions: selection matching"_q,
		.run = [] {
			using namespace Ayu::GhostExceptions;
			const auto selection = Selection{
				.peerIds = { 101, 202 },
				.folderIds = { 7, 9 },
			};
			Check(
				Matches(101, selection, [](int) { return false; }),
				u"selected peer matches exception"_q);
			Check(
				Matches(303, selection, [](int id) { return id == 9; }),
				u"accepted folder matches exception"_q);
			Check(
				!Matches(303, selection, [](int id) { return id == 5; }),
				u"unrelated chat and folder do not match"_q);
			Check(
				!Matches(101, Selection(), [](int) { return true; }),
				u"empty selection matches nothing"_q);
		},
		.until = [] { return true; },
	});

	runner->add({
		.name = u"ghost exceptions: quick toggle"_q,
		.run = [] {
			using namespace Ayu::GhostExceptions;
			Check(
				TogglePeer({ 202 }, 101) == std::vector<uint64>{ 101, 202 },
				u"toggle adds a chat in sorted order"_q);
			Check(
				TogglePeer({ 101, 202 }, 101) == std::vector<uint64>{ 202 },
				u"toggle removes an existing chat"_q);
			Check(
				TogglePeer({ 202, 101 }, 303) == std::vector<uint64>{ 101, 202, 303 },
				u"toggle sorts unordered input"_q);
			Check(
				TogglePeer({ 101 }, 0) == std::vector<uint64>{ 101 },
				u"toggle ignores invalid peer id"_q);
		},
		.until = [] { return true; },
	});

	runner->add({
		.name = u"ghost exceptions: persistence and legacy settings"_q,
		.run = [] {
			auto settings = GhostModeAccountSettings();
			from_json(nlohmann::json{
				{ "ghostExceptionPeers", nlohmann::json::array({
					uint64(202), uint64(101), uint64(202), uint64(0)
				}) },
				{ "ghostExceptionFolders", nlohmann::json::array({
					9, 7, 7, 0
				}) },
			}, settings);
			Check(
				settings.exceptionPeerIds()
					== std::vector<uint64>{ 101, 202 }
					&& settings.exceptionFolderIds()
						== std::vector<int>{ 7, 9 },
				u"exception lists are parsed, sorted and unique"_q);
			const auto saved = nlohmann::json(settings);
			Check(
				saved.contains("ghostExceptionPeers")
					&& saved["ghostExceptionPeers"]
						== nlohmann::json::array({
							uint64(101), uint64(202)
						})
					&& saved.contains("ghostExceptionFolders")
					&& saved["ghostExceptionFolders"]
						== nlohmann::json::array({ 7, 9 }),
				u"exceptions serialize to settings JSON"_q);
			auto legacy = GhostModeAccountSettings();
			from_json(nlohmann::json{ { "sendReadMessages", false } }, legacy);
			Check(
				legacy.exceptionPeerIds().empty()
					&& legacy.exceptionFolderIds().empty()
					&& !legacy.sendReadMessages(),
				u"legacy ghost settings default to no exceptions"_q);
			auto cleared = GhostModeAccountSettings();
			from_json(nlohmann::json{
				{ "ghostExceptionPeers", nlohmann::json::array({
					-5, 0, 303, uint64(3) << 48 | uint64(7)
				}) },
				{ "ghostExceptionFolders", nlohmann::json::array({ -1, 0, 4 }) },
			}, cleared);
			Check(
				cleared.exceptionPeerIds() == std::vector<uint64>{ 303 }
					&& cleared.exceptionFolderIds() == std::vector<int>{ 4 },
				u"invalid exception ids are discarded on load"_q);
			Check(
				Ayu::GhostExceptions::IsValidExceptionPeerId(101)
					&& !Ayu::GhostExceptions::IsValidExceptionPeerId(0)
					&& !Ayu::GhostExceptions::IsValidExceptionPeerId(
						(uint64(3) << 48) | uint64(7))
					&& !Ayu::GhostExceptions::IsValidExceptionPeerId(
						uint64(1) << 48),
				u"malformed peer ids are rejected"_q);
		},
		.until = [] { return true; },
	});
}

[[maybe_unused]] const auto kGhostExceptionsScenarioRegistered = [] {
	RegisterScenarioProvider([](not_null<Runner*> runner) {
		if (!qEnvironmentVariableIsSet(
				"TDESKTOP_GHOST_EXCEPTIONS_SELF_TEST")) {
			return false;
		}
		AppendGhostExceptionsSelfTest(runner);
		return true;
	});
	return true;
}();

} // namespace Test

#endif // _DEBUG || TDESKTOP_RELEASE_TEST_HARNESS
