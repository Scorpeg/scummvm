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

#ifndef LABYRINTH_MSX_STONE_FACES_H
#define LABYRINTH_MSX_STONE_FACES_H

#include "labyrinth/msx/game/room.h"

namespace Labyrinth {

namespace MSX2 {

class StoneFaces {
public:
	StoneFaces(RoomServices &room, RefreshSource &source) : _room(room), _source(source), _state(room.game.faces) {}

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
	void takeDoor(uint half);
	void animate(byte sourceX, byte sourceY, byte y);
	void trackEyes();
	void say(uint16 message);
	byte rollRemark();
	void runCommand();
	void leave();

	RoomServices &_room;
	RefreshSource &_source;
	FaceState &_state;
	byte _tiles[kSectionSize * kSections + 2 * kRows] = {};
	bool _choosing = false;
	bool _finished = false;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
