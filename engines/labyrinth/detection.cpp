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

#include "labyrinth/detection_tables.h"
#include "labyrinth/msx/loaders/media.h"
#include "labyrinth/shared/loaders/d88.h"
#include "labyrinth/shared/loaders/media.h"

namespace Labyrinth {

static bool matchesGame(const Common::FSNode &dir, const ADGameDescription &desc) {
	if (desc.platform == Common::kPlatformPC88 || desc.platform == Common::kPlatformSharpX1) {
		SceneMedia media;
		return media.mount(dir, desc);
	}
	if (desc.platform == Common::kPlatformMSX) {
		Common::ScopedPtr<Common::SeekableReadStream> stream(openCartridge(dir, desc));
		return stream != nullptr;
	}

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
	Detection() : AdvancedMetaEngineDetection(gameDescriptions, labyrinthGames) { _md5Bytes = 0; }

	const char *getName() const override { return "labyrinth"; }

	const char *getEngineName() const override { return "Labyrinth: The Computer Game"; }

	const char *getOriginalCopyright() const override { return "Labyrinth: The Computer Game (C) 1986 Henson Associates, Inc."; }

	DetectedGames detectGames(const Common::FSList &files, uint32 skipADFlags, bool) override {
		DetectedGames result;
		if (files.empty())
			return result;
		const Common::FSNode dir = files[0].getParent();
		for (const ADGameDescription &desc : gameDescriptions) {
			if (desc.gameId && !(desc.flags & skipADFlags) && matchesGame(dir, desc))
				result.push_back(toDetectedGame(ADDetectedGame(&desc), nullptr));
		}
		return result;
	}

	Common::Error identifyGame(DetectedGame &game, const void **descriptor) override {
		if (ConfMan.get("gameid") != "labyrinth")
			return Common::kNoGameDataFoundError;
		const Common::FSNode dir(ConfMan.hasKey("path") ? ConfMan.getPath("path") : Common::Path("."));
		const Common::Language language = ConfMan.hasKey("language") ? Common::parseLanguage(ConfMan.get("language")) : Common::UNK_LANG;
		Common::Platform platform = Common::kPlatformUnknown;
		if (ConfMan.hasKey("platform"))
			platform = Common::parsePlatform(ConfMan.get("platform"));
		for (const ADGameDescription &desc : gameDescriptions) {
			if (!desc.gameId || (platform != Common::kPlatformUnknown && platform != desc.platform))
				continue;
			if (desc.platform == Common::kPlatformMSX && language != Common::UNK_LANG && language != desc.language)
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
