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

#include "labyrinth/room.h"

#include "common/stream.h"

#include "labyrinth/media.h"
#include "labyrinth/playfield.h"

namespace Labyrinth {

enum { kSceneMaps = 0x592a };

static bool loadPacked(const Common::Archive &media, const char *name, Bytes &out) {
	Common::SeekableReadStream *stream = openResource(media, name);
	if (!stream)
		return false;
	if (stream->size() < 6 || stream->size() > 65537) {
		delete stream;
		return false;
	}
	Bytes packed;
	packed.resize(stream->size());
	bool ok = stream->read(packed.data(), packed.size()) == packed.size();
	delete stream;
	return ok && decompressResource(packed, out);
}

char Room::mapSuffix(const ResidentImage &resident, byte scene) {
	const uint index = kSceneMaps - kResidentBase + scene;
	if (scene > kFinalConfrontation || index >= resident.program.size())
		return 0;
	return resident.program[index];
}

bool Room::loadSceneMap(const Common::Archive &media, const ResidentImage &resident, byte scene) {
	const char suffix = mapSuffix(resident, scene);
	return suffix && loadMap(media, suffix);
}

bool Room::loadMap(const Common::Archive &media, char suffix) {
	if (!_map.empty() && _mapSuffix == suffix)
		return true;

	const char name[] = {'M', suffix, 0};
	Bytes map;
	if (!loadPacked(media, name, map) || map.size() != kMapSize ||
		map[kBlockName] != 'P' || map[kRoomProgramName] != 'U')
		return false;

	_map.swap(map);
	_mapSuffix = suffix;
	return true;
}

bool Room::loadGraphics(const Common::Archive &media) {
	if (_map.empty())
		return false;
	const char tilesetSuffix = _map[kBlockName + 1];
	if (!((tilesetSuffix >= '0' && tilesetSuffix <= '9') || (tilesetSuffix >= 'A' && tilesetSuffix <= 'Z')))
		return false;
	if (_graphicsSuffix == tilesetSuffix)
		return true;

	char name[] = {'P', tilesetSuffix, 0};
	Bytes blocks, glyphs;
	if (!loadPacked(media, name, blocks) || blocks.size() % 256 || blocks.size() > kRoomBlockBytes)
		return false;
	name[0] = 'C';
	if (!loadPacked(media, name, glyphs) || glyphs.size() % 8 || glyphs.size() > kRoomGlyphBytes)
		return false;
	_blocks.swap(blocks);
	_characters.swap(glyphs);
	_graphicsSuffix = tilesetSuffix;
	return true;
}

bool Room::readAdjacentTerrain(byte mapColumn, byte horizontalMask, bool left, byte &type) const {
	if (_map.size() != kMapSize)
		return false;
	byte column = (byte)(left ? mapColumn - 1 : mapColumn + 1) & horizontalMask;
	type = _map[kTerrainTypes + (_map[column] & 15)];
	return true;
}

bool Room::renderZeroScroll(Bytes &pixels) const {
	return composePlayfield(_map, _blocks, _characters, pixels);
}

} // namespace Labyrinth
