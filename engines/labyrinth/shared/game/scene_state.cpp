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

#include "labyrinth/shared/game/scene_state.h"

#include "common/endian.h"

#include "labyrinth/apple2/graphics/timing.h"
#include "labyrinth/shared/game/state.h"

namespace Labyrinth {

namespace {

enum {
	kEditedCell = 0x5929,
	kEditedTile = 0x5928,
	kFirstSavedMap = 2,
	kInventory = kWheelBase + kInventoryOffset,
	kMapSizeX = 0x02c6,
	kMapSizeY = 0x02c9,
	kMapSpan = 0x106,
	kSceneTraitsTable = 0x594e,
	kTransientMap = 4,
	kAnswerLength = 0x6682,
	kCachedScale = 0x2afb,
	kResetSceneOnExit = 0x0927,
	kItemLimit = 0x038f,
	kItemVelocity = 0x038d,
	kMovementInterval = 10,
	kNegativeSpeed = 0x8000,
	kNoActor = 0xff
};

} // namespace

void SceneState::loadSceneItems(const GameState &state) {
	for (uint item = kItemCount; item; --item)
		residentByte(kInventory + item) = state.itemCounts[item];
	workRam[kSeconds] = state.clockSeconds;
	workRam[kMinutes] = state.clockMinutes;
	workRam[kHours] = state.clockHours;
}

void SceneState::saveSceneItems(GameState &state) {
	for (uint item = kItemCount; item; --item)
		state.setItemCount(item, residentByte(kInventory + item));
	state.clockSeconds = workRam[kSeconds];
	state.clockMinutes = workRam[kMinutes];
	state.clockHours = workRam[kHours];
}

void SceneState::prepareSlotCopy(GameState &state) {
	saveSceneItems(state);
	state.requestedScene = state.currentScene;
	state.currentScene = kEntranceGate;
	state.movement.fraction = workRam[kPlayerFraction];
	state.movement.column = workRam[kPlayerColumn];
	if (state.requestedScene == kUpsideDownRoom)
		state.actors[kPlayerActor].xLow = state.movement.column;
	state.movement.node = workRam[kPathNode];
	state.movement.progress = workRam[kPathProgress];
	state.movement.direction = workRam[kPathDirection];
	state.movement.turn = workRam[kPathTurn];
	state.movement.facing = workRam[kActorFacing];
	state.sealScene(true);
}

void SceneState::changeSceneTile(byte cell, byte tile) {
	tile &= 15;
	residentByte(kEditedTile) = tile;
	residentByte(kEditedCell) = cell;
	sceneMap[cell] = tile;
	const byte scene = _state->currentScene;
	if (scene >= kFirstSavedMap && scene != kTransientMap)
		_state->rememberSceneTile(cell, tile);
	if (scene == kDoorKnockers || scene == kDoorKnockersReturn) {
		_state->currentScene = scene == kDoorKnockers ? kDoorKnockersReturn : kDoorKnockers;
		_state->rememberSceneTile(cell, tile);
		_state->currentScene = scene;
	}
	_state->requestedScene = 0;
}

void SceneState::setSceneGeometry(byte scene) {
	if (bound() && image().appleRules) {
		for (byte actor = 0; actor <= kItemActor; ++actor)
			workRam[kActorOrder + actor] = actor;
	}
	memset(workRam + kSceneTraits, 0xff, 13);
	const byte trait = residentByte(kSceneTraitsTable + scene);
	if (!(trait & 0x80))
		workRam[kSceneTraits + trait] = 0;
	workRam[kActorWidthMode] = sceneMap[kNarrowActors] ? 0xff : 0;
	workRam[kMapColumnMask] = residentByte(kColumnMasks + sceneMap[kMapShift]);
	workRam[kMapRowMask] = residentByte(kRowMasks + sceneMap[kMapShift]);
	workRam[kWorldMask] = workRam[kMapColumnMask] >> 2;
	WRITE_LE_UINT24(workRam + kMapSizeX, uint32(sceneMap[kMapSpan]) << 14);
	WRITE_LE_UINT24(workRam + kMapSizeY, kWorldCenter);
}

byte SceneState::sceneNpc() const {
	return workRam[kSceneNpc];
}

void SceneState::installBlocks(const Bytes &blocks) {
	if (!blocks.empty() && blocks.size() <= sizeof(blockData))
		memcpy(blockData, blocks.data(), blocks.size());
	residentByte(kCachedScale) = residentByte(kCachedScale + 1) = 0;
}

void SceneState::startRoomDelay(byte groups) {
	if (!_image->appleRules) {
		startSecondDelay(groups);
		return;
	}
	_waitFrame = 0;
	_waitPoll = 1;
	_waitLimit = (groups ? groups : 256) * kPollsPerGroup;
}

bool SceneState::roomDelayDone() {
	if (!_image->appleRules)
		return secondDelayDone();
	const bool cancelScene = residentByte(kResetSceneOnExit) & 0x80;
	++_waitFrame;
	if (_waitPoll <= _waitLimit && _waitFrame >= appleRoomFrames(_waitPoll, false, cancelScene)) {
		++_waitPoll;
		if (input.appleKeyReady() || !(input.portPins & kStickFire)) {
			if (cancelScene)
				_state->requestedScene = 0;
			return true;
		}
	}
	if (_waitFrame < appleRoomFrames(_waitLimit, true, cancelScene))
		return false;
	if (cancelScene)
		_state->requestedScene = 0;
	return true;
}

void SceneState::startSecondDelay(byte seconds) {
	_secondsLeft = seconds;
	startFrameDelay(60);
}

bool SceneState::secondDelayDone() {
	if (!frameDelayDone())
		return false;
	if (!--_secondsLeft)
		return true;
	startFrameDelay(60);
	return false;
}

void SceneState::beginCurtainWait(byte seconds) {
	_curtainQueue = workRam[kKeyQueueLength];
	_awaitFireRelease = false;
	startSecondDelay(seconds);
}

bool SceneState::curtainWaitDone() {
	if (!_awaitFireRelease) {
		if (workRam[kSampledButtons]) {
			_awaitFireRelease = true;
		} else if (workRam[kKeyQueueLength] != _curtainQueue) {
			--workRam[kKeyQueueLength];
			_awaitFireRelease = true;
		} else if (secondDelayDone()) {
			_awaitFireRelease = true;
		}
	}
	if (!_awaitFireRelease || (workRam[kSampledButtons] & kStickFire))
		return false;
	workRam[kFireLatch] = 0xff;
	residentByte(kAnswerLength) = 0;
	if (residentByte(kResetSceneOnExit) & 0x80)
		_state->requestedScene = 0;
	return true;
}

void SceneState::takeQueuedScene() {
	const byte queued = workRam[kQueuedScene];
	if (queued & 0x80)
		return;
	const bool acceptZero = _image->appleRules;
	if ((_state->requestedScene & 0x80) || (acceptZero && !_state->requestedScene)) {
		_state->requestedScene = queued;
		if ((queued || acceptZero) && _state->entryMode == kNoEntryTile)
			_state->entryMode = 1;
	}
	workRam[kQueuedScene] = 0xff;
}

void SceneState::captureEntryTiles() {
	residentByte(kEntryTiles) = _state->entryMode;
	if (_state->restorePosition & 0x80) {
		if (!image().appleRules || (workRam[kDepthBands] & 0x80))
			residentByte(kEntryTiles) = kNoEntryTile;
		_state->restorePosition = 0;
	}
	residentByte(kEntryTiles + 1) = residentByte(kEntryTiles + 2) = 0xff;
}

void SceneState::tickSceneClock() {
	if (_state->currentScene == kFinalConfrontation)
		return;
	workRam[kSecondTimer] -= image().appleRules ? kAppleClockStep : 1;
	if (!(workRam[kSecondTimer] & 0x80))
		return;
	const byte reload = 59;
	workRam[kSecondTimer] = reload;
	byte minutes = workRam[kMinutes];
	byte seconds = workRam[kSeconds] - 1;
	if (seconds & 0x80) {
		seconds = reload;
		if (--minutes & 0x80) {
			minutes = reload;
			if (--workRam[kHours] & 0x80)
				_state->gameOutcome = 0;
		}
	}
	workRam[kSeconds] = seconds;
	workRam[kMinutes] = minutes;
}

bool SceneState::takeMovementTick() {
	if (workRam[kMoveTimer] < kMovementInterval)
		return false;
	workRam[kMoveTimer] = 0;
	return true;
}

void SceneState::advanceItemDepth(byte gravity) {
	const uint16 speed = READ_LE_UINT16(workRam + kItemVelocity) - gravity;
	WRITE_LE_UINT16(workRam + kItemVelocity, speed);
	const uint16 height = (_state->actors[kItemActor].depth << 8) | _state->actors[kItemActor].depthFraction;
	const uint16 next = height + speed;
	_state->actors[kItemActor].depthFraction = next;
	_state->actors[kItemActor].depth = next >> 8;
	if (gravity == 4) {
		if ((speed & kNegativeSpeed) && (next >> 8) < workRam[kItemLimit])
			workRam[kVisibleModes + 3] = workRam[kActorModes + 3] = kNoActor;
	} else if (--workRam[kItemLimit] & 0x80) {
		workRam[kActorModes + 3] = kNoActor;
		workRam[kVisibleModes + 3] = 7;
		workRam[kItemSettled] = 1;
	}
}

} // namespace Labyrinth
