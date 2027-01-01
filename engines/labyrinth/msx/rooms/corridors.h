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

#ifndef LABYRINTH_MSX_HALL_H
#define LABYRINTH_MSX_HALL_H

#include "labyrinth/msx/rooms/pursuer.h"

namespace Labyrinth {

namespace MSX2 {

class Corridors {
public:
	Corridors(RoomServices &room, RefreshSource &source) : _room(room), _source(source), _state(room.game.corridors) {}

	bool enter(const SceneData &data);
	bool step(byte second, const ControlSample &input);
	bool finished() const { return _finished; }
	void buildMap();
	void drawPages();
	void drawStrip();
	void redraw();
	bool passDoor(uint slot);
	bool openDoor();
	uint16 runCommand();
	void updateMap();
	void drawMarkers(byte pursuerX);
	void startSection(byte pursuerX);
	Bytes tiles() const { return Bytes(_tiles, sizeof(_tiles)); }

	Bytes strip() const { return Bytes(_strip, sizeof(_strip)); }

	byte section() const { return _section; }

private:
	enum Bay { kBrick, kVendor, kClosed, kOpened };
	enum { kSectionSize = 512, kBaySize = 128, kSectionCount = MapPosition::kHallSections, kColumns = 32 };

	void leave();
	void makeBay(uint offset, Bay kind);
	void markDoor(uint slot, bool open);
	void mark(uint16 address, byte color);
	void shift(int delta);
	void moveAcross(bool right);
	uint column() const;
	bool testDoor();
	bool atMachine(bool cologne) const;
	void setMachine(bool cologne, bool ready);
	uint16 take();
	uint16 reply();

	RoomServices &_room;
	RefreshSource &_source;
	Bytes _data;
	Pursuer _enemy;
	bool _choosing = false;
	bool _finished = false;
	bool _fallSound = false;
	CorridorState &_state;
	byte _tiles[kSectionSize * kSectionCount];
	byte _strip[kColumns];
	byte &_section = _room.game.map.section;
	byte _lastPursuer = 0;
	uint16 &_player = _room.game.map.player;
	uint16 _pursuer = 0;
	uint _doorStart = 0;
	bool _redraw = false;
	bool _changeHall = false;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
