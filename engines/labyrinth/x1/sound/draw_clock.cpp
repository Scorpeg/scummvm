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

#include "labyrinth/x1/sound/draw_clock.h"

namespace Labyrinth {

namespace X1 {

void DrawClock::reset() {
	_parts = _changes = 0;
	_ticks = 0;
	memset(_age, 0, sizeof(_age));
}

void DrawClock::begin() {
	_ticks = 0;
	_changes = 0;
	for (byte &age : _age)
		if (age)
			--age;
}

void DrawClock::countPart() {
	if (!(++_parts & 1))
		return;
	if (_parts < kBudget)
		++_ticks;
	else
		_parts = 0;
}

void DrawClock::countChange() {
	if ((++_changes & 1) && _changes < kBudget)
		++_ticks;
}

void DrawClock::blend(uint x, uint y) {
	_age[x / 2 * kRows + y / 2] = 2;
	countPart();
}

uint DrawClock::background(bool reset) {
	if (reset)
		memset(_age, 0, sizeof(_age));
	return ARRAYSIZE(_age) / 2;
}

uint DrawClock::finish(bool full) {
	if (full)
		return _ticks + background(false);
	if (_parts < kBudget)
		_ticks += kBudget - _parts;
	for (byte age : _age)
		if (age)
			countChange();
	const uint used = _age[ARRAYSIZE(_age) - 1] ? _changes : 0;
	for (uint i = used; i < kBudget; ++i) {
		countPart();
		countChange();
	}
	return _ticks;
}

} // namespace X1

} // namespace Labyrinth
