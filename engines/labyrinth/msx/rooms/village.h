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

#ifndef LABYRINTH_MSX_VILLAGE_H
#define LABYRINTH_MSX_VILLAGE_H

#include "labyrinth/msx/rooms/patrol.h"

namespace Labyrinth {

namespace MSX2 {

class Village : private Patrol {
public:
	Village(RoomServices &room, RefreshSource &source);

	bool enter(const SceneData &data);
	bool step(byte second, const ControlSample &input);
	bool finished() const { return _finished; }

	Bytes tiles() const { return Bytes(_tiles, sizeof(_tiles)); }

private:
	enum { kRows = 24, kColumns = 32 };

	void stamp(uint pos, uint width, uint height, byte tile);
	void buildMap();
	void runCommand();
	void startGuard();
	bool updateGuard();
	Scene findExit();
	void leave();

	byte _tiles[(kColumns + 1) * kRows] = {};
	bool _finished = false;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
