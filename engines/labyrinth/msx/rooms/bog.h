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

#ifndef LABYRINTH_MSX_BOG_H
#define LABYRINTH_MSX_BOG_H

#include "labyrinth/msx/rooms/ludo.h"

namespace Labyrinth {

namespace MSX2 {

class Bog : private Ludo {
public:
	Bog(RoomServices &room, RefreshSource &source) : Ludo(room), _room(room), _state(room.game.bog), _source(source) {}

	bool enter(const SceneData &data);
	bool step(byte second, const ControlSample &input);
	bool finished() const { return _finished; }

	Bytes tiles() const { return Bytes(_tiles, sizeof(_tiles)); }

private:
	enum { kRows = 16, kColumns = 32 };

	void stamp(uint start, byte width, byte height, byte tile);
	void stampStone(byte index);
	void eraseBridge();
	void buildMap();
	void draw();
	void redraw();
	void addStone();
	void animateDidymus();
	void updateBubbles();
	void eraseLudo();
	void updateLudo();
	bool blocksPlayer() const;
	void say(uint16 message);
	uint16 reply();
	void runCommand();
	void leave();

	RoomServices &_room;
	BogState &_state;
	RefreshSource &_source;
	byte _tiles[kColumns * kRows] = {};
	bool _choosing = false;
	bool _finished = false;
	bool _mapPhase = false;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
