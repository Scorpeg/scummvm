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

#include "labyrinth/shared/game/room_script.h"
#include "labyrinth/shared/sound.h"

namespace Labyrinth {

namespace {

enum PathData {
	kPathNode = 0x392, kPathProgress = 0x396, kPathDirection = 0x39a, kPathTurn = 0x39e,
	kPreviousX = 0x228, kProjectedX = 0x234, kJarethStep = 0x2a8,
	kPathColumns = 0x800, kPathRows = 0x900, kPathMoves = 0xa00, kPathSurfaces = 0xb00, kNextNode = 0xc00,
	kManualPath = 0x9077, kChaseDelay = 0x9078, kChasePaused = 0x9079, kGapX = 0x907a, kGapY = 0x907b,
	kThrowIdle = 0x907c, kThrowMode = 0x907d, kSurfaceOrder = 0x907e, kHorizontalMasks = 0x9082,
	kVerticalMasks = 0x9085, kDirectionBits = 0x9088, kColumnSteps = 0x9091, kRowSteps = 0x909a,
	kFirstUpdate = 0x9130, kNerdGone = 0x9131, kThrowTicks = 0x9132, kImpactSound = 0x9133,
	kExitTicks = 0x9134, kWarningPending = 0x9135, kPronoun = 0x9700, kHiddenWords = 0x987e
};

enum PathRules {
	kFloor = 2, kCeiling = 8, kLeftWall = 4, kRightWall = 1, kHorizontal = kFloor | kCeiling,
	kLeftMoves = 7, kDownMoves = 0xc1, kSurfaceOffset = 19, kWallOffset = 11,
	kThrowLimit = 8, kCrystal = 0, kHead = 5, kPeach = 7, kRock = 1,
	kLeftLimit = 48, kRightLimit = 208, kBottom = 124, kHiddenDepth = 192,
	kFollowDistance = 160, kResumeDistance = 80, kReach = 34, kWarningSeconds = 11,
	kCrystalItem = 4, kThrowDelay = 4, kExitDelay = 18, kPlayerAction = 4, kThrowAction = 7
};

enum PathSound {
	kLaunch = 23, kFlying = 18, kDefeat = 21, kPlayerStep = 24, kEnemyStep = 25,
	kCrystalHit = 28, kSoftHit = 16, kRockHit = 20, kDrawing = 26
};

enum PathCommand {
	kGiveCup = 0x9152, kGiveItem = 0x915f, kHitJareth = 0x916c, kAskNerd = 0x918e,
	kCallNerd = 0x91a6, kInsultNerd = 0x91b0, kThrowCrystal = 0x91cc, kThrowHead = 0x91d2,
	kThrowPeach = 0x91d8, kThrowRock = 0x91de, kCallElephant = 0x91fb, kPraiseElephant = 0x920e,
	kDrawElephant = 0x9221, kDrawJareth = 0x923e, kTakeItem = 0x9248, kTellTime = 0x9288,
	kLoadGame = 0x928b, kSaveGame = 0x928e
};

enum PathText {
	kNothingToTake = 0x9291, kNoElephant = 0x92ac, kEraseElephant = 0x92cb, kRefuseItem = 0x935c,
	kJarethReply = 0x93a6, kNerdReply = 0x93fb, kNoNerd = 0x9418, kHasCrystal = 0x9433,
	kMissingCrystal = 0x9460, kNerdInsult = 0x948d, kPraiseReply = 0x9514, kAbsentElephant = 0x9542,
	kElephantReply = 0x9577, kMusicReply = 0x9611, kCupReply = 0x9716, kTooFar = 0x97be,
	kClockWarning = 0x97dc, kVictoryCard = 0x9841
};

byte axisIndex(byte input) {
	return input & 0x80 ? 2 : input;
}

byte axisStep(byte from, byte to) {
	if (to == from)
		return 0;
	return to > from ? 1 : 2;
}

byte pathPixel(byte coordinate) {
	return coordinate * 8 + 6 + ((coordinate >> 5) & 1);
}

byte turnSurface(byte surface, byte exits, byte travel) {
	if (exits & surface)
		return surface;
	if (!((exits >> 4) & surface))
		return 0;
	const bool vertical = !(surface & kHorizontal);
	const bool forward = travel & (vertical ? kDownMoves : kLeftMoves);
	const byte preferred = vertical ? (forward ? kFloor : kCeiling) : (forward ? kLeftWall : kRightWall);
	const byte other = vertical ? (forward ? kCeiling : kFloor) : (forward ? kRightWall : kLeftWall);
	return exits & preferred ? preferred : exits & other;
}

} // namespace

void RoomScript::movePathActors() {
	movePathActor(kItemActor);
	for (int actor = kNpcActor; actor >= kPlayerActor; --actor) {
		if (!(_sceneState.workRam[SceneState::kActorModes + actor] & 0x80))
			movePathActor(actor);
	}
}

byte RoomScript::pathSurface(byte node, byte surface, byte travel) {
	const byte exits = _sceneState.blockData[kPathSurfaces + node];
	byte turn = turnSurface(surface, exits, travel);
	if (!turn && !(field(kManualPath) & 0x80)) {
		for (int i = 3; i >= 0; --i) {
			turn = field(kSurfaceOrder + i);
			if (turn & exits)
				break;
		}
	}
	return turn;
}

void RoomScript::movePathActor(byte actor) {
	byte *ram = _sceneState.workRam;
	byte &mode = ram[SceneState::kActorModes + actor];
	byte &node = ram[kPathNode + actor];
	byte &surface = ram[kPathDirection + actor];
	byte &progress = ram[kPathProgress + actor];
	byte requested = 0;
	if (actor == kPlayerActor) {
		field(kManualPath) = 0xff;
		requested = field(kHorizontalMasks + axisIndex(ram[kHorizontalInput])) &
					field(kVerticalMasks + axisIndex(ram[kVerticalInput]));
	} else if (actor == kNpcActor) {
		if ((field(kThrowIdle) & 0x80) && !(--field(kChaseDelay) & 0x80))
			return;
		field(kChaseDelay) = 1;
		const ActorPosition &enemy = _player.actors[actor];
		const ActorPosition &player = _player.actors[kPlayerActor];
		field(kGapX) = ABS(int(enemy.xLow) - player.xLow);
		field(kGapY) = ABS(int(enemy.depth) - player.depth);
		const int limit = field(kChasePaused) & 0x80 ? kResumeDistance : kFollowDistance;
		const bool pause = (field(kThrowIdle) & 0x80) && field(kGapX) + field(kGapY) >= limit;
		field(kChasePaused) = pause ? 0xff : 0;
		if (pause) {
			placePathActor(actor, 0, false);
			return;
		}
	} else {
		if (field(kThrowIdle) & 0x80) {
			mode = field(kThrowMode);
			if (mode >= kThrowLimit) {
				field(kThrowIdle) = mode = 0xff;
				return;
			}
			field(kThrowIdle) = 0;
			node = ram[kPathNode];
			surface = ram[kPathDirection];
			progress = ram[kPathProgress];
		} else {
			field(kThrowMode) = 0xff;
		}
		requested = progress;
	}
	const byte *path = _sceneState.blockData;
	const bool automatic = actor == kNpcActor || (requested && !path[kPathMoves + node]);
	if (automatic) {
		field(kManualPath) = 0;
		const byte next = path[kNextNode + node];
		const byte dx = axisStep(path[kPathColumns + node], path[kPathColumns + next]);
		const byte dy = axisStep(path[kPathRows + node], path[kPathRows + next]);
		const byte travel = field(kHorizontalMasks + dx) & field(kVerticalMasks + dy);
		surface = pathSurface(next, surface, travel);
		node = next;
		placePathActor(actor, travel, true);
		return;
	}
	const byte left = requested & 0x80 ? (requested << 2) | 1 : requested << 1;
	const byte right = requested & 1 ? (requested >> 2) | 0x80 : requested >> 1;
	byte choices = (requested | left | right) & path[kPathMoves + node];
	while (choices) {
		const byte preferred = choices & requested ? choices & requested : choices;
		int direction = 8;
		while (direction && !(field(kDirectionBits + direction) & preferred))
			--direction;
		if (!direction)
			break;
		const byte travel = field(kDirectionBits + direction);
		const byte column = path[kPathColumns + node] + field(kColumnSteps + direction);
		const byte row = path[kPathRows + node] + field(kRowSteps + direction);
		byte next = node;
		for (int i = 0; i < 256 && path[kPathRows + next] != row; ++i)
			next += row < path[kPathRows + next] ? -1 : 1;
		for (int i = 0; i < 256 && path[kPathColumns + next] != column; ++i)
			next += column < path[kPathColumns + next] ? -1 : 1;
		const byte turn = pathSurface(next, surface, travel);
		if (turn) {
			node = next;
			surface = turn;
			placePathActor(actor, travel, true);
			return;
		}
		choices ^= travel;
	}
	if (actor == kItemActor) {
		field(kThrowIdle) = mode = 0xff;
		return;
	}
	placePathActor(actor, 0, false);
}

void RoomScript::placePathActor(byte actor, byte travel, bool moving) {
	byte *ram = _sceneState.workRam;
	const byte node = ram[kPathNode + actor];
	const byte surface = ram[kPathDirection + actor];
	byte &progress = ram[kPathProgress + actor];
	if (travel)
		progress = travel;
	byte x = pathPixel(_sceneState.blockData[kPathColumns + node]);
	byte y = pathPixel(_sceneState.blockData[kPathRows + node]);
	byte action = moving ? 3 : 1;
	bool facing;
	if (surface & kHorizontal) {
		y += surface & kCeiling ? kSurfaceOffset : -kSurfaceOffset;
		ram[kPathTurn + actor] = surface & kCeiling ? 0xff : 0;
		facing = progress & kLeftMoves;
	} else {
		++action;
		x += surface & kLeftWall ? kWallOffset : -kWallOffset;
		facing = surface & kLeftWall;
		ram[kPathTurn + actor] = progress & kDownMoves ? 0xff : 0;
	}
	if (actor == kPlayerActor) {
		action += kPlayerAction;
		if (!(field(kThrowMode) & 0x80))
			action += action < kThrowAction ? 4 : 2;
	}
	ram[SceneState::kActorAction + actor] = action;
	ram[SceneState::kActorFacing + actor] = facing ? 0xff : 0;
	ActorPosition &pos = _player.actors[actor];
	if (actor == kItemActor) {
		pos.xLow = x;
		pos.xHigh = 0;
		y -= ram[SceneState::kViewOrigin + 4];
		pos.depth = y < kBottom ? y : byte(kHiddenDepth);
	} else {
		ram[kPreviousX + actor] = ram[kProjectedX + actor] = x;
		pos.depth = y;
	}
	if (actor == kItemActor || actor == kNpcActor)
		checkPathHit();
}

void RoomScript::checkPathHit() {
	byte *ram = _sceneState.workRam;
	const ActorPosition &item = _player.actors[kItemActor];
	if ((field(kThrowIdle) & 0x80) || ram[kPathNode + kItemActor] != ram[kPathNode + kNpcActor] ||
		!(ram[kPathDirection + kItemActor] & ram[kPathDirection + kNpcActor]) || (item.depth & 0x80))
		return;
	const uint16 view = ram[SceneState::kViewOrigin + 1] | (ram[SceneState::kViewOrigin + 2] << 8);
	const uint16 x = item.x() - view;
	if (x < kLeftLimit || x >= kRightLimit)
		return;
	field(kThrowMode) = field(kThrowIdle) = 0xff;
	if (!ram[SceneState::kActorModes + kItemActor])
		ram[SceneState::kActorModes + kNpcActor] = 0xff;
	ram[SceneState::kActorModes + kItemActor] = 0xff;
}

bool RoomScript::initUpside() {
	if (!(field(kFirstUpdate) & 0x80))
		return true;
	field(kFirstUpdate) = 0;
	if (!_wheel.openRoom(_record, _resident, _player.currentScene, _player.beggarHint,
						 &field(kHiddenWords), kUpsideEnd - kHiddenWords))
		return false;
	if (_player.playerSex)
		field(kPronoun) = kFemalePronoun;
	return true;
}

bool RoomScript::updateUpside() {
	if (!initUpside())
		return false;
	if (!(field(kWarningPending) & 0x80)) {
		--field(kWarningPending);
		if (!say(kClockWarning))
			return false;
		if (_resident.appleRules)
			_sceneState.startRoomDelay(kWarningSeconds);
		else
			_sceneState.beginCurtainWait(kWarningSeconds);
		_waitingForClock = true;
		return true;
	}
	return finishUpsideTick();
}

bool RoomScript::finishUpsideTick() {
	byte *ram = _sceneState.workRam;
	if (ram[SceneState::kQueuedScene] == kFinalConfrontation)
		return true;
	if (_waitingForClock) {
		_waitingForClock = false;
		const byte hours = ram[SceneState::kHours];
		ram[SceneState::kMinutes] = !hours || (hours & 0x80) ? 1 : hours;
		ram[SceneState::kHours] = 0;
		ram[SceneState::kSeconds] = 60;
		if (!tellTime())
			return false;
	}
	if (!(field(kExitTicks) & 0x80)) {
		if (!(--field(kExitTicks) & 0x80))
			return true;
		if (_audio && !_audio->startResidentSong())
			return false;
		_message = kCrystalCard;
		return _video.beginCustomCard(*_overlay, kVictoryCard, true);
	}
	playPathSteps();
	byte &ticks = field(kThrowTicks);
	if (ticks & 0x80)
		return true;
	if (ticks >= 2) {
		if (ticks == 2)
			effect(kLaunch);
		--ticks;
	} else if (!(field(kThrowIdle) & 0x80)) {
		if (!_resident.appleRules)
			effect(kFlying);
	} else {
		ticks = field(kThrowIdle);
		if (_audio && !_resident.appleRules)
			_audio->stopSong();
		effect(field(kImpactSound));
		if (ram[SceneState::kActorModes + kNpcActor] & 0x80) {
			field(kExitTicks) = kExitDelay;
			effect(kDefeat);
		}
	}
	return true;
}

void RoomScript::playPathSteps() {
	const byte *ram = _sceneState.workRam;
	if (!(ram[SceneState::kActorModes + kNpcActor] & 0x80) && (ram[kJarethStep] & 3) == 3)
		effect(kEnemyStep);
	else if ((ram[SceneState::kPoseSteps + 1] & 3) == 3)
		effect(kPlayerStep);
}

bool RoomScript::throwPathItem(byte mode, byte sound) {
	if (!(field(kThrowIdle) & 0x80))
		return true;
	field(kThrowMode) = mode;
	field(kImpactSound) = sound;
	if (mode && !removeItem())
		return false;
	field(kThrowTicks) = kThrowDelay;
	return true;
}

bool RoomScript::upsideCommand(uint16 entry) {
	switch (entry) {
	case kGiveCup:
	case kGiveItem:
	case kHitJareth:
		if (field(kGapX) >= kReach || field(kGapY) >= kReach)
			return say(kTooFar);
		if (entry == kHitJareth)
			return say(kJarethReply);
		return removeItem() && say(entry == kGiveCup ? kCupReply : kRefuseItem);
	case kAskNerd:
	case kCallNerd:
	case kInsultNerd:
		if (field(kNerdGone) & 0x80)
			return say(kNoNerd);
		if (entry == kAskNerd)
			return say(_wheel.itemCount(kCrystalItem) & 0x80 ? kMissingCrystal : kHasCrystal);
		if (entry == kCallNerd)
			return say(kNerdReply);
		--field(kNerdGone);
		return say(kNerdInsult);
	case kThrowCrystal:
		return throwPathItem(kCrystal, kCrystalHit);
	case kThrowHead:
		return throwPathItem(kHead, kSoftHit);
	case kThrowPeach:
		return throwPathItem(kPeach, kSoftHit);
	case kThrowRock:
		return throwPathItem(kRock, kRockHit);
	case kCallElephant:
	case kPraiseElephant:
		if (!_player.elephantDrawn)
			return say(kAbsentElephant);
		return say(entry == kCallElephant ? kElephantReply : kPraiseReply);
	case kDrawElephant:
		if (!_player.elephantDrawn)
			return say(kNoElephant);
		_player.elephantDrawn = 0;
		effect(kDrawing);
		return say(kEraseElephant);
	case kDrawJareth:
		return (!_audio || _audio->startResidentSong()) && say(kMusicReply);
	case kTakeItem: {
		Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
		SceneState::ActorTile tile;
		if (!_sceneState.readActorTile(hook, tile))
			return false;
		return tile.terrain & 0x80 ? collectItem(0) : say(kNothingToTake);
	}
	case kTellTime:
		return tellTime();
	case kLoadGame:
	case kSaveGame:
		_slotAction = entry == kLoadGame ? kReadSlot : kWriteSlot;
		return true;
	default:
		return false;
	}
}

} // namespace Labyrinth
