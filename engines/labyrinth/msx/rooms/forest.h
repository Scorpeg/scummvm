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

#ifndef LABYRINTH_MSX_FOREST_H
#define LABYRINTH_MSX_FOREST_H

#include "labyrinth/msx/game/room.h"

namespace Labyrinth {

namespace MSX2 {

class Forest {
public:
	explicit Forest(RoomServices &room) : _room(room), _state(room.game.forest) {}

	bool enter(const SceneData &data);
	bool step(byte second, const ControlSample &input);
	bool finished() const { return _finished; }

	byte section() const { return _section; }

	Bytes tiles() const { return Bytes(_tiles, sizeof(_tiles)); }

private:
	enum { kRows = 16, kColumns = 32, kSections = MapPosition::kForestSections, kSectionSize = kColumns * kRows };
	void buildForest();
	void draw();
	void startPath();
	bool atPassage() const;
	byte halfSection() const;
	void inspectExit();
	void steer();
	uint16 fireyTarget(uint16 player) const;
	bool updateFirey();
	bool throwHead();
	void say(uint16 message);
	uint16 reply();
	bool runCommand();
	void leave();

	RoomServices &_room;
	ForestState &_state;
	Bytes _data;
	byte _tiles[(kSections * kColumns + 4) * kRows] = {};
	byte &_section = _room.game.map.section;
	bool _choosing = false;
	bool _finished = false;
	bool _redraw = false;
	bool _rebuild = false;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
