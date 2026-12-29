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

#ifndef LABYRINTH_MSX_DOOR_KNOCKERS_H
#define LABYRINTH_MSX_DOOR_KNOCKERS_H

#include "labyrinth/msx/game/room.h"

namespace Labyrinth {

namespace MSX2 {

class DoorKnockers {
public:
	explicit DoorKnockers(RoomServices &room) : _room(room), _state(room.game.knockers) {}

	bool enter(const SceneData &data);
	bool step(byte second, const ControlSample &input);
	bool finished() const { return _finished; }

	Bytes tiles() const { return Bytes(_tiles, sizeof(_tiles)); }

private:
	enum { kRows = 16, kColumns = 32 };

	void stamp(uint start, byte width, byte height, byte tile);
	void buildMap();
	void placeDoor(bool right, bool keyCheck);
	void setDoor(bool open);
	void draw();
	void redraw();
	void speak();
	void animate(bool right);
	bool nearRing() const;
	bool take();
	bool put(WheelWord item);
	void checkExit();
	void say(uint16 message);
	uint16 reply();
	void runCommand();
	void leave();

	RoomServices &_room;
	KnockerState &_state;
	byte _tiles[kColumns * kRows] = {};
	bool _choosing = false;
	bool _finished = false;
	bool _leftOpen = false;
	bool _rightOpen = false;
	byte _passage = 0;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
