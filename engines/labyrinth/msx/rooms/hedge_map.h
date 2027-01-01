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

#ifndef LABYRINTH_MSX_HEDGE_MAP_H
#define LABYRINTH_MSX_HEDGE_MAP_H

#include "labyrinth/msx/game/room.h"

namespace Labyrinth {

namespace MSX2 {

class HedgeMap {
public:
	byte section() const { return _section; }

	Bytes tiles() const { return Bytes(_tiles, _builtColumns * kRows); }

	Bytes strip() const { return Bytes(_strip, sizeof(_strip)); }

protected:
	enum { kColumns = 32, kRows = 16, kSectionSize = kColumns * kRows, kMaxSections = MapPosition::kHedgeSections };
	HedgeMap(RoomServices &room, uint builtColumns) : _room(room), _builtColumns(builtColumns) {}

	bool loadArt(Bytes assets);
	void buildBase(uint sections);
	void stamp(uint start, byte width, byte height, byte tile);
	void stampOpening(uint start);
	void openPassage(uint start);
	void drawPages(byte section);
	void drawStrip();
	void mark(uint16 address, byte color);
	void shift(int delta);
	uint column() const;

	RoomServices &_room;
	const uint _builtColumns;
	byte _tiles[kMaxSections * kSectionSize] = {};
	byte _strip[kColumns] = {};
	byte &_section = _room.game.map.section;
	uint16 &_marker = _room.game.map.player;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
