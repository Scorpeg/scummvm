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

#ifndef LABYRINTH_MSX_FINALE_H
#define LABYRINTH_MSX_FINALE_H

#include "labyrinth/msx/game/opening.h"
#include "labyrinth/msx/game/room.h"

namespace Labyrinth {

namespace MSX2 {

class Finale {
public:
	Finale(RoomServices &room, Opening &opening) : _room(room), _opening(opening), _state(room.game.finale) {}

	bool enter(const SceneData &data);
	bool step(byte second, const ControlSample &input);
	bool finished() const { return _finished; }

	Bytes tiles() const { return Bytes(_tiles, sizeof(_tiles)); }

private:
	enum { kRows = 18, kColumns = 32 };

	void buildMap();
	void drawWords(byte mask);
	void navigate();
	void pollWords();
	bool pose(byte x, byte y, SpriteLayout layout, uint patterns, uint colors);
	bool startDescent();
	bool playOutcome(byte action);
	bool resolvePhrase();
	void leave();

	RoomServices &_room;
	Opening &_opening;
	FinalState &_state;
	Bytes _data;
	byte _tiles[kColumns * kRows] = {};
	byte _words[2] = {};
	byte _column = 0;
	bool _open = false;
	bool _finished = false;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
