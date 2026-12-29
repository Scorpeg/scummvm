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

#ifndef LABYRINTH_MSX_PATROL_H
#define LABYRINTH_MSX_PATROL_H

#include "labyrinth/msx/game/room.h"

namespace Labyrinth {

namespace MSX2 {

struct PatrolLayout {
	uint rows;
	uint probeX;
	uint probeBias;
	uint passable;
	uint passCount;
	uint poseTable;
	uint actorPatterns;
	uint actorColors;
	uint guardPatterns;
	uint guardColors;
	uint trapArt;
};

class Patrol {
protected:
	Patrol(RoomServices &room, RefreshSource &source, const PatrolLayout &layout, byte &low, byte &high) :
		_room(room), _source(source), _layout(layout), _seedLow(low), _seedHigh(high) {}

	enum Heading { kSouth, kNorth, kWest, kEast };
	enum { kStride = 4, kTop = 16, kRightLimit = 244, kTrapSlot = 16 };

	void movePlayer(Bytes tiles);
	bool placePlayer(Bytes tiles, byte slot);
	void turn(bool blocked);
	int guardCell(byte top) const;
	void stepGuard();
	bool drawGuard();
	bool drawTrap(byte x, byte y);
	bool contact() const;

	RoomServices &_room;
	RefreshSource &_source;
	const PatrolLayout &_layout;
	byte &_seedLow;
	byte &_seedHigh;
	Bytes _data;
	Heading _heading = kEast;
	bool _blocked[4] = {};
	byte _guardX = 0;
	byte _guardY = 0;
	byte _pose = 0;
	byte _turnTick = 0;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
