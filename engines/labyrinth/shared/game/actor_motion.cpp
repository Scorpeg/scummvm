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

#include "common/util.h"

#include "labyrinth/shared/game/movement.h"
#include "labyrinth/shared/game/scene_state.h"
#include "labyrinth/shared/game/state.h"

namespace Labyrinth {

namespace {

enum {
	kAppleDepthStep = 3,
	kAppleNarrowStep = 1,
	kMinGapHigh = 0xfe,
	kMaxGapHigh = 1,
	kMinGap = 0x80,
	kMaxGap = 0x7f,
	kLeftEdge = 0x20,
	kRightEdge = 0x10,
	kBothEdges = kLeftEdge | kRightEdge
};

enum MotionData {
	kHeading = 0x28b,
	kVerticalHeading = 0x28f,
	kNpcSpeed = 0x335,
	kMoveDirection = 0x339,
	kPlayerDirection = 0x33d,
	kGapX = 0x347,
	kGapDepth = 0x34b,
	kGapThreshold = 0x377,
	kPreviousXLow = 0x228,
	kPreviousXHigh = 0x22c,
	kElapsed = 0xdc,
	kLastElapsed = 0xdd,
	kBoundSide = 0x341a,
	kStrideControl = 0x3422,
	kDepthOverride = 0x341b,
	kBog = 0x385,
	kBogCentre = 0x389,
	kBogDepth = 0x38a,
	kRiseStep = 0x3420,
	kHeadOffset = 0x220,
	kTerrain = 0xb0,
	kDepthLimit = 0xb2,
	kDoorway = 0xb3,
	kTile = 0xb7,
	kDepthLimits = 0x41f0,
	kDoorways = 0x4200,
	kGapLow = 0x3c35,
	kGapHigh = 0x3c36,
	kGapFlags = 0x3c37,
	kDirections = 0x3c38,
	kCellScratch = 0x3c34,
	kTerrainCell = 0x3b61,
	kHorizontalSteps = 0x40ff,
	kVerticalSteps = 0x4108,
	kSpeedBytes = 0x4111,
	kNpcDepthLimit = 0x4114
};

enum {
	kHookTerrain = 0x344,
	kScreenX = 0x34,
	kScreenXHigh = 0x38
};

enum {
	kItemThrow = 0x38b,
	kHeadThrow = 0x38c,
	kHeadPose = 0x3a7,
	kFaceItem = 0x3a8
};

enum {
	kFloorTrigger = 0x40,
	kFloorBaseInk = 13,
	kC64Multicolor = 8,
	kUses = 0x15e,
	kPatterns = 0x39c7,
	kPackedColor = 0x39cb,
	kSelectedTile = 0x39cc
};

enum {
	kLines = 0x110,
	kBand = 0x39d1,
	kBandCols = 0x39d2,
	kBandRows = 0x39d9,
	kFloor = 0x600,
	kLastTile = 0x39cd,
	kCell = 0xb4,
	kPixel = 0xb5,
	kRow = 0xb6,
	kPlayerCellId = 0x371,
	kExitTile = 0x372,
	kDeltaX = 0x38fb,
	kDeltaY = 0x38fc,
	kNextCell = 0x38fd
};

struct ColorSpan {
	byte tile;
	uint16 offset;
	byte count;
	bool high;
};

static const ColorSpan kFloorSpans[] = {
	{0, 0x447, 8, true},
	{0, 0x457, 8, true},
	{0, 0x479, 6, false},
	{1, 0x4c1, 7, true},
	{1, 0x4d1, 7, true},
	{1, 0x4d0, 1, true},
	{1, 0x4f2, 6, false},
	{2, 0x483, 4, true},
	{2, 0x4b4, 3, false},
	{3, 0x520, 4, false},
	{4, 0x50c, 1, true},
	{4, 0x52b, 1, false},
	{4, 0x53b, 2, false},
	{5, 0x5c8, 5, true},
	{5, 0x5d8, 7, true},
	{5, 0x5f8, 3, false},
};

} // namespace

bool SceneState::readActorTerrain(const Common::Functor1<byte, bool> &roomHook, byte actor) {
	if (workRam[kSceneSetup] & 0x80) {
		const uint16 x = _state->actors[actor].x();
		const byte cell = (x >> 6) & workRam[kMapColumnMask];
		workRam[kPlayerCell] = cell;
		workRam[kTile] = sceneMap[cell];
		const byte terrain = sceneMap[kTerrainTypes + (workRam[kTile] & 15)];
		workRam[kTerrain] = terrain;
		const byte index = terrain & 0x80 ? 0 : terrain;
		workRam[kDepthLimit] = residentByte(kDepthLimits + index);
		workRam[kDoorway] = residentByte(kDoorways + index);
	} else {
		if (!roomHook(MIN<byte>(workRam[kSceneSetup], 2)))
			return false;
		const byte terrain = workRam[kHookTerrain];
		workRam[kTerrain] = terrain;
		workRam[kDepthLimit] = residentByte(kDepthLimits + terrain);
		workRam[kDoorway] = residentByte(kDoorways + terrain);
		const byte group = workRam[kActorOrder];
		const byte low = workRam[byte(kScreenX + group)];
		const byte high = workRam[byte(kScreenXHigh + group)];
		if (high & 0x80)
			residentByte(kBoundSide) = 0xff;
		else if (high || low >= 162)
			residentByte(kBoundSide) = 1;
		else
			residentByte(kBoundSide) = low >= 70 ? 0 : 0xff;
	}
	return true;
}

bool SceneState::readActorTile(const Common::Functor1<byte, bool> &roomHook, ActorTile &result, byte actor) {
	if (!readActorTerrain(roomHook, actor))
		return false;
	result.cell = workRam[kPlayerCell];
	result.tile = sceneMap[result.cell] & 15;
	result.terrain = workRam[kTerrain];
	return true;
}

void SceneState::beginGroundMovement() {
	if (bound() && image().appleRules) {
		input.consumeAppleStick(workRam);
		const bool narrow = (workRam[kSceneSetup] & 0x80) && sceneMap[kNarrowActors] == 2;
		workRam[kMovementStep] = narrow ? kAppleNarrowStep : kAppleDepthStep;
	} else {
		input.consumeJoystick(workRam);
		workRam[kLastElapsed] = workRam[kElapsed];
		byte step = MIN<byte>(workRam[kElapsed], 20);
		step = (step + 3) >> 2;
		if (sceneMap[kNarrowActors] == 2)
			step = (step + 1) >> 1;
		workRam[kMovementStep] = step;
	}
	workRam[kElapsed] = 0;
	memset(workRam + kActorFacing, 0, 3);
}

void SceneState::selectPlayerHeading() {
	byte &heading = workRam[kHeading];
	const byte inputX = workRam[kHorizontalInput];
	if (workRam[kActorWidthMode] & 0x80) {
		heading = inputX;
		return;
	}
	if (image().appleRules) {
		heading = appleHeading(inputX, heading, residentByte(kStrideControl) & 0x80);
	} else {
		const HorizontalCandidate step = chooseHeading(inputX, heading, residentByte(kStrideControl));
		residentByte(kStrideControl) = step.repeatCounter;
		heading = step.heading;
	}
	if (!inputX || !heading)
		return;
	const byte cell = (workRam[kPlayerCell] + ((heading & 0x80) ? -1 : 1)) & workRam[kMapColumnMask];
	HorizontalConstraints limits = {};
	limits.useScreenBounds = !(workRam[kSceneSetup] & 0x80);
	limits.blockedDirection = residentByte(kBoundSide);
	limits.currentTerrain = workRam[kTerrain];
	limits.playerX = _state->actors[kPlayerActor].x();
	limits.playerDepth = _state->actors[kPlayerActor].depth;
	limits.adjacentTerrain = sceneMap[kTerrainTypes + (sceneMap[cell] & 15)];
	limits.inBog = !(workRam[kBog] & 0x80);
	heading = constrainHorizontal(heading, limits);
}

byte SceneState::reachDepthLimit(byte action) {
	const byte x = _state->actors[kPlayerActor].xLow;
	const bool beyondBog = !(workRam[kBog] & 0x80) && (_state->actors[kPlayerActor].xHigh || x >= 80);
	if (beyondBog || !(workRam[kDoorway] & 0x80)) {
		chooseTerrainExit();
		return 4;
	}
	if (!workRam[kHeading])
		action = 0;
	const byte offset = x & 63;
	if (workRam[kTerrain] == 4 && (!(workRam[kSceneSetup] & 0x80) || (offset >= 28 && offset < 36)))
		residentByte(kRiseStep) = 0;
	return action;
}

void SceneState::advancePlayerDepth(byte action, byte depthOverride) {
	if (workRam[kTile] & 0x80) {
		workRam[kActorAction] = action;
		chooseTerrainExit();
		return;
	}
	const byte vertical = workRam[kVerticalHeading];
	const byte step = workRam[kMovementStep];
	const byte limit = workRam[kDepthLimit];
	const byte depth = _state->actors[kPlayerActor].depth;
	if (vertical & 0x80) {
		if (!action)
			action = 3;
		_state->actors[kPlayerActor].depth = depth - step;
		if (depth < step) {
			_state->actors[kPlayerActor].depthHigh = 0;
			_state->actors[kPlayerActor].depth = 0;
			_state->actors[kPlayerActor].depthFraction = 0;
			if (!workRam[kHeading])
				action = 0;
		}
	} else if (vertical) {
		if (!action || !(depthOverride & 0x80))
			action = 4;
		if (depth < limit)
			_state->actors[kPlayerActor].depth = MIN<byte>(depth + step, limit);
		else
			action = reachDepthLimit(action);
	}
	if (!_state->actors[kPlayerActor].depthHigh) {
		const byte next = _state->actors[kPlayerActor].depth;
		if (next & 0x80) {
			chooseTerrainExit();
			action = 0;
		} else if (next >= limit) {
			_state->actors[kPlayerActor].depth = limit;
		}
	}
	workRam[kActorAction] = action;
}

void SceneState::movePlayer() {
	const bool ground = workRam[kSceneSetup] & 0x80;
	const byte locks = workRam[kPoseRamp] & workRam[kDepthMotion] & residentByte(kRiseStep) &
					   workRam[kItemThrow] & workRam[kHeadThrow] & workRam[kRiseLock] & workRam[kHeadPose] & workRam[kFaceItem];
	if ((workRam[kActorModes] & 0x80) || (ground && _state->currentScene == kWallOfHands) || !(locks & 0x80)) {
		clearActorSpeed(0);
		return;
	}
	selectPlayerHeading();
	byte &heading = workRam[kHeading];
	byte &vertical = workRam[kVerticalHeading];
	byte &depthOverride = residentByte(kDepthOverride);
	depthOverride = 0xff;
	vertical = workRam[kVerticalInput];
	const bool narrow = workRam[kActorWidthMode] & 0x80;
	if (!narrow && ground && !(workRam[kDoorway] & 0x80) && _state->actors[kPlayerActor].depth > residentByte(kDepthLimits)) {
		if (vertical == 1)
			depthOverride = 1;
		heading = 0;
		clearActorSpeed(0);
		const byte x = _state->actors[kPlayerActor].xLow;
		_state->actors[kPlayerActor].xLow = (x + ((x & 0xc0) | 0x20)) >> 1;
	}
	const bool bog = !(workRam[kBog] & 0x80);
	const bool depthBand = !(workRam[kBogDepth] & 0x80);
	if (bog && depthBand && workRam[kTerrain] == 13 && (workRam[kBogCentre] & 0x80)) {
		const byte offset = _state->actors[kPlayerActor].xLow & 63;
		if (offset >= 14 && offset < 50) {
			heading = vertical = 0;
			workRam[kActorAction] = 10;
			clearActorSpeed(0);
			return;
		}
		if ((offset >= 8 && offset < 14 && !(heading & 0x80)) || (offset >= 50 && offset < 56 && (heading & 0x80)))
			heading = 0;
	}
	if (narrow)
		checkNarrowTerrain(0);
	for (byte actor = 2; actor; --actor) {
		if (!(workRam[kActorModes + actor] & 0x80) && !workRam[kPlayerDirection + actor]) {
			if (!((workRam[kGapX + actor] ^ heading) & 0x80))
				heading = 0;
			if (!((workRam[kGapDepth + actor] ^ vertical) & 0x80))
				vertical = 0;
		}
	}
	HorizontalVelocityState motion = {};
	motion.heading = heading;
	motion.depthActionOverride = depthOverride;
	motion.inBog = bog;
	motion.inBogDepthBand = depthBand;
	motion.actorDepthOffset = workRam[kHeadOffset];
	setHorizontalVelocity(motion, bound() && image().appleRules);
	depthOverride = motion.depthActionOverride;
	if (heading)
		residentByte(kLastHeading) = motion.lastHeading;
	if (heading & 0x80) {
		workRam[kActorAction] = motion.actorAction;
		workRam[kActorFacing] = motion.facingLeftMask;
	}
	const uint32 speed = motion.subpixelVelocity;
	for (uint plane = 0; plane < 3; ++plane)
		workRam[kActorSpeed + 4 * plane] = byte(speed >> (8 * plane));
	advancePlayerDepth(motion.walkAction, depthOverride);
}

bool SceneState::moveSceneActors(const Common::Functor1<byte, bool> &roomHook) {
	if (workRam[kDepthBands] & 0x80) {
		if (!readActorTerrain(roomHook))
			return false;
		beginGroundMovement();
		movePlayer();
		if (!roomHook(4))
			return false;
		prepareNpcMotion();
	} else {
		if (bound() && image().appleRules)
			input.consumeAppleStick(workRam);
		else
			input.consumeJoystick(workRam);
		if (!roomHook(4))
			return false;
	}
	return true;
}

byte SceneState::measureWorldGap(byte actor) {
	const uint16 origin = _state->actors[kPlayerActor].x();
	const uint16 other = _state->actors[actor].x();
	const uint16 delta = other - origin;
	byte high = (delta >> 8) & workRam[kWorldMask];
	const byte opposite = high ^ workRam[kWorldMask];
	if (opposite < high)
		high = ~opposite;
	residentByte(kGapHigh) = high;
	const byte low = (byte(delta) >> 1) | (high << 7);
	residentByte(kGapLow) = low;
	if (high & 0x80)
		return high < kMinGapHigh ? kMinGap : (low >> 1) | 0x80;
	return high > kMaxGapHigh ? kMaxGap : low >> 1;
}

byte SceneState::measureScreenGap(byte actor) {
	const uint16 origin = workRam[kPreviousXLow] | (workRam[kPreviousXHigh] << 8);
	const uint16 other = workRam[kPreviousXLow + actor] | (workRam[kPreviousXHigh + actor] << 8);
	const uint16 delta = other - origin;
	residentByte(kGapLow) = byte(delta);
	return byte(delta >> 1);
}

void SceneState::senseActor(byte actor) {
	if (workRam[kActorModes + actor] & 0x80) {
		workRam[kPlayerDirection + actor] = workRam[kGapX + actor] = workRam[kGapDepth + actor] = 0x80;
		return;
	}
	const int depth = _state->actors[actor].depth - _state->actors[kPlayerActor].depth;
	const int8 dy = CLIP(depth, -128, 127);
	workRam[kGapDepth + actor] = byte(dy);
	const int8 dx = workRam[kActorWidthMode] & 0x80 ? measureScreenGap(actor) : measureWorldGap(actor);
	workRam[kGapX + actor] = byte(dx);
	const byte flags = (dx < 0 ? 8 : 0) | (ABS(int(dx)) >= workRam[kGapThreshold] ? 4 : 0) |
					   (dy < 0 ? 2 : 0) | (ABS(int(dy)) >= workRam[kGapThreshold + 1] ? 1 : 0);
	residentByte(kGapFlags) = flags;
	workRam[kPlayerDirection + actor] = residentByte(kDirections + flags);
}

byte SceneState::terrainAt(byte cell) {
	residentByte(kTerrainCell) = cell;
	return sceneMap[kTerrainTypes + (sceneMap[cell] & 15)];
}

void SceneState::touchFloorTile(byte actor, byte tile) {
	residentByte(kSelectedTile) = tile;
	byte &uses = sceneMap[kUses + tile];
	if (!uses) {
		workRam[kDepthMotion + actor] = 0;
		uses = 3;
	} else if (!actor) {
		--uses;
	}
	if (_state->currentScene != kPersecutionOfLudo)
		return;
	_state->requestedScene = 0;
	const byte multicolor = image().appleRules ? 0 : kC64Multicolor;
	const byte ink = (kFloorBaseInk << 4) | multicolor | residentByte(kPatterns + uses);
	residentByte(kPackedColor) = ink;
	const byte pair = (ink << 4) | kFloorBaseInk;
	for (const ColorSpan &span : kFloorSpans)
		if (span.tile == tile)
			memset(blockData + span.offset, span.high ? pair : ink, span.count);
}

void SceneState::checkNarrowTerrain(byte actor) {
	const byte depth = _state->actors[actor].depth;
	byte band = 6;
	while (band && depth < sceneMap[kLines + band])
		--band;
	residentByte(kBand) = band;
	const byte pixel = workRam[kPreviousXLow + actor] + 4;
	workRam[kPixel] = pixel;
	const byte column = (pixel >> 4) | residentByte(kBandCols + band);
	if (!actor)
		workRam[kPlayerCellId] = column;
	const byte cell = (column & 15) | residentByte(kBandRows + band);
	workRam[kCell] = cell;
	workRam[kRow] = cell & 0xf0;
	const byte tile = blockData[kFloor + cell] & 0x7f;
	if (tile >= kFloorTrigger) {
		if (!(residentByte(kLastTile + actor) & 0x80))
			touchFloorTile(actor, tile & 15);
		residentByte(kLastTile + actor) = 0xff;
	} else {
		if (tile && !actor) {
			workRam[kExitTile] = tile & 15;
			useMapExit(workRam[kExitTile]);
			const byte scene = _state->currentScene;
			if (scene == kWiseMansGarden || scene == kWiseMansGardenReturn)
				++sceneMap[kUses + workRam[kExitTile]];
		}
		residentByte(kLastTile + actor) = 0;
	}
	byte &dx = residentByte(kDeltaX);
	byte &dy = residentByte(kDeltaY);
	dx = dy = 0;
	byte &vertical = workRam[kVerticalHeading + actor];
	byte &heading = workRam[kHeading + actor];
	if (vertical & 0x80) {
		if (depth < 6 || byte(depth - 6) < sceneMap[kLines + band]) {
			dy = 0xff;
			if (blockData[kFloor + 16 + cell] & 0x80)
				vertical = dy = 0;
		}
	} else if (vertical && byte(depth + 6) >= sceneMap[kLines + band + 1]) {
		dy = 1;
		const byte edge = blockData[kFloor - 16 + cell];
		if ((edge & 0x80) && (actor || (edge & kBothEdges) != kBothEdges))
			vertical = dy = 0;
	}
	if (heading) {
		const bool left = heading & 0x80;
		if (left ? (pixel & 15) < 7 : (pixel & 15) >= 9) {
			dx = left ? 0xff : 1;
			const byte next = ((cell + dx) & 15) | workRam[kRow];
			residentByte(kNextCell) = next;
			const byte edge = blockData[kFloor + next];
			if ((edge & 0x80) && (actor || !(edge & (left ? kLeftEdge : kRightEdge))))
				heading = dx = 0;
		}
	}
	if (dx && dy && (blockData[kFloor + (dy & 0x80 ? 16 : -16) + residentByte(kNextCell)] & 0x80))
		heading = vertical = 0;
}

void SceneState::moveNpc(byte actor, byte direction) {
	byte &heading = workRam[kHeading + actor];
	byte &vertical = workRam[kVerticalHeading + actor];
	heading = residentByte(kHorizontalSteps + direction);
	vertical = residentByte(kVerticalSteps + direction);
	if (workRam[kActorWidthMode] & 0x80) {
		checkNarrowTerrain(actor);
		residentByte(kNpcDepthLimit) = 128;
	} else {
		if (heading) {
			const byte x = _state->actors[actor].xLow;
			residentByte(kCellScratch) = x << 2;
			const byte cell = ((_state->actors[actor].xHigh << 2) | (x >> 6)) & workRam[kMapColumnMask];
			const bool left = heading & 0x80;
			if ((terrainAt(cell) == 1 || terrainAt(byte(cell + (left ? -1 : 1))) == 1) && ((x & 63) >= 32) == left)
				heading = 0;
		}
		residentByte(kNpcDepthLimit) = 30;
	}
	if (workRam[kActorModes + actor] == 1 && heading) {
		const uint32 speed = npcVelocity(workRam[kNpcSpeed + actor], heading, bound() && image().appleRules);
		for (uint plane = 0; plane < 3; ++plane)
			workRam[kActorSpeed + 4 * plane + actor] = residentByte(kSpeedBytes + plane) = byte(speed >> (8 * plane));
	} else {
		clearActorSpeed(actor);
	}
	byte action = workRam[kNpcIdleAction];
	if (vertical) {
		const byte old = _state->actors[actor].depth;
		const byte step = workRam[kMovementStep];
		byte next;
		if (vertical & 0x80) {
			next = old < step ? 0 : old - step;
			if (old >= step || heading)
				action = workRam[kNpcIdleAction + 2];
		} else {
			const byte limit = residentByte(kNpcDepthLimit);
			next = old + step;
			if (next < limit || heading)
				action = workRam[kNpcIdleAction + 3];
			if (next >= limit)
				next = limit;
		}
		_state->actors[actor].depth = next;
	}
	if (heading) {
		if (heading & 0x80)
			workRam[kActorFacing + actor] = 0xff;
		action = workRam[kNpcIdleAction + 1];
	}
	workRam[kActorAction + actor] = action;
}

void SceneState::prepareNpcMotion() {
	for (byte actor = 2; actor; --actor) {
		const byte direction = workRam[kMoveDirection + actor];
		if ((workRam[kPoseRamp + actor] & workRam[kDepthMotion + actor] & 0x80) && direction && direction < 9) {
			moveNpc(actor, direction);
		} else {
			if ((workRam[kPoseRamp + actor] & workRam[kDepthMotion + actor] & 0x80) && !direction)
				workRam[kActorAction + actor] = workRam[kNpcIdleAction];
			clearActorSpeed(actor);
		}
		senseActor(actor);
	}
}

} // namespace Labyrinth
