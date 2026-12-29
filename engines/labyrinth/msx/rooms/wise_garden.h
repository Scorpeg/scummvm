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

#ifndef LABYRINTH_MSX_WISE_GARDEN_H
#define LABYRINTH_MSX_WISE_GARDEN_H

#include "labyrinth/msx/game/room.h"

namespace Labyrinth {

namespace MSX2 {

class WiseGarden {
public:
	WiseGarden(RoomServices &room, RefreshSource &source) :
		_room(room), _source(source), _state(room.game.garden) {}

	bool enter(const SceneData &data);
	bool step(byte second, const ControlSample &input);
	bool finished() const { return _finished; }

	Bytes tiles() const { return Bytes(_tiles, sizeof(_tiles)); }

private:
	enum { kRows = 20, kColumns = 32 };
	void stamp(uint start, byte width, byte height, byte tile);
	void buildMap();
	void draw();
	bool loadArt(Bytes assets);
	void animate(bool upper);
	void say(uint16 message);
	void exchange(uint16 first, uint16 second);
	bool nearWiseMan() const;
	void ask();
	uint16 give(byte seconds);
	uint16 take();
	void runCommand(byte seconds);
	bool passable(uint probe) const;
	void move();
	void advanceClue(byte door);
	void warp();
	bool updatePlayer();
	void leave();

	RoomServices &_room;
	RefreshSource &_source;
	GardenState &_state;
	Bytes _data;
	byte _tiles[kColumns * kRows] = {};
	bool _solved = false;
	bool _choosing = false;
	bool _finished = false;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
