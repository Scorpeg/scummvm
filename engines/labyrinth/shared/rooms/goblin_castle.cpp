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

enum CastleCommand {
	kEatTicket = 0x8e30, kEatPopcorn = 0x8e3a, kAskDoor = 0x8e54, kPraiseDoor = 0x8e5d,
	kInsultDoor = 0x8e6a, kCallJareth = 0x8e77, kCallRocks = 0x8e8a, kHitDoor = 0x8ec0,
	kInsertKey = 0x8ec9, kUseArm = 0x8f0e, kTakeItem = 0x8f3e, kUseCamcorder = 0x8fa5,
	kUseShears = 0x8fdc, kCallLudo = 0x8ff0, kAskLudo = 0x9028, kHitLudo = 0x9046,
	kInsultLudo = 0x904c, kAskNerd = 0x9090, kCallNerd = 0x90a7, kThrowBall = 0x90b6,
	kThrowHead = 0x90be, kThrowHelmet = 0x90c4, kThrowPeach = 0x90d6, kThrowRock = 0x90e1,
	kUseHelmet = 0x9138, kUsePlank = 0x91cf, kTellTime = 0x91d8, kEatPeach = 0x91dc,
	kApplyPerfume = 0x91ef, kUseRuleBook = 0x91f5, kLoadGame = 0x91f8, kSaveGame = 0x91fb,
	kSpeakPassword = 0x9eee
};

enum CastleData {
	kSpeechTicks = 0x8d25, kFirstUpdate = 0x8d27, kLeaveTicks = 0x8d28, kLudoAway = 0x8d29,
	kRockState = 0x8d2a, kRockTicks = 0x8d2b, kLudoCall = 0x8d2c, kArrivalTicks = 0x8d2d,
	kThrowTicks = 0x8d2e, kHitsLeft = 0x8d2f, kImpactSound = 0x8d30, kQuietTicks = 0x8d32,
	kNormalDamage = 0x8d33, kFilmTicks = 0x8fa4, kPeachTicks = 0x91db, kPronoun = 0x940e,
	kHiddenWords = 0x9811, kPitInk = 0x98c2, kNerdTicks = 0x98c3, kNextLine = 0x98c4,
	kLastLine = 0x98c5, kLineHigh = 0x9955, kLineLow = 0x996b, kPatrolHeading = 0x9cbc,
	kEndX = 0x9cbd, kRoute = 0x9cbe, kLampInks = 0x9cc0, kLampCells = 0x9cc2, kLeftBound = 0x9ebf,
	kRightBound = 0x9ec0, kFarBound = 0x9ec1, kNearBound = 0x9ec2, kMiddleStrength = 0x9ec3,
	kGuardsLeft = 0x9ec4, kRespawnTicks = 0x9ec5, kLampColumns = 0x9ec6, kDoorClosed = 0x9ec8,
	kStartColumns = 0x9ec9, kEndColumns = 0x9ecf, kRouteDepths = 0x9ed5, kHeadings = 0x9edb,
	kDefeated = 0x9ee1, kTargetColumns = 0x9ee7
};

enum CastleFields {
	kPreviousGuardX = 0x22a, kScaleModes = 0x260, kHelmet = 0x264, kMiddleStep = 0x2a0,
	kOuterStep = 0x2a8, kMiddleSpeed = 0x336, kOuterSpeed = 0x337, kMiddleHeading = 0x33a,
	kOuterHeading = 0x33b, kHookTerrain = 0x344, kExitEntry = 0x345, kExitScene = 0x346,
	kTerrainHooks = 0x355, kGapThreshold = 0x377, kDepthThreshold = 0x378, kItemThrow = 0x38b,
	kItemShape = 0x391, kFaceItem = 0x3a8, kGateDepths = 0x6b7, kItemInk = 0x87f,
	kLeftLamp = 371, kRightLamp = 386, kGateCell = 537
};

enum CastleSpeech {
	kTastyPopcorn = 0x9213, kEmptyBox = 0x9233, kTastyTicket = 0x9254, kNothing = 0x9277,
	kLudoAbsent = 0x9291, kJarethBargain = 0x92bb, kJarethTaunt = 0x92ea, kLineBusy = 0x9308,
	kYellLouder = 0x931d, kNoEffect = 0x93a6, kWatchingMovie = 0x940a, kConcentrating = 0x9429,
	kUnmoved = 0x9464, kDontKnock = 0x9479, kHomeMovie = 0x94f7, kAlreadyBroken = 0x955f,
	kHelmetStuck = 0x9577, kNoDoor = 0x9591, kComing = 0x95a8, kConfused = 0x95b8,
	kLudoTooFar = 0x95cf, kLudoLeaves = 0x95e5, kAlreadyHere = 0x95fc, kFriend = 0x9634,
	kOdor = 0x9641, kRacket = 0x9672, kFilmRocks = 0x96c4, kScared = 0x96f2,
	kImpossible = 0x9712, kRocksTooFar = 0x9721, kFull = 0x973a, kStillHere = 0x975a,
	kUnstuck = 0x9784, kGetRocks = 0x9798, kShortArm = 0x97ad, kTakeRocks = 0x97d1,
	kRockLimit = 0x97eb, kNerdExit = 0x9c94, kRefuseHelp = 0x9f51, kSaveWord = 0x9f66,
	kReleased = 0x9f93
};

enum CastleRules {
	kMiddle = 1, kOuter = 2, kEast = 2, kTurn = 4, kLastRoute = 5, kWestEdge = 68,
	kEastEdge = 190, kLampDepth = 82, kLampReach = 6, kFirstInk = 8, kInkLimit = 15,
	kAppleLatchDepth = 16, kAppleLatchLeft = 128, kAppleLatchRight = 160,
	kDoorLeft = 122, kLatchLeft = 140, kLatchRight = 157, kDoorDepth = 18, kGateWidth = 4,
	kOpenTile = 3, kRockLeft = 68, kRockRight = 93, kRockDepth = 10, kRockStart = 52,
	kRockStop = 80, kRockItem = 19, kFloorColor = 11, kVillageEntry = 8, kExitTerrain = 4,
	kExitDepth = 24, kLineTicks = 30, kLineCount = 22, kActionTicks = 18, kLudoTicks = 20,
	kRockShape = 1, kHeadShape = 5, kHelmetShape = 6, kPeachInk = 7, kRockInk = 9
};

enum CastleSounds {
	kOpening = 1, kUnlock = 3, kFootfall = 7, kClang = 9, kSnip = 11, kFall = 13,
	kLanding = 14, kThud = 16, kRelease = 18, kRockSound = 20, kCrystal = 21,
	kWindup = 23, kStep = 24, kLudoStep = 25, kCall = 29, kFilmSound = 31,
	kLampSound = 43, kHit = 45, kRoll = 48, kPlankEffect = 49
};

} // namespace

bool RoomScript::castleReply(uint16 text, byte ticks) {
	field(kSpeechTicks) = ticks;
	return say(text, ticks ? 0 : 5);
}

bool RoomScript::castleTerrain(byte) {
	byte *ram = _sceneState.workRam;
	if (field(kPitInk) & 0x80) {
		ram[SceneState::kShapeDirty] = field(kPitInk);
		ram[kScaleModes] = 1;
		_sceneState.sceneMap[kNarrowActors] = ram[SceneState::kActorWidthMode] = ram[kHookTerrain] = 0;
		field(kPitInk) = kFloorColor;
		if (_resident.appleRules) {
			memset(_video.appleClip, 0, sizeof(_video.appleClip));
		} else {
			_video.paintRoomFloor(kFloorColor);
			memset(ram + SceneState::kClipDepth, 0, 36);
		}
		ram[kExitScene] = kGoblinVillage;
		ram[kExitEntry] = kVillageEntry;
		return true;
	}
	if (field(kNerdTicks) & 0x80)
		return true;
	if (!--field(kNerdTicks)) {
		byte line = field(kNextLine)++;
		if (line >= 2)
			field(kLastLine) = line;
		if (line >= kLineCount)
			line = field(kNextLine) = 0;
		field(kNerdTicks) = kLineTicks;
		if (!say((field(kLineHigh + line) << 8) | field(kLineLow + line), 0))
			return false;
	}
	if (!(field(kLastLine) & 0x80) && _player.actors[kPlayerActor].depth >= kExitDepth) {
		ram[kHookTerrain] = kExitTerrain;
		field(kNerdTicks) = 0xff;
		return castleReply(kNerdExit);
	}
	return true;
}

void RoomScript::setGuardRoute(byte route) {
	byte *ram = _sceneState.workRam;
	field(kRoute) = route;
	ram[kPreviousGuardX] = field(kStartColumns + route);
	_player.actors[kOuter].depth = field(kRouteDepths + route);
	ram[kOuterHeading] = field(kHeadings + route);
	field(kEndX) = field(kEndColumns + route);
}

bool RoomScript::initCastle() {
	byte *ram = _sceneState.workRam;
	field(kFirstUpdate) = 0;
	_video.restoreWheelColors();
	if (!_wheel.openRoom(_record, _resident, _player.currentScene, _player.beggarHint,
						 &field(kHiddenWords), kPitInk - kHiddenWords))
		return false;
	field(kPatrolHeading) = ram[kMiddleHeading] = kEast;
	ram[kHelmet + kMiddle] = 1;
	ram[SceneState::kActorInks + kMiddle] = ram[SceneState::kActorInks + kOuter] = 7;
	ram[kMiddleSpeed] = 16;
	ram[kHelmet + kOuter] = 0xff;
	ram[kOuterSpeed] = 8;
	setGuardRoute(1);
	ram[kTerrainHooks] = 1;
	if (_player.playerSex)
		field(kPronoun) = kFemalePronoun;
	ram[kDepthThreshold] = 5;
	ram[kGapThreshold] = 10;
	return true;
}

void RoomScript::reversePatrol() {
	field(kPatrolHeading) ^= kTurn;
	_sceneState.workRam[kMiddleHeading] = field(kPatrolHeading);
}

void RoomScript::moveCastleGuards() {
	byte *ram = _sceneState.workRam;
	const byte middle = _player.actors[kMiddle].xLow;
	if (!(field(kDefeated) & 0x80) && (ram[kMiddleHeading] == kEast ? middle >= kEastEdge : middle < kWestEdge))
		reversePatrol();
	if (!field(kGuardsLeft))
		return;
	const bool respawn = !(field(kRespawnTicks) & 0x80) && (--field(kRespawnTicks) & 0x80);
	const byte outer = _player.actors[kOuter].xLow;
	if (!respawn && (ram[kOuterHeading] == kEast ? outer < field(kEndX) : outer >= field(kEndX)))
		return;
	byte route = field(kRoute);
	do {
		if (++route > kLastRoute)
			route = 1;
	} while (field(kDefeated + route) & 0x80);
	if (ram[SceneState::kActorModes + kOuter] & 0x80)
		ram[SceneState::kActorModes + kOuter] = 0;
	setGuardRoute(route);
}

void RoomScript::hitCastleTarget() {
	byte *ram = _sceneState.workRam;
	const ActorPosition &item = _player.actors[kItemActor];
	const byte x = item.xLow;
	const byte depth = item.depth;
	const byte radius = _resident.appleRules ? 8 : 5;
	field(kLeftBound) = x - radius;
	field(kRightBound) = x + radius;
	field(kNearBound) = depth - 30;
	field(kFarBound) = depth - 10 + (depth >= 20);
	const byte route = field(kRoute);
	const bool checkOuter = (ram[SceneState::kActorModes + kOuter] & 0x80) ||
		x == field(kTargetColumns + route) || (route == kLastRoute && x == field(kTargetColumns + route + 1));
	for (int actor = checkOuter ? kOuter : kMiddle; actor >= kMiddle; --actor) {
		const ActorPosition &guard = _player.actors[actor];
		if (guard.xLow < field(kLeftBound) || guard.xLow >= field(kRightBound) ||
			guard.depth < field(kNearBound) || guard.depth >= field(kFarBound))
			continue;
		field(kImpactSound) = kClang;
		--field(kHitsLeft);
		if (actor == kOuter) {
			ram[SceneState::kDepthMotion + kOuter] = 0;
			field(kRespawnTicks) = 10;
			field(kDefeated + route) = 0xff;
			--field(kGuardsLeft);
		} else {
			if (!field(kNormalDamage)) {
				field(kMiddleStrength) = 0;
				field(kHitsLeft) = field(kGuardsLeft);
			} else if (--field(kMiddleStrength)) {
				reversePatrol();
				return;
			}
			ram[SceneState::kDepthMotion + kMiddle] = 0;
			field(kDefeated) = 0xff;
		}
		return;
	}
	const byte delta = kLampDepth - depth;
	if ((delta & 0x80 ? byte(-delta) : delta) >= kLampReach)
		return;
	for (int lamp = 1; lamp >= 0; --lamp) {
		if (field(kLampColumns + lamp) != x)
			continue;
		byte &ink = field(kLampInks + lamp);
		if (_resident.appleRules) {
			ink = 9;
			_video.drawAppleBlock(field(kLampCells + lamp), 8, 1, 1, 15, 0);
		} else {
			if (++ink == kInkLimit)
				ink = kFirstInk;
			_video.cellColors[lamp ? kRightLamp : kLeftLamp] = ink;
		}
		field(kImpactSound) = kLampSound;
		reversePatrol();
		return;
	}
}

void RoomScript::rollCastleRocks() {
	ActorPosition &rock = _player.actors[kItemActor];
	if (rock.xLow < kRockStop) {
		rock.xLow += 2;
		byte &mode = _sceneState.workRam[SceneState::kActorModes + kItemActor];
		if (++mode >= 5)
			mode = 2;
	} else {
		field(kRockState) = 0;
		if (_audio && !_resident.appleRules)
			_audio->stopSong();
	}
}

bool RoomScript::advanceCastleLudo() {
	if (field(kLudoAway) & 0x80) {
		if (field(kLudoCall) != 1)
			return true;
		if ((field(kArrivalTicks) & 3) == 3)
			effect(kLudoStep);
		if (!(--field(kArrivalTicks) & 0x80))
			return true;
		field(kLudoAway) = field(kLudoCall) = 0;
		return castleReply(kScared, kActionTicks);
	}
	if (!(field(kLeaveTicks) & 0x80) && !--field(kLeaveTicks)) {
		field(kLudoCall) = 2;
		field(kLudoAway) = 0xff;
		return castleReply(kLudoLeaves, 4);
	}
	if (field(kRockTicks) & 0x80) {
		if (field(kSpeechTicks) && !--field(kSpeechTicks))
			_video.clearSpeechRows();
		return true;
	}
	if (field(kRockTicks) == 15)
		effect(kCall);
	if (--field(kRockTicks) != 4)
		return true;
	field(kRockState) = 1;
	_sceneState.workRam[SceneState::kActorModes + kItemActor] = 2;
	ActorPosition &rock = _player.actors[kItemActor];
	rock.depth = 5;
	rock.xLow = kRockStart;
	rock.depthHigh = rock.xHigh = 0;
	if (!castleReply(kRacket))
		return false;
	effect(kRoll);
	return true;
}

void RoomScript::playCastleSteps() {
	const byte *ram = _sceneState.workRam;
	if (!(ram[SceneState::kDepthMotion] & ram[SceneState::kDepthMotion + kMiddle] &
			ram[SceneState::kDepthMotion + kOuter] & field(kRockTicks) & field(kThrowTicks) & field(kQuietTicks) & 0x80))
		return;
	byte sound = ram[SceneState::kPoseSteps + 1] == 3 ? kStep : 0;
	for (uint actor = kMiddle; actor <= kOuter; ++actor) {
		const byte step = ram[actor == kMiddle ? kMiddleStep : kOuterStep];
		if (!(ram[SceneState::kActorModes + actor] & 0x80) && (step == 3 || step == 7))
			sound = kFootfall;
	}
	if (sound)
		effect(sound);
}

bool RoomScript::updateCastle() {
	if ((field(kFirstUpdate) & 0x80) && !initCastle())
		return false;
	playCastleSteps();
	if (!(field(kPeachTicks) & 0x80)) {
		const byte previous = field(kPeachTicks)--;
		if (previous == 17 || previous == 14)
			effect(previous == 17 ? kHit : kThud);
		if (!previous)
			return showCard(kPeachCard);
	}
	return finishCastleTick();
}

bool RoomScript::finishCastleFilm() {
	const byte previous = field(kFilmTicks)--;
	if (!previous) {
		--_sceneState.workRam[kFaceItem];
		_player.camcorderState = field(kRockState) == 0;
		return castleReply(_player.camcorderState ? kFilmRocks : kHomeMovie);
	}
	if (previous == 16)
		effect(kFilmSound);
	return true;
}

bool RoomScript::finishCastleTick() {
	byte *ram = _sceneState.workRam;
	if (!(field(kFilmTicks) & 0x80) && !finishCastleFilm())
		return false;
	moveCastleGuards();
	if (!(ram[SceneState::kSceneSetup] & 0x80))
		return true;
	const byte fall = ram[SceneState::kDepthMotion];
	if (fall < 2)
		effect(kOpening);
	else if (fall == 2 || fall == 8)
		effect(fall == 2 ? kFall : kLanding);
	if (!(field(kQuietTicks) & 0x80))
		--field(kQuietTicks);
	const byte phase = field(kThrowTicks);
	if (!(phase & 0x80)) {
		if (phase >= 2) {
			if (phase == 2)
				effect(kWindup);
			--field(kThrowTicks);
		}
		if (!ram[SceneState::kItemSettled] && phase == 1) {
			if (!_resident.appleRules)
				effect(kRelease);
			--field(kThrowTicks);
		} else if (ram[SceneState::kItemSettled] == 1) {
			if (_audio && !_resident.appleRules)
				_audio->stopSong();
			hitCastleTarget();
			effect(field(kNormalDamage) ? field(kImpactSound) : byte(kCrystal));
			field(kQuietTicks) = 7;
			field(kThrowTicks) = field(kNormalDamage) = 0xff;
		}
	}
	if (field(kRockState) == 1)
		rollCastleRocks();
	return !(_player.bogNpcState & 0x80) || advanceCastleLudo();
}

bool RoomScript::nearCastleDoor() const {
	const ActorPosition &player = _player.actors[kPlayerActor];
	return player.depth >= kDoorDepth && player.xLow >= kDoorLeft && player.xLow < kLatchLeft;
}

bool RoomScript::nearCastleLatch() const {
	const ActorPosition &player = _player.actors[kPlayerActor];
	if (_resident.appleRules)
		return player.depth >= kAppleLatchDepth && player.xLow >= kAppleLatchLeft && player.xLow < kAppleLatchRight;
	return player.depth >= kDoorDepth && player.xLow >= kLatchLeft && player.xLow < kLatchRight;
}

bool RoomScript::takeCastleRocks() {
	if (nearCastleLatch())
		return castleReply(kShortArm);
	if (field(kRockState) & 0x80)
		return castleReply(kNothing);
	const ActorPosition &player = _player.actors[kPlayerActor];
	if (player.xLow < kRockLeft || player.xLow >= kRockRight || player.depth >= kRockDepth)
		return castleReply(kRocksTooFar);
	if (_audio && !_resident.appleRules)
		_audio->stopSong();
	field(kRockState) = _sceneState.workRam[SceneState::kActorModes + kItemActor] = 0xff;
	const byte count = _wheel.itemCount(kRockItem);
	if (!_wheel.addItems(_resident, kRockItem, 3))
		return false;
	_message = kRockCard;
	return _video.beginCustomCard(*_overlay, !(count & 0x80) && count >= 6 ? kRockLimit : kTakeRocks, false);
}

bool RoomScript::throwCastleItem(uint16 entry) {
	byte *ram = _sceneState.workRam;
	byte shape = 0;
	byte sound = 0;
	switch (entry) {
	case kThrowBall:
		field(kNormalDamage) = 0;
		break;
	case kThrowHead:
		shape = kHeadShape;
		sound = kThud;
		break;
	case kThrowHelmet:
		shape = kHelmetShape;
		sound = kFootfall;
		break;
	case kThrowPeach:
	case kThrowRock:
		if (!_resident.appleRules)
			_video.videoRam[kItemInk] = entry == kThrowRock ? kRockInk : kPeachInk;
		shape = kRockShape;
		sound = entry == kThrowRock ? kRockSound : kThud;
		break;
	default:
		return false;
	}
	if (!(ram[SceneState::kSceneSetup] & 0x80))
		return castleReply(kImpossible);
	if (!(field(kThrowTicks) & 0x80))
		return true;
	if (!(field(kRockState) & 0x80))
		return castleReply(kGetRocks);
	ram[kItemShape] = shape;
	field(kImpactSound) = sound;
	if (entry == kThrowHelmet && !(ram[kHelmet] & 0x80)) {
		ram[kHelmet] = 0xff;
		++ram[SceneState::kSpriteRequest];
		if (!castleReply(kUnstuck))
			return false;
	}
	ram[SceneState::kItemSettled] = 0xff;
	if (!removeItem())
		return false;
	field(kThrowTicks) = 4;
	ram[kItemThrow] = 0;
	return true;
}

bool RoomScript::castleCommand(uint16 entry) {
	byte *ram = _sceneState.workRam;
	const bool surface = ram[SceneState::kSceneSetup] & 0x80;
	switch (entry) {
	case kEatTicket:
		return removeItem() && castleReply(kTastyTicket);
	case kEatPopcorn:
		if (_player.popcornEaten & 0x80)
			return say(kEmptyBox, 2);
		_player.popcornEaten = 0xff;
		return say(kTastyPopcorn, 2);
	case kCallJareth:
		return castleReply(surface ? kJarethTaunt : kJarethBargain);
	case kAskDoor:
	case kPraiseDoor:
	case kInsultDoor:
	case kHitDoor:
	case kInsertKey:
		if (!surface)
			return castleReply(kNoEffect);
		if (!nearCastleDoor())
			return castleReply(entry == kInsertKey ? kNoEffect : kNoDoor);
		if (entry == kAskDoor)
			return castleReply(kNoEffect);
		if (entry == kPraiseDoor || entry == kInsultDoor)
			return castleReply(entry == kPraiseDoor ? kUnmoved : kDontKnock);
		break;
	case kUseArm:
		if (!(field(kDoorClosed) & 0x80) || !nearCastleLatch())
			return castleReply(kNoEffect);
		if (field(kHitsLeft))
			break;
		if (_resident.appleRules) {
			_video.drawAppleBlock(18, 12, kGateWidth, kGateWidth, 0, ResidentVideo::kAppleStone);
		} else {
			for (uint row = 0; row < kGateWidth; ++row) {
				const uint cell = kGateCell + row * kScreenColumns;
				memset(_video.screen + cell, kOpenTile, kGateWidth);
				memset(_video.cellColors + cell, 0, kGateWidth);
			}
		}
		_sceneState.blockData[kGateDepths] = _sceneState.blockData[kGateDepths + 1] = 0;
		field(kDoorClosed) = 0;
		effect(kUnlock);
		return true;
	case kTakeItem:
		return takeCastleRocks();
	case kCallRocks: {
		if (!(field(kRockTicks) & 0x80))
			return true;
		if (field(kLudoAway) & 0x80)
			return castleReply(kYellLouder);
		if (!(field(kRockState) & 0x80))
			return castleReply(kStillHere);
		const byte count = _wheel.itemCount(kRockItem);
		if (!(count & 0x80) && count >= kMaxItemCount)
			return castleReply(kFull);
		field(kRockTicks) = kActionTicks;
		return true;
	}
	case kCallLudo:
		if (!surface)
			return castleReply(kNoEffect);
		if (!(_player.bogNpcState & 0x80))
			return castleReply(kLineBusy);
		if (!field(kLudoCall))
			return castleReply(kAlreadyHere);
		if (_player.avatarInkOverride)
			return castleReply(kOdor);
		field(kArrivalTicks) = kLudoTicks;
		field(kLudoCall) = 1;
		return castleReply(kComing);
	case kAskLudo:
	case kHitLudo:
	case kInsultLudo:
		if (!surface || field(kLudoAway))
			return castleReply(_player.bogNpcState ? kLudoAbsent : kLineBusy);
		if (entry == kHitLudo)
			return castleReply(kLudoTooFar);
		return entry == kAskLudo ? castleReply(kFriend, 6) : castleReply(kConfused, 12);
	case kAskNerd:
	case kCallNerd:
		if (surface)
			return castleReply(entry == kAskNerd ? kConcentrating : kWatchingMovie);
		if (field(kNerdTicks) & 0x80)
			field(kNerdTicks) = 1;
		return true;
	case kThrowBall:
	case kThrowHead:
	case kThrowHelmet:
	case kThrowPeach:
	case kThrowRock:
		return throwCastleItem(entry);
	case kUseCamcorder:
		ram[kFaceItem] = 0;
		field(kFilmTicks) = kActionTicks;
		return true;
	case kUseShears:
		if (_player.damagedShears & 0x80)
			return castleReply(kAlreadyBroken);
		effect(kSnip);
		return castleReply(kNoEffect);
	case kUseHelmet:
		if (!(ram[kHelmet] & 0x80))
			return castleReply(kHelmetStuck);
		ram[kHelmet] = 0;
		effect(kClang);
		return true;
	case kUsePlank:
		if (_audio)
			_audio->playPitchedEffect(7, kPlankEffect, 0);
		return true;
	case kTellTime:
		return tellTime();
	case kEatPeach:
		ram[SceneState::kPoseRamp] = 0;
		field(kPeachTicks) = kActionTicks;
		return removeItem();
	case kApplyPerfume:
		if (!applyPerfume())
			return false;
		if (!field(kLudoAway) && _player.avatarInkOverride)
			field(kLeaveTicks) = kLudoTicks;
		return true;
	case kUseRuleBook:
		if (surface)
			_message = kPenaltyCard;
		return _video.loseTenMinutes();
	case kLoadGame:
	case kSaveGame:
		_slotAction = entry == kLoadGame ? kReadSlot : kWriteSlot;
		return true;
	case kSpeakPassword:
		return speakPassword(kRefuseHelp, kSaveWord, kReleased);
	default:
		return false;
	}
	field(kRockState) = field(kLudoAway) = 0xff;
	ram[SceneState::kDepthMotion] = 0;
	effect(kClang);
	return true;
}

} // namespace Labyrinth
