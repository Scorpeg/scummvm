/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "base/plugins.h"

#include "common/archive.h"
#include "common/config-manager.h"
#include "common/fs.h"

#include "engines/advancedDetector.h"

#include "labyrinth/loaders/media.h"

namespace Labyrinth {

static const PlainGameDescriptor games[] = {
	{"labyrinth", "Labyrinth (C64)"}, {nullptr, nullptr}};

static const ADGameDescription descriptions[] = {
	{"labyrinth", nullptr,
	 AD_ENTRY5s("ACTIVISION", "700d318d58592286360952b4aefabdd8", 33944,
				"M0", "0768204458d21e595e6886211ae20949", 87,
				"M1", "5c0e181b3effed8371882e83c80921d7", 86,
				"M8", "bcc84b717f8389356039e06de9c3a614", 94,
				"P8", "30e9dbac0975a65fb31a39b90877cafd", 1051),
	 Common::EN_ANY, Common::kPlatformC64, ADGF_UNSTABLE, GUIO0()},
	AD_TABLE_END_MARKER};
class Detection : public AdvancedMetaEngineDetection<ADGameDescription> {
public:
	Detection() : AdvancedMetaEngineDetection(descriptions, games) { _md5Bytes = 0; }
	const char *getName() const override { return "labyrinth"; }
	const char *getEngineName() const override { return "Labyrinth"; }
	const char *getOriginalCopyright() const override { return "Labyrinth (C) Lucasfilm Games / Activision"; }
	DetectedGames detectGames(const Common::FSList &files, uint32 skipADFlags, bool skipIncomplete) override {
		(void)skipIncomplete;
		DetectedGames result;
		Common::SearchSet search;
		MediaSources sources;
		MediaInfo info;
		if (!files.empty() && !(descriptions[0].flags & skipADFlags) &&
			mountMedia(files[0].getParent(), search, sources) && identifyMedia(search, sources, info))
			result.push_back(toDetectedGame(ADDetectedGame(&descriptions[0]), nullptr));
		return result;
	}
	Common::Error identifyGame(DetectedGame &game, const void **descriptor) override {
		Common::Error err = Common::kNoGameDataFoundError;
		Common::FSNode dir(ConfMan.hasKey("path") ? ConfMan.getPath("path") : Common::Path("."));
		Common::SearchSet search;
		MediaSources sources;
		MediaInfo info;
		if (ConfMan.get("gameid") == "labyrinth" && mountMedia(dir, search, sources) && identifyMedia(search, sources, info)) {
			game = toDetectedGame(ADDetectedGame(&descriptions[0]), nullptr);
			*descriptor = new ADDynamicGameDescription<ADGameDescription>(&descriptions[0]);
			return Common::kNoError;
		}
		return err;
	}
};

} // namespace Labyrinth

REGISTER_PLUGIN_STATIC(LABYRINTH_DETECTION, PLUGIN_TYPE_ENGINE_DETECTION, Labyrinth::Detection);
