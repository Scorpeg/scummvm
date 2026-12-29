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

#include "common/endian.h"

#include "labyrinth/shared/game/scene_state.h"
#include "labyrinth/shared/game/state.h"
#include "labyrinth/shared/sound.h"

namespace Labyrinth {

namespace {

enum ActorActionData {
	kBodyParts = 6,
	kPartCount = 7,
	kHeadOffset = 0x220,
	kDropSpeed = 0x2bf,
	kExitEntry = 0x345,
	kExitScene = 0x346,
	kTerrainHooks = 0x355,
	kItemThrow = 0x38b,
	kHeadThrow = 0x38c,
	kItemVelocity = 0x38d,
	kItemLanding = 0x38f,
	kItemFlight = 0x390,
	kItemShape = 0x391,
	kReleasePose = 0x3a6,
	kHeadPose = 0x3a7,
	kFaceItem = 0x3a8,
	kRiseStep = 0x3420,
	kLastHeadStep = 0x3dc2,
	kExitIndex = 0x4170,
	kExitThresholds = 0x14e,
	kExitVariants = 0x16e,
	kExitScenes = 0x17e,
	kExitEntries = 0x18e
};

} // namespace

void SceneState::clearActorSpeed(byte actor) {
	for (uint plane = 0; plane < 3; ++plane)
		workRam[kActorSpeed + 4 * plane + actor] = 0;
}

void SceneState::chooseTerrainExit() {
	if (!(workRam[kSceneSetup] & 0x80)) {
		_state->requestedScene = workRam[kExitScene];
		_state->entryMode = workRam[kExitEntry];
		return;
	}
	useMapExit(findMapExit());
}

byte SceneState::findMapExit() const {
	byte index = 0;
	while (index < 15 && workRam[kPlayerCell] > sceneMap[kExitThresholds + index])
		++index;
	return index;
}

byte SceneState::resolveMapExit(byte index) {
	const byte variant = sceneMap[kExitVariants + index];
	if (variant) {
		byte choice;
		if (variant == 1)
			choice = _state->nameSum;
		else if (variant == 2)
			choice = _state->gameVariant;
		else
			choice = _state->stepSeed();
		index |= choice & 0x60;
	}
	return index;
}

void SceneState::useMapExit(byte index) {
	residentByte(kExitIndex) = index;
	index = resolveMapExit(index);
	_state->requestScene(sceneMap[kExitEntries + index], sceneMap[kExitScenes + index]);
	if (!_state->requestedScene && (workRam[kActorWidthMode] & 0x80) && sound)
		sound->playEffect(28);
}

void SceneState::placeThrownItem(byte distance) {
	const uint16 x = _state->actors[kPlayerActor].x();
	const uint16 target = x + distance;
	_state->actors[kItemActor].xLow = byte(target);
	_state->actors[kItemActor].xHigh = byte(target >> 8);
	_state->actors[kItemActor].depth = _state->actors[kPlayerActor].depth + 21;
}

void SceneState::advanceItemThrow() {
	byte &step = workRam[kItemThrow];
	memset(workRam + kPoseSteps + 1, step, kBodyParts);
	if (++step >= 6)
		step = 0xff;
	if (step == 3) {
		placeThrownItem(6);
		const byte depth = _state->actors[kPlayerActor].depth;
		const byte distance = depth < 20 ? 23 - depth : 4;
		workRam[kItemLanding] = distance * 2;
		WRITE_LE_UINT16(workRam + kItemVelocity, distance << 6);
		workRam[kActorModes + kItemActor] = workRam[kItemShape];
		workRam[kItemFlight] = 0;
	}
	workRam[kActorAction] = residentByte(kLastAction) = 6;
}

void SceneState::advanceHeadThrow(byte step) {
	memset(workRam + kPoseSteps + 1, step, kBodyParts);
	if (!(workRam[kHeadThrow] & 0x80)) {
		const byte previous = residentByte(kLastHeadStep);
		residentByte(kLastHeadStep) = step;
		if (step == 1 && !previous) {
			placeThrownItem(3);
			const uint depth = _state->actors[kPlayerActor].depth + 21;
			workRam[kItemLanding] = byte(depth + 12 + (depth >> 8));
			WRITE_LE_UINT16(workRam + kItemVelocity, 456);
			workRam[kActorModes + kItemActor] = 6;
		}
	}
	workRam[kActorAction] = residentByte(kLastAction) = 7;
}

void SceneState::faceThrownItem() {
	bool facingLeft;
	if (workRam[kActorModes + kItemActor] & 0x80) {
		facingLeft = residentByte(kLastHeading) & 0x80;
	} else {
		const uint16 item = _state->actors[kItemActor].x();
		const uint16 player = _state->actors[kPlayerActor].x();
		facingLeft = item < player;
	}
	workRam[kActorFacing] = facingLeft ? 0xff : 0;
	workRam[kActorAction] = 8;
}

void SceneState::advancePlayerRise() {
	if (++residentByte(kRiseStep) == 1) {
		workRam[kActorAction] = residentByte(kLastAction) = 5;
		memset(workRam + kPoseSteps + residentByte(kFirstPart), 0, kPartCount);
		workRam[kRiseLow] = workRam[kRiseHigh] = 0;
	} else {
		workRam[kRiseLow] += 6;
		if (workRam[kRiseLow] & 0x80) {
			workRam[kActorAction] = 0;
			residentByte(kRiseStep) = 0xff;
			workRam[kRiseLow] = workRam[kRiseHigh] = 0;
			_state->actors[kPlayerActor].depthHigh = 0;
			_state->actors[kPlayerActor].depth = 12;
			chooseTerrainExit();
		}
	}
	if (workRam[kSceneSetup] & 0x80) {
		const byte x = _state->actors[kPlayerActor].xLow;
		const byte centre = (x & 0xc0) | 0x20;
		_state->actors[kPlayerActor].xLow = (centre + x) >> 1;
	}
	workRam[kPoseChanged] = 1;
}

void SceneState::advancePoseRamp(byte actor) {
	byte &ramp = workRam[kPoseRamp + actor];
	const byte next = ramp + (image().appleRules ? 2 : 1);
	if (next >= 8 && !actor && !(workRam[kReleasePose] & 0x80)) {
		if (!workRam[kPoseSteps + 1])
			ramp = workRam[kReleasePose] = 0xff;
		workRam[kActorAction] = 9;
	} else {
		ramp = next >= 8 ? 7 : next;
		memset(workRam + kPoseSteps + residentByte(kFirstPart + actor), 4 + (ramp >> 1), kPartCount);
		workRam[kActorAction + actor] = 10;
	}
	workRam[kPoseChanged] = 1;
}

void SceneState::advanceDepthMotion(byte actor) {
	byte &phase = workRam[kDepthMotion + actor];
	byte &speed = workRam[kDropSpeed + actor];
	byte &offset = workRam[kHeadOffset + actor];
	if (++phase == 1) {
		if (!actor)
			workRam[kHeadPose] = workRam[kFaceItem] = residentByte(kRiseStep) = 0xff;
		workRam[kActorAction + actor] = 10;
		memset(workRam + kPoseSteps + residentByte(kFirstPart + actor), 0, kPartCount);
		speed = 0;
	} else {
		speed += 3;
		offset -= speed;
		if (!(offset & 0x80)) {
			workRam[kActorAction + actor] = 0;
			phase = 0xff;
			_state->actors[actor].depthHigh = 0;
			_state->actors[actor].depthFraction = 0;
			_state->actors[actor].depth = 12;
			offset = speed = 0;
			if (actor) {
				workRam[kActorModes + actor] = 0xff;
			} else if (!(workRam[kSceneSetup] & 0x80)) {
				chooseTerrainExit();
			} else if (workRam[kTerrainHooks]) {
				byte hook;
				do {
					hook = _state->stepSeed() & 3;
				} while (hook >= workRam[kTerrainHooks]);
				workRam[kSceneSetup] = hook;
				memset(workRam + kActorModes + 1, 0xff, 3);
			} else {
				workRam[kActorModes] = 0xff;
			}
			++workRam[kSpriteRequest];
		}
	}
	if (!actor) {
		for (byte other = 1; other <= 2; ++other) {
			if (!(workRam[kActorModes + other] & 0x80))
				workRam[kActorModes + other] = 0;
			clearActorSpeed(other);
		}
	}
	workRam[kPoseChanged] = 1;
}

} // namespace Labyrinth
