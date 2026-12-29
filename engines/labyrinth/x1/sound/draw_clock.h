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

#ifndef LABYRINTH_X1_DRAW_CLOCK_H
#define LABYRINTH_X1_DRAW_CLOCK_H

#include "labyrinth/shared/game/field.h"

namespace Labyrinth {

namespace X1 {

struct SoundService {
	virtual ~SoundService() = default;
	virtual void serviceSound(uint count) = 0;
};

class DrawClock {
public:
	void reset();
	void begin();
	void blend(uint x, uint y);
	uint finish(bool full);
	uint background(bool reset);

private:
	enum {
		kColumns = Scripts::kViewWidth / 2,
		kRows = Scripts::kViewHeight / 2,
		kBudget = 32
	};
	byte _age[kColumns * kRows] = {};
	byte _parts = 0;
	byte _changes = 0;
	uint _ticks = 0;

	void countPart();
	void countChange();
};

} // namespace X1

} // namespace Labyrinth

#endif
