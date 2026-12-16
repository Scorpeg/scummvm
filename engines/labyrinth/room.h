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

#ifndef LABYRINTH_ROOM_H
#define LABYRINTH_ROOM_H

#include "labyrinth/resources.h"

namespace Common {
class Archive;
}
namespace Labyrinth {

class Room {
public:
	static char mapSuffix(const ResidentImage &resident, byte scene);
	bool loadSceneMap(const Common::Archive &media, const ResidentImage &resident, byte scene);
	bool loadMap(const Common::Archive &media, char suffix);
	bool loadGraphics(const Common::Archive &media);
	byte overlaySuffix() const { return _map[kRoomProgramName + 1]; }
	bool usesEntrance() const { return !_map.empty() && overlaySuffix() == '1'; }
	bool renderZeroScroll(Bytes &pixels) const;

	bool readAdjacentTerrain(byte mapColumn, byte horizontalMask, bool left, byte &type) const;
	const Bytes &map() const { return _map; }
	const Bytes &blocks() const { return _blocks; }
	const Bytes &characters() const { return _characters; }
	char mapSuffix() const { return _mapSuffix; }
	char graphicsSuffix() const { return _graphicsSuffix; }

private:
	Bytes _map, _blocks, _characters;
	char _mapSuffix = 0, _graphicsSuffix = 0;
};

} // namespace Labyrinth

#endif
