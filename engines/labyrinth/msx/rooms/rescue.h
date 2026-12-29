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

#ifndef LABYRINTH_MSX_RESCUE_H
#define LABYRINTH_MSX_RESCUE_H

#include "labyrinth/msx/rooms/patrol.h"

namespace Labyrinth {

namespace MSX2 {

class Rescue : private Patrol {
public:
	Rescue(RoomServices &room, RefreshSource &source);

	bool enter(const SceneData &data);
	bool step(byte second, const ControlSample &input);
	bool finished() const { return _finished; }

	Bytes tiles(bool lower) const { return Bytes(_tiles[lower], kMapSize); }

private:
	enum { kRows = 20, kColumns = 32, kMapSize = kRows * kColumns, kTrapCount = 6 };
	enum GuardState { kActive, kOutside, kFallen, kWaiting };

	void buildMap(bool lower);
	void paintTrap(uint trap);
	void draw();
	void checkTraps(bool guard);
	void releaseTrap(bool guard);
	bool updatePlayer();
	void startGuard(bool second);
	void scanWalls(bool lower);
	void moveGuard(bool lower);
	bool hideGuard();
	bool updateGuard();
	bool scroll();
	void say(uint16 message);
	void runCommand();
	void leave();

	byte _tiles[2][kMapSize] = {};
	bool _latched[2][kTrapCount] = {};
	byte _stage[kTrapCount] = {};
	GuardState _first = kActive;
	GuardState _second = kWaiting;
	byte _fall = 0;
	bool _lower = true;
	bool _caught = false;
	bool _rescued = false;
	bool _choosing = false;
	bool _finished = false;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
