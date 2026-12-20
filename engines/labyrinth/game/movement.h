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

#ifndef LABYRINTH_MOVEMENT_H
#define LABYRINTH_MOVEMENT_H

#include "common/scummsys.h"

namespace Labyrinth {

struct HorizontalCandidate {
	byte heading;
	byte repeatCounter;
	bool released;
};

byte appleHeading(byte input, byte previous, bool walkOnly);
HorizontalCandidate chooseHeading(byte input, byte previousHeading, byte repeatCounter);

struct HorizontalConstraints {
	bool useScreenBounds;
	int8 blockedDirection;
	byte currentTerrain;
	uint16 playerX;
	bool inBog;
	byte playerDepth;
	byte adjacentTerrain;
};

byte constrainHorizontal(byte heading, const HorizontalConstraints &terrain);

struct HorizontalVelocityState {
	byte heading;
	bool inBog;
	bool inBogDepthBand;
	byte actorDepthOffset;
	byte depthActionOverride;
	byte lastHeading;
	byte actorAction;
	byte facingLeftMask;
	int32 subpixelVelocity;
	byte strideSize;
	byte walkAction;
};

int32 npcVelocity(byte magnitude, byte heading, bool apple);
void setHorizontalVelocity(HorizontalVelocityState &motion, bool apple = false);

} // namespace Labyrinth

#endif
