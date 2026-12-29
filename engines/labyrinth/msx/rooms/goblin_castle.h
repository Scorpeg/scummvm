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

#ifndef LABYRINTH_MSX_GOBLIN_CASTLE_H
#define LABYRINTH_MSX_GOBLIN_CASTLE_H

#include "labyrinth/msx/game/room.h"

namespace Labyrinth {

namespace MSX2 {

class GoblinCastle {
public:
	GoblinCastle(RoomServices &room, RefreshSource &source) : _room(room), _source(source), _state(room.game.castle) {}

	bool enter(const SceneData &data);
	bool step(byte second, const ControlSample &input);
	bool finished() const { return _finished; }

	Bytes tiles() const { return Bytes(_tiles, sizeof(_tiles)); }

private:
	enum { kRows = 20, kColumns = 32 };

	void stamp(uint start, byte width, byte height, byte tile);
	void buildMap();
	void draw();
	byte roll();
	void resetGuards();
	void clearWindow(uint index);
	void updateWindow(uint index);
	bool updateGuard();
	void launch();
	void checkHits();
	void advanceShot();
	byte shotFrame() const;
	bool updateFight();
	bool placeStones(byte x, byte y);
	bool moveStones();
	void openPassage();
	uint16 reply();
	void runCommand();
	void checkExit();
	void leave();

	RoomServices &_room;
	RefreshSource &_source;
	CastleState &_state;
	Bytes _data;
	byte _tiles[kColumns * kRows] = {};
	bool _choosing = false;
	bool _finished = false;
	bool _open = false;
	bool _available = false;
	byte _stoneTick = 0;
	byte _stoneX = 0;
	byte _route = 0;
	byte _interaction = 0;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
