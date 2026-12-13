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

#ifndef LABYRINTH_TIMING_H
#define LABYRINTH_TIMING_H

#include "common/scummsys.h"

namespace Labyrinth {

enum {
	kNtscLineCycles = 65,
	kResidentEntryPhase = 161 * kNtscLineCycles + 24,
	kNtscClock = 1022727,
	kNtscFrameCycles = 17095,
	kMovieCardCycles = 14007357,
	kGateCardCycles = 5560342,
	kHallwayCardCycles = 24196332,
	kGoblinCardCycles = 28414241,
	kGuardCardCycles = 21776913
};

inline uint32 cyclesToMillis(uint32 cycles) {
	return (uint64(cycles) * 1000 + kNtscClock - 1) / kNtscClock;
}

inline uint32 cyclesToFrames(uint32 cycles) {
	return (cycles + kNtscFrameCycles - 1) / kNtscFrameCycles;
}

} // namespace Labyrinth

#endif
