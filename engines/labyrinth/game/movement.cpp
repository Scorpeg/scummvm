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

#include "labyrinth/game/movement.h"

namespace Labyrinth {

namespace {

enum {
	kRunThreshold = 7,
	kHalfCellBarrier = 1,
	kCellHalf = 32,
	kBogMinDepth = 64,
	kBogLeftEdge = 64,
	kBogRightEdge = 80,
	kWalkSubpixels = 192,
	kRunSubpixels = 256
};

} // namespace

HorizontalCandidate chooseHeading(byte input, byte previousHeading, byte repeatCounter) {
	HorizontalCandidate step = {previousHeading, repeatCounter, input == 0};
	if (step.released) {
		if ((int8)previousHeading < 0)
			++step.heading;
		else if (previousHeading)
			--step.heading;
		if ((int8)repeatCounter >= 0)
			--step.repeatCounter;
	} else if ((int8)input >= 0 && (int8)previousHeading < 0) {
		++step.heading;
	} else if ((int8)input < 0 && (int8)previousHeading >= 0) {
		--step.heading;
	} else {
		step.heading = input;
		byte nextRepeat = repeatCounter + 1;
		if (nextRepeat < kRunThreshold)
			step.repeatCounter = nextRepeat;
		else
			step.heading += (int8)input < 0 ? -1 : 1;
	}
	return step;
}

byte constrainHorizontal(byte heading, const HorizontalConstraints &terrain) {
	if (!heading)
		return 0;
	const bool movingLeft = (int8)heading < 0;
	const bool inRightHalf = (terrain.playerX & kCellHalf) != 0;
	if (terrain.useScreenBounds) {
		if (movingLeft ? terrain.blockedDirection < 0 : terrain.blockedDirection > 0)
			return 0;
	} else if (terrain.currentTerrain == kHalfCellBarrier) {
		if (movingLeft == inRightHalf)
			return 0;
	} else if (terrain.adjacentTerrain == kHalfCellBarrier && movingLeft != inRightHalf) {
		return 0;
	}
	if (!movingLeft && terrain.inBog && terrain.playerDepth >= kBogMinDepth &&
		terrain.playerX >= kBogLeftEdge && terrain.playerX < kBogRightEdge)
		return 0;
	return heading;
}

void setHorizontalVelocity(HorizontalVelocityState &motion) {
	const int8 heading = (int8)motion.heading;
	const bool running = heading == 2 || heading == -2;
	motion.strideSize = running ? 2 : 1;
	motion.walkAction = heading ? motion.strideSize : 0;
	if (!heading) {
		motion.subpixelVelocity = 0;
		motion.depthActionOverride = 0;
		return;
	}
	motion.lastHeading = motion.heading;
	motion.subpixelVelocity = running ? kRunSubpixels : kWalkSubpixels;
	if (heading < 0) {
		motion.actorAction = motion.heading;
		motion.facingLeftMask = 0xff;
		motion.subpixelVelocity = -motion.subpixelVelocity;
	}
	if (motion.inBog && (motion.inBogDepthBand || motion.actorDepthOffset))
		motion.subpixelVelocity /= 2;
}

} // namespace Labyrinth
