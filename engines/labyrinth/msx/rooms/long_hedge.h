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

#ifndef LABYRINTH_MSX_LONG_HEDGE_H
#define LABYRINTH_MSX_LONG_HEDGE_H

#include "labyrinth/msx/rooms/hedge_map.h"
#include "labyrinth/msx/rooms/ludo.h"

namespace Labyrinth {

namespace MSX2 {

class LongHedge : public HedgeMap, private Ludo {
public:
	explicit LongHedge(RoomServices &room) : HedgeMap(room, kMaxSections * kColumns), Ludo(room), _state(room.game.maze) {}

	bool enter(const SceneData &data);
	bool step(byte second, const ControlSample &input);
	bool finished() const { return _finished; }

private:
	void buildMaze();
	void buildStrip();
	bool startPath();
	bool refresh();
	void moveAcross(bool right);
	bool passable() const;
	void steer();
	void followPath();
	void cut();
	void eraseLudo();
	void animateCall();
	void updateLudo();
	bool drawRocks(byte x, byte y);
	bool hideRocks();
	bool moveRocks();
	uint16 reply();
	bool runCommand();
	void leave();

	MazeState &_state;
	Bytes _data;
	Scene _exit = kOpening;
	bool _rebuild = false;
	bool _redraw = false;
	bool _choosing = false;
	bool _finished = false;
	bool _saved = false;
	bool _useStripPhase = false;
	byte _rockX = 0;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
