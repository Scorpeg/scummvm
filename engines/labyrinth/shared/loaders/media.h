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

#ifndef LABYRINTH_MEDIA_H
#define LABYRINTH_MEDIA_H

#include "common/array.h"
#include "common/fs.h"

namespace Common {

class Archive;
class SearchSet;
class SeekableReadStream;

} // namespace Common

namespace Labyrinth {

struct MediaSources {
	Common::Array<Common::String> names;
	Common::Array<Common::Path> paths;
};

struct MediaInfo {
	Common::String sideA;
	Common::String sideB;
	Common::Path sideAPath;
	Common::Path sideBPath;
};

bool mountAppleFiles(const Common::FSNode &directory, Common::SearchSet &search);
bool mountMedia(const Common::FSNode &directory, Common::SearchSet &search, MediaSources &sources);

Common::SeekableReadStream *openResource(const Common::Archive &search, const char *name);
bool identifyMedia(Common::SearchSet &search, const MediaSources &sources, MediaInfo &info);

} // namespace Labyrinth

#endif
