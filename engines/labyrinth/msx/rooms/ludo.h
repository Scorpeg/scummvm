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

#ifndef LABYRINTH_MSX_LUDO_H
#define LABYRINTH_MSX_LUDO_H

#include "labyrinth/msx/game/room.h"

namespace Labyrinth {

namespace MSX2 {

class Ludo {
protected:
	explicit Ludo(RoomServices &room) : _services(room) {}

	enum { kStandPose = 64 };
	enum Mode { kFollow, kSummon, kMakeSpace };
	enum Direction { kStand, kWalkRight, kWalkLeft };

	void saveBackdrop();
	void restore(byte x);
	void chooseStep();
	void drawLudo(byte pose, bool calling);
	void drawStep(bool odd);
	bool advanceCall(bool stopWalking);

	bool _active = false;
	byte _phase = 0;
	byte _call = 0;
	byte _x = 0;
	Mode _mode = kFollow;
	Direction _direction = kStand;

private:
	RoomServices &_services;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
