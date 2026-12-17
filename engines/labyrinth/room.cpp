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

#include "labyrinth/loader.h"
#include "labyrinth/playfield.h"

namespace Labyrinth {

enum { kSceneMaps = 0x592a };

char Room::mapSuffix(const ResidentImage &resident, byte scene) {
	const uint index = kSceneMaps - kResidentBase + scene;
	if (scene > kFinalConfrontation || index >= resident.program.size())
		return 0;
	return resident.program[index];
}

bool Room::loadSceneMap(const SceneLoader &loader, const ResidentImage &resident, byte scene) {
	const char suffix = mapSuffix(resident, scene);
	return suffix && loadMap(loader, suffix);
}

bool Room::loadMap(const SceneLoader &loader, char suffix) {
	if (!_map.empty() && _mapSuffix == suffix)
		return true;

	Bytes map;
	if (!loader.loadMap(suffix, map))
		return false;

	_map.swap(map);
	_mapSuffix = suffix;
	return true;
}

bool Room::loadGraphics(const SceneLoader &loader) {
	if (_map.empty())
		return false;
	const char tilesetSuffix = _map[kBlockName + 1];
	if (!((tilesetSuffix >= '0' && tilesetSuffix <= '9') || (tilesetSuffix >= 'A' && tilesetSuffix <= 'Z')))
		return false;
	if (_graphicsSuffix == tilesetSuffix)
		return true;

	Bytes blocks, glyphs;
	if (!loader.loadTiles(tilesetSuffix, blocks, glyphs))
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
