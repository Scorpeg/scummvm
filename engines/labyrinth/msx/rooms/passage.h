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

#ifndef LABYRINTH_MSX_PASSAGE_H
#define LABYRINTH_MSX_PASSAGE_H

#include "labyrinth/msx/game/room.h"

namespace Labyrinth {

namespace MSX2 {

class PassageRoom {
public:
	PassageRoom(RoomServices &room, RefreshSource &source) : _room(room), _source(source) {}
	bool enter(const SceneData &data);
	bool step(byte second, const ControlSample &input);
	bool finished() const { return _finished; }

	Bytes tiles() const { return Bytes(_tiles, sizeof(_tiles)); }

private:
	enum { kColumns = 32, kRows = 16, kTextBank = 12 };
	enum Guard { kLeftGuard, kRightGuard, kGuards };
	enum Door { kUnknown, kDanger, kSafe, kDisabled };
	enum Pose { kRaised, kLowered, kCentered };

	void draw();
	void say(uint16 message);
	void leave();
	void handleCommand();
	bool enterGuards(Bytes assets);
	void buildGuards();
	void visitGuards();
	void turnGuard(Guard guard);
	void animateGuard(Guard guard);
	void speakGuard(uint16 message);
	void askGuard();
	void openDoor();
	bool randomBit();
	bool guardCommand();
	bool guardExit();
	void putBlock(uint start, byte tile, uint width, uint height);

	bool enterHands(Bytes assets);
	void poseHands(Pose pose);
	void animateHands();
	void speakHands(uint16 message);
	bool handsCommand();

	RoomServices &_room;
	RefreshSource &_source;
	Scene _scene = kOpening;
	byte _tiles[kColumns * kRows] = {};
	Door _doors[kGuards] = {};
	bool _greeted = false;
	bool _entering = false;
	bool _choosing = false;
	bool _finished = false;
	Pose _pose = kRaised;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
