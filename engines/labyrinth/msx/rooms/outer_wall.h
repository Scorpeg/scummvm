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

#ifndef LABYRINTH_MSX_WALL_H
#define LABYRINTH_MSX_WALL_H

#include "labyrinth/msx/game/room.h"

namespace Labyrinth {

namespace MSX2 {

struct Hoggle {
	byte section = 1;
	byte x = 112;
	byte y = 104;
	uint16 target = 0;
	bool walking = false;
	bool alternate = false;
	bool visible = false;
	bool close = false;
	bool praised = false;

	void move(Adventure &game);
	bool update(RoomServices &room, byte section, Bytes data);
};

class OuterWall {
public:
	explicit OuterWall(RoomServices &room) : _room(room) {}
	bool enter(const SceneData &data);
	bool step(byte second, const ControlSample &input);
	bool finished() const { return _finished; }

	byte section() const { return _section; }

	Bytes tiles() const { return Bytes(_tiles, sizeof(_tiles)); }

	const Hoggle &hoggle() const { return _hoggle; }

private:
	enum { kRows = 16, kColumns = 32, kSectionSize = kRows * kColumns,
		   kStripWidth = 6, kStripSize = kRows * kStripWidth, kStrips = 30 };

	void drawSection();
	void drawStrip();
	void redraw();
	void buildMap();
	void makeStrip(uint strip, bool gate, bool log, bool stone);
	void mark(uint16 address, byte pair);
	void shift(MapMarker &marker, int delta);
	void updateMarkers();
	uint column() const;
	bool take(bool log);
	uint16 reply();
	void runCommand();
	void leave();

	RoomServices &_room;
	Bytes _data;
	Hoggle _hoggle;
	byte _tiles[kStrips * kStripSize];
	byte &_section = _room.game.map.section;
	byte _opening = 0;
	bool _redraw = false;
	bool _finished = false;
	bool _choosing = false;
	uint16 &_player = _room.game.map.player;
	MapMarker &_log = _room.game.map.log;
	MapMarker &_stone = _room.game.map.stone;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
