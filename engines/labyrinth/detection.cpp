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
#include "common/md5.h"
#include "common/ptr.h"
#include "common/stream.h"

#include "engines/advancedDetector.h"

#include "labyrinth/shared/loaders/media.h"

namespace Labyrinth {

static const PlainGameDescriptor games[] = {
	{"labyrinth", "Labyrinth: The Computer Game"}, {nullptr, nullptr}};

static const ADGameDescription descriptions[] = {
	{"labyrinth", nullptr,
	 AD_ENTRY5s("ACTIVISION", "700d318d58592286360952b4aefabdd8", 33944,
				"M0", "0768204458d21e595e6886211ae20949", 87,
				"M1", "5c0e181b3effed8371882e83c80921d7", 86,
				"M8", "bcc84b717f8389356039e06de9c3a614", 94,
				"P8", "30e9dbac0975a65fb31a39b90877cafd", 1051),
	 Common::EN_ANY, Common::kPlatformC64, ADGF_UNSTABLE, GUIO0()},
	{"labyrinth", nullptr,
	 AD_ENTRY5s("BOOT", "f078e1d217c4bf5865f19b8487ab8159", 8320,
				"BOOT2", "5c3c04457c47ca83159f2e3add7a4c2f", 633,
				"LB", "800b566b2bbd0b510991355745a63cf1", 19024,
				"M8", "14617a678c85828a967da44cdf13cfb1", 2297,
				"UQ", "d4cf9ad666429a9557c25259964a8943", 2011),
	 Common::EN_ANY, Common::kPlatformApple2, ADGF_UNSTABLE, GUIO0()},
	AD_TABLE_END_MARKER};

static bool matchesGame(const Common::FSNode &dir, const ADGameDescription &desc) {
	Common::SearchSet search;
	if (desc.platform == Common::kPlatformC64) {
		MediaSources sources;
		MediaInfo info;
		return mountMedia(dir, search, sources) && identifyMedia(search, sources, info);
	}

	if (desc.platform != Common::kPlatformApple2 || !mountAppleFiles(dir, search))
		return false;
	for (const ADGameFileDescription &file : desc.filesDescriptions) {
		if (!file.fileName)
			break;
		Common::ScopedPtr<Common::SeekableReadStream> stream(search.createReadStreamForMember(Common::Path(file.fileName)));
		if (!stream || stream->size() != file.fileSize || Common::computeStreamMD5AsString(*stream) != file.md5)
			return false;
	}
	return true;
}

class Detection : public AdvancedMetaEngineDetection<ADGameDescription> {
public:
	Detection() : AdvancedMetaEngineDetection(descriptions, games) { _md5Bytes = 0; }
	const char *getName() const override { return "labyrinth"; }
	const char *getEngineName() const override { return "Labyrinth: The Computer Game"; }
	const char *getOriginalCopyright() const override { return "Labyrinth: The Computer Game (C) 1986 Henson Associates, Inc."; }
	DetectedGames detectGames(const Common::FSList &files, uint32 skipADFlags, bool) override {
		DetectedGames result;
		if (files.empty())
			return result;
		const Common::FSNode dir = files[0].getParent();
		for (const ADGameDescription &desc : descriptions) {
			if (desc.gameId && !(desc.flags & skipADFlags) && matchesGame(dir, desc))
				result.push_back(toDetectedGame(ADDetectedGame(&desc), nullptr));
		}
		return result;
	}

	Common::Error identifyGame(DetectedGame &game, const void **descriptor) override {
		if (ConfMan.get("gameid") != "labyrinth")
			return Common::kNoGameDataFoundError;
		const Common::FSNode dir(ConfMan.hasKey("path") ? ConfMan.getPath("path") : Common::Path("."));
		Common::Platform platform = Common::kPlatformUnknown;
		if (ConfMan.hasKey("platform"))
			platform = Common::parsePlatform(ConfMan.get("platform"));
		for (const ADGameDescription &desc : descriptions) {
			if (!desc.gameId || (platform != Common::kPlatformUnknown && platform != desc.platform))
				continue;
			if (matchesGame(dir, desc)) {
				game = toDetectedGame(ADDetectedGame(&desc), nullptr);
				*descriptor = new ADDynamicGameDescription<ADGameDescription>(&desc);
				return Common::kNoError;
			}
		}
		return Common::kNoGameDataFoundError;
	}
};

} // namespace Labyrinth

REGISTER_PLUGIN_STATIC(LABYRINTH_DETECTION, PLUGIN_TYPE_ENGINE_DETECTION, Labyrinth::Detection);
