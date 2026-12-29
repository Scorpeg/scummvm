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

#ifndef LABYRINTH_APPLE_TIMING_H
#define LABYRINTH_APPLE_TIMING_H

#include "labyrinth/shared/graphics/timing.h"

namespace Labyrinth {

enum {
	kAppleClockTwice = 2040969,
	kAppleClockStep = 25,
	kPollsPerGroup = 10,
	kPollCycles = 99716,
	kNextGroupCycles = 6,
	kPollExitCycles = 48,
	kTimeoutCycles = 53,
	kCancelSceneCycles = 3,
	kGateLoadedCycles = 2991527,
	kGateCachedCycles = 5983025
};

inline uint appleWaitFrames(uint64 cycles) {
	const uint64 frame = uint64(kAppleClockTwice) * kNtscFrameCycles;
	return (cycles * 2 * kNtscClock + frame - 1) / frame;
}

inline uint appleGateFrames(bool cached) {
	return appleWaitFrames(cached ? kGateCachedCycles : kGateLoadedCycles);
}

inline uint appleRoomFrames(uint poll, bool timeout, bool cancelScene) {
	const uint groups = timeout ? poll / kPollsPerGroup : (poll - 1) / kPollsPerGroup;
	const uint cycles = poll * kPollCycles + groups * kNextGroupCycles;
	return appleWaitFrames(cycles + (timeout ? kTimeoutCycles : kPollExitCycles) +
	                       (cancelScene ? kCancelSceneCycles : 0));
}

} // namespace Labyrinth

#endif
