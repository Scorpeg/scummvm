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

#include "common/archive.h"
#include "common/md5.h"
#include "common/ptr.h"
#include "common/stream.h"

#include "labyrinth/shared/loaders/media.h"

namespace Labyrinth {

static bool matchesMemberHash(const Common::Archive &archive, const char *name, uint size, const char *md5) {
	Common::SeekableReadStream *stream = openResource(archive, name);
	if (!stream)
		return false;
	bool result = stream->size() == size && Common::computeStreamMD5AsString(*stream) == md5;
	delete stream;
	return result;
}

static bool matchesSideA(const Common::Archive &archive) {
	return matchesMemberHash(archive, "ACTIVISION", 33944, "700d318d58592286360952b4aefabdd8") &&
		   matchesMemberHash(archive, "M0", 87, "0768204458d21e595e6886211ae20949") &&
		   matchesMemberHash(archive, "M1", 86, "5c0e181b3effed8371882e83c80921d7");
}

static bool matchesSideB(const Common::Archive &archive) {
	return matchesMemberHash(archive, "M8", 94, "bcc84b717f8389356039e06de9c3a614") &&
		   matchesMemberHash(archive, "P8", 1051, "30e9dbac0975a65fb31a39b90877cafd");
}

bool identifyMedia(Common::SearchSet &search, const MediaSources &sources, MediaInfo &info) {
	info = MediaInfo();
	for (uint i = 0; i < sources.names.size(); ++i) {
		const Common::String &name = sources.names[i];
		const Common::Archive *archive = search.getArchive(name);
		if (!archive)
			continue;
		if (info.sideA.empty() && matchesSideA(*archive)) {
			info.sideA = name;
			info.sideAPath = sources.paths[i];
		}
		if (info.sideB.empty() && matchesSideB(*archive)) {
			info.sideB = name;
			info.sideBPath = sources.paths[i];
		}
	}
	if (!info.sideA.empty())
		search.setPriority(info.sideA, 10);
	if (!info.sideB.empty())
		search.setPriority(info.sideB, 10);

	return matchesSideA(search) && matchesSideB(search);
}

} // namespace Labyrinth
