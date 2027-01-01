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

#ifndef LABYRINTH_MSX_UNDERGROUND_H
#define LABYRINTH_MSX_UNDERGROUND_H

#include "labyrinth/msx/game/room.h"

namespace Labyrinth {

namespace MSX2 {

class Underground {
public:
	explicit Underground(RoomServices &room) : _room(room), _wood(room.game.tunnelWood) {}

	bool enter(const SceneData &data);
	bool step(byte second, const ControlSample &input);
	bool finished() const { return _finished; }

	Bytes tiles() const { return Bytes(_tiles, sizeof(_tiles)); }

private:
	enum { kRows = 16, kColumns = 32 };

	void buildMap();
	void draw();
	void cacheBackdrop();
	void copy(byte sx, byte x, byte y, byte width, byte height);
	void restore(byte x, byte width);
	void drawLog();
	uint16 reply();
	void runCommand();
	void marker(uint16 address, byte color);
	void moveMarker(int delta);
	bool steer();
	void updateMarkers();
	void advanceSlasher();
	void leave();

	RoomServices &_room;
	TunnelWood &_wood;
	byte _tiles[(3 * kRows + 1) * kColumns] = {};
	bool _choosing = false;
	bool _finished = false;
	byte &_section = _room.game.map.section;
	byte _logX = 0;
	byte _logSection = 0;
	byte _slasherX = 0;
	byte _slasherSection = 0;
	byte _phase = 0;
	byte _fallTicks = 0;
	byte _markerTick = 0;
	uint16 &_playerMark = _room.game.map.player;
	uint16 _slasherMark = 0;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
