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

#ifndef LABYRINTH_MSX_STONE_H
#define LABYRINTH_MSX_STONE_H

#include "labyrinth/msx/game/room.h"

namespace Labyrinth {

namespace MSX2 {

class StoneCorridor {
public:
	explicit StoneCorridor(RoomServices &room) : _room(room), _state(room.game.stone) {}

	bool enter(const SceneData &data);
	bool step(byte second, const ControlSample &input);
	bool finished() const { return _finished; }

	byte section() const { return _section; }

	Bytes tiles() const { return Bytes(_tiles, sizeof(_tiles)); }

	Bytes strip() const { return Bytes(_strip, sizeof(_strip)); }

private:
	enum { kSections = MapPosition::kStoneSections, kColumns = 32, kRows = 16, kSectionSize = kColumns * kRows };
	enum Door { kClosed, kOpened, kFixed };
	void buildHall();
	void stampDoor(int start, Door door);
	void startHall();
	void drawPages();
	void drawStrip();
	void mark(uint16 address, byte color);
	void drawMarkers();
	void shift(int delta);
	void moveAcross(bool right);
	void steer();
	void checkAscent();
	uint column() const;
	bool testDoor();
	void followDoor();
	uint16 openDoor();
	uint16 take();
	void say(uint16 message);
	uint16 reply();
	void runCommand();
	bool updateGoblin();
	void leave();

	RoomServices &_room;
	StoneState &_state;
	Bytes _data;
	byte _tiles[kSectionSize * kSections] = {};
	byte _strip[kColumns] = {};
	uint16 &_marker = _room.game.map.player;
	byte &_section = _room.game.map.section;
	Scene _exit = kOpening;
	bool _redraw = false;
	bool _changeHall = false;
	bool _choosing = false;
	bool _finished = false;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
