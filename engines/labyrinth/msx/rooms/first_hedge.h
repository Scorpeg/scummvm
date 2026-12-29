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

#ifndef LABYRINTH_MSX_HEDGE_H
#define LABYRINTH_MSX_HEDGE_H

#include "labyrinth/msx/rooms/hedge_map.h"
#include "labyrinth/msx/rooms/pursuer.h"

namespace Labyrinth {

namespace MSX2 {

class FirstHedge : public HedgeMap {
public:
	FirstHedge(RoomServices &room, RefreshSource &source) :
		HedgeMap(room, kBuiltColumns), _source(source), _state(room.game.hedge) {}

	bool enter(const SceneData &data);
	bool step(byte second, const ControlSample &input);
	bool finished() const { return _finished; }

private:
	enum { kBuiltColumns = 189 };
	void buildPath();
	void startPath();
	void drawMarkers();
	void moveAcross(bool right);
	bool passable() const;
	void steer();
	void followPath();
	void take();
	void cut();
	void runCommand();
	void leave();

	RefreshSource &_source;
	HedgeState &_state;
	Pursuer _enemy;
	Bytes _data;
	uint16 _pursuer = 0;
	byte _exit = 0;
	bool _rebuild = false;
	bool _redraw = false;
	bool _fallSound = false;
	bool _choosing = false;
	bool _finished = false;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
