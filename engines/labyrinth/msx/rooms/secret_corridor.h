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

#ifndef LABYRINTH_MSX_CORRIDOR_H
#define LABYRINTH_MSX_CORRIDOR_H

#include "labyrinth/msx/game/room.h"

namespace Labyrinth {

namespace MSX2 {

class SecretCorridor {
public:
	explicit SecretCorridor(RoomServices &room) : _room(room), _state(room.game.secret) {}

	bool enter(const SceneData &data);
	bool step(byte second, const ControlSample &input);
	bool finished() const { return _finished; }

	Bytes tiles() const { return Bytes(_tiles, sizeof(_tiles)); }

private:
	enum { kRows = 16, kColumns = 32, kSections = MapPosition::kHallSections, kSectionSize = kColumns * kRows };

	void buildMap();
	void startHall();
	void draw();
	void steer();
	void wall(uint column, byte base);
	void edge(byte *tiles, byte base, byte height);
	void passage(uint column);
	void doorRow(uint row, byte base);
	void insertBoard();
	void insertKey();
	uint16 reply();
	void runCommand();
	bool changeHall(uint half);
	void leave();

	RoomServices &_room;
	SecretState &_state;
	bool _passage = false;
	bool _exit = false;
	byte _tiles[kSectionSize * kSections + 2 * kRows] = {};
	bool _choosing = false;
	bool _finished = false;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
