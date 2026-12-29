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

#ifndef LABYRINTH_MSX_UPSIDE_DOWN_H
#define LABYRINTH_MSX_UPSIDE_DOWN_H

#include "labyrinth/msx/game/room.h"

namespace Labyrinth {

namespace MSX2 {

class UpsideDown {
public:
	explicit UpsideDown(RoomServices &room) : _room(room), _state(room.game.stairs) {}

	bool enter(const SceneData &data);
	bool step(byte second, const ControlSample &input);
	bool finished() const { return _finished; }

	Bytes tiles() const { return Bytes(_tiles, sizeof(_tiles)); }

private:
	enum { kRows = 20, kColumns = 32 };

	void buildMap(bool alternate);
	void draw();
	void band(uint offset, uint width, uint height, byte tile);
	void stripe(uint offset, uint count, uint pitch, byte first, byte step);
	void updateClock();
	void say(uint16 message);
	uint16 reply();
	void runCommand();
	void loadSegment(byte segment);
	void checkLinks();
	byte direction(bool diagonal) const;
	bool moveOnWall();
	bool moveActor();
	bool paint(byte target, bool erase);
	bool refreshTarget();
	bool checkHit();
	bool updateBall();
	bool updateRoom();
	void leave();

	RoomServices &_room;
	StairState &_state;
	Bytes _data;
	byte _tiles[kColumns * kRows + 1] = {};
	byte _segment = 0;
	byte _slope = 0;
	byte _previous = 0;
	byte _next = 0;
	byte _ballX = 0;
	byte _ballY = 0;
	bool _aim[4] = {};
	bool _throw = false;
	bool _flying = false;
	bool _visible = false;
	bool _hit = false;
	bool _alternate = false;
	bool _switched = false;
	bool _useInitial = false;
	bool _useAlternate = false;
	bool _choosing = false;
	bool _finished = false;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
