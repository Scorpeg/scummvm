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

enum CorridorData {
	kRockReply = 0x8cd9,
	kFirstUpdate = 0x8cdc,
	kSleepDelay = 0x8cde,
	kFilmTicks = 0x8fcd,
	kPeachTicks = 0x90dc,
	kPronoun = 0x949d,
	kHiddenWords = 0x9891,
	kPause = 0x989c,
	kStun = 0x989e,
	kStagger = 0x989f,
	kGoblinKind = 0x98a0,
	kStunPhase = 0x98b3,
	kDoorTiles = 0x9b97,
	kFloorInk = 0x9be7,
	kExitClosed = 0x9be8,
	kRowsLeft = 0x9be9,
	kSilentCheck = 0x9bea,
	kFloorInit = 0x9beb,
	kWallInkPointer = 0x9c07,
	kDoorScreen = 0x9c7d,
	kDoorInk = 0x9c82,
	kElephantTiles = 0x9d8f,
	kElephantScreen = 0x9e43,
	kHelmet = 0x264,
	kGoblinHead = 0x266,
	kGoblinStep = 0x2a8,
	kHookTerrain = 0x344,
	kExitTile = 0x345,
	kExitScene = 0x346,
	kRequestedKind = 0x354,
	kHookCount = 0x355,
	kTrackingGap = 0x377,
	kHoldingCamera = 0x3a8
};

enum CorridorRule {
	kHitSound = 45,
	kReach = 21,
	kHelmetItem = 8,
	kShears = 21,
	kHelmetGoblin = 3,
	kExitDepth = 22,
	kDoorX = 160,
	kPassageLeft = 91,
	kPassageRight = 98,
	kBlockedDoor = 24,
	kBlockingX = 0x620,
	kWallMarker = 0x264,
	kFloorColor = 11,
	kNop = 0xea
};

enum CorridorCommand {
	kGiveCup = 0x8d12,
	kGiveOther = 0x8d1e,
	kGiveItem = 0x8d2a,
	kGivePeach = 0x8d39,
	kGivePopcorn = 0x8d53,
	kEatTicket = 0x8d76,
	kEatPopcorn = 0x8d80,
	kAskGoblin = 0x8d9a,
	kAskDoor = 0x8da9,
	kCallGoblin = 0x8db3,
	kCallJareth = 0x8dd6,
	kCallRocks = 0x8de9,
	kCallElephant = 0x8e04,
	kPraiseElephant = 0x8e21,
	kDrawElephant = 0x8e37,
	kDrawJareth = 0x8e52,
	kDrawDoor = 0x8e56,
	kDrawWall = 0x8e59,
	kDrawGoblin = 0x8e74,
	kCloseDoor = 0x8e91,
	kPraiseGoblin = 0x8ebf,
	kHitDoor = 0x8edf,
	kHitGoblin = 0x8ee9,
	kInsultGoblin = 0x8f0f,
	kOpenDoor = 0x8f30,
	kTake = 0x8f8e,
	kUseCamera = 0x8fce,
	kManicureDoor = 0x9016,
	kManicureWall = 0x9019,
	kManicureOther = 0x902f,
	kUseShears = 0x9039,
	kUseHelmet = 0x9043,
	kTime = 0x90d9,
	kEatPeach = 0x90dd,
	kUsePerfume = 0x90f0,
	kLoadGame = 0x90f3,
	kSaveGame = 0x90f6,
	kSpeakPassword = 0x9e8b
};

enum CorridorSpeech {
	kTooFar = 0x0da1,
	kBadPopcorn = 0x910e,
	kEmptyBox = 0x9149,
	kTastyTicket = 0x916a,
	kNothingToTake = 0x91a9,
	kAbsentGoblin = 0x91c4,
	kAlreadyOpen = 0x91ef,
	kAlreadyClosed = 0x9205,
	kDrewElephant = 0x921a,
	kAlreadyDrawn = 0x9231,
	kMustBeJoking = 0x9267,
	kCannotDraw = 0x927e,
	kJarethBargain = 0x9293,
	kJarethTaunt = 0x92c2,
	kHereRocks = 0x9310,
	kNameRocks = 0x9347,
	kNoThanks = 0x93aa,
	kNoEffect = 0x93d0,
	kElephantPleased = 0x9563,
	kNoElephant = 0x9591,
	kElephantAway = 0x95c6,
	kNoShears = 0x96e3,
	kHomeMovie = 0x9702,
	kShearsBroken = 0x972e,
	kDamaged = 0x976a,
	kHuh = 0x9782,
	kMommy = 0x978a,
	kSleepy = 0x979b,
	kApproaching = 0x97a6,
	kComing = 0x97b9,
	kThatsNice = 0x97dd,
	kEmptyGift = 0x97ff,
	kNotSaying = 0x981b,
	kLaugh = 0x982e,
	kHelmetStuck = 0x9863,
	kInTheWay = 0x987d,
	kNotClose = 0x9cd5,
	kRefuseHelp = 0x9eee,
	kSaveWord = 0x9f03,
	kReleased = 0x9f30
};

} // namespace

bool RoomScript::corridorTerrain(byte vector) {
	if (!_overlay)
		return false;
	byte *ram = _sceneState.workRam;
	const bool passage = vector == 1;
	bool initialize = field(kFloorInk) & 0x80;
	if (_resident.appleRules && !passage && field(kFloorInit) == kNop)
		initialize = vector > 1 && (byte(ram[SceneState::kSceneSetup] - 1) & 0x80);
	if (initialize) {
		field(kFloorInk) = kFloorColor;
		if (!_resident.appleRules)
			_video.paintRoomFloor(kFloorColor);
		if (!passage && !_resident.appleRules) {
			uint pos = field(kWallInkPointer) | (field(kWallInkPointer + 1) << 8);
			for (int row = 0; row < 10; ++row) {
				if (!_video.highlightRow(pos, ResidentVideo::kDoorWidth))
					return false;
				pos += kScreenColumns;
			}
			field(kWallInkPointer) = byte(pos);
			field(kWallInkPointer + 1) = pos >> 8;
			_video.highlightCell(kWallMarker);
		}
		if (!passage)
			field(kFloorInit) = field(kFloorInit + 1) = field(kFloorInit + 2) = kNop;
		ram[kExitScene] = kHedgeMazeSideA;
		ram[kExitTile] = passage ? 28 : 10;
		return true;
	}
	ram[kHookTerrain] = 0;
	const byte x = frontActorX();
	if (passage) {
		if ((ram[SceneState::kSceneSetup] & 0x80) || _player.actors[kPlayerActor].depth < kExitDepth || x < kPassageLeft || x >= kPassageRight)
			return true;
	} else {
		field(kSilentCheck) = 1;
		if (x < kDoorX)
			return true;
	}
	if (!(field(kExitClosed) & 0x80))
		ram[kHookTerrain] = 10;
	return true;
}

bool RoomScript::drawCorridorExit(bool elephant) {
	byte *ram = _sceneState.workRam;
	if (!(field(kExitClosed) & 0x80))
		return elephant || say(kAlreadyOpen, 6);
	if (!elephant) {
		field(kSilentCheck) = 0;
		if (_player.actors[kPlayerActor].depth < kExitDepth || frontActorX() < kDoorX)
			return say(kNotClose, 6);
		effect(1);
	}
	field(kExitClosed) = 0;
	field(kRowsLeft) = elephant ? 9 : 10;
	const uint dest = elephant ? kElephantScreen : kDoorScreen;
	const uint width = elephant ? ResidentVideo::kElephantWidth : ResidentVideo::kDoorWidth;
	uint source = elephant ? kElephantTiles : kDoorTiles;
	if (_resident.appleRules) {
		if (elephant)
			_video.drawAppleElephant(&field(source));
		else
			_video.drawAppleBlock(27, 6, width, field(kRowsLeft), 0, ResidentVideo::kAppleStone, &field(source));
		field(kRowsLeft) = 0;
	}
	while (field(kRowsLeft)) {
		const uint screen = field(dest) | (field(dest + 1) << 8);
		const uint ink = field(kDoorInk) | (field(kDoorInk + 1) << 8);
		const byte *tiles = &field(source);
		if (elephant ? !_video.drawElephantRow(screen, tiles) : !_video.drawDoorRow(screen, ink, tiles))
			return false;
		source += width;
		field(dest) = byte(screen + kScreenColumns);
		field(dest + 1) = (screen + kScreenColumns) >> 8;
		if (!elephant) {
			field(kDoorInk) = field(dest);
			if (field(dest) < byte(screen))
				++field(kDoorInk + 1);
		}
		--field(kRowsLeft);
	}
	if (elephant) {
		effect(26);
		ram[kExitScene] = kWiseMansGarden;
		ram[kExitTile] = 10;
	}
	return true;
}

bool RoomScript::corridorDoor(bool open) {
	const byte mode = _sceneState.workRam[SceneState::kSceneSetup];
	if (!(mode & 0x80))
		return open && mode != 1 ? drawCorridorExit(false) : say(kNoEffect);
	Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
	SceneState::ActorTile tile;
	if (!_sceneState.readActorTile(hook, tile))
		return false;
	if (tile.terrain != 2 && tile.terrain != 3)
		return say(kNoEffect);
	if (open == (tile.terrain == 3))
		return say(open ? kAlreadyOpen : kAlreadyClosed);
	if (open && tile.cell == kBlockedDoor) {
		if (_player.actors[kNpcActor].x() == kBlockingX && _player.actors[kNpcActor].depth >= kExitDepth)
			return say(kInTheWay);
		_player.currentScene = kAlphAndRalph;
	}
	_sceneState.changeSceneTile(tile.cell, _sceneState.sceneMap[(open ? kOpeningTiles : kClosingTiles) + tile.tile]);
	if (open)
		_player.currentScene = kStoneCorridor;
	effect(open ? 1 : 2);
	return true;
}

bool RoomScript::takeCorridorItem() {
	Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
	SceneState::ActorTile tile;
	if (!_sceneState.readActorTile(hook, tile))
		return false;
	if (tile.terrain & 0x80)
		return collectItem(0);
	byte &head = _sceneState.workRam[kGoblinHead];
	if (npcDistance() >= actorSpeechRange() || field(kGoblinKind) != kHelmetGoblin || !(field(kStun) & 0x80) || (head & 0x80) ||
		(_resident.appleRules && _sceneState.workRam[SceneState::kPoseRamp + kNpcActor] != 7) || !(_wheel.itemCount(kHelmetItem) & 0x80))
		return say(kNothingToTake);
	head = _wheel.itemCount(kHelmetItem);
	if (!grantItem(kHelmetItem))
		return false;
	_player.lowerScore();
	return true;
}

bool RoomScript::updateCorridor() {
	byte *ram = _sceneState.workRam;
	if (field(kFirstUpdate) & 0x80) {
		field(kFirstUpdate) = 0;
		_video.restoreWheelColors();
		if (!_wheel.openRoom(_record, _resident, kStoneCorridor, _player.beggarHint, &field(kHiddenWords), kPause - kHiddenWords))
			return false;
		ram[kRequestedKind] = kHelmetGoblin;
		moveGoblin();
		ram[kHookCount] = 2;
		if (_player.playerSex)
			field(kPronoun) = kFemalePronoun;
		ram[kTrackingGap + 1] = 5;
		ram[kTrackingGap] = 15;
	}
	if (ram[SceneState::kDepthMotion] & 0x80) {
		byte sound = ram[SceneState::kPoseSteps + 1] == 3 ? 24 : 0;
		const byte cell = ram[SceneState::kPlayerCell];
		if (!(ram[SceneState::kActorModes + 2] & 0x80) && (field(kStunPhase) & 0x80) &&
				cell >= 16 && cell < 31 && (ram[kGoblinStep] == 3 || ram[kGoblinStep] == 7))
			sound = 7;
		if (sound)
			effect(sound);
	}
	if (!(field(kPeachTicks) & 0x80)) {
		const byte previous = field(kPeachTicks)--;
		if (previous == 17 || previous == 14)
			effect(previous == 17 ? kHitSound : 16);
		if (!previous)
			return showCard(kPeachCard);
	}
	return finishCorridorTick();
}

bool RoomScript::finishCorridorTick() {
	if (!(field(kFilmTicks) & 0x80)) {
		const byte previous = field(kFilmTicks)--;
		if (!previous) {
			--_sceneState.workRam[kHoldingCamera];
			if (!say(kHomeMovie))
				return false;
		} else if (previous == 16) {
			effect(31);
		}
	}
	if (!(field(kSleepDelay) & 0x80)) {
		if (field(kSleepDelay) == 5) {
			if (!say(kSleepy))
				return false;
			effect(kHitSound);
		}
		if (--field(kSleepDelay) & 0x80)
			field(kStun) = 0xff;
	}
	moveGoblin();
	const byte phase = _sceneState.workRam[SceneState::kDepthMotion];
	if (phase < 2)
		effect(1);
	else if (phase == 2 || phase == 8)
		effect(phase == 2 ? 13 : 14);
	return true;
}

bool RoomScript::corridorCommand(uint16 entry) {
	byte *ram = _sceneState.workRam;
	const byte mode = ram[SceneState::kSceneSetup];
	if (entry == kAskDoor || entry == kDrawDoor || entry == kHitDoor || entry == kManicureDoor) {
		Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
		const ResidentVideo::GuardResult guard = _video.checkTerrain(hook);
		if (guard != ResidentVideo::kAllowed)
			return guard == ResidentVideo::kRefused;
	}
	switch (entry) {
	case kCallGoblin:
	case kDrawGoblin:
	case kPraiseGoblin:
		if (!(mode & 0x80))
			return say(kAbsentGoblin);
		if (!(field(kStunPhase) & 0x80))
			return say(kNoEffect);
		if (entry == kPraiseGoblin) {
			if (!say(kAbsentGoblin))
				return false;
			_player.raiseScore();
			return true;
		}
		field(kPause) = 0;
		if (entry == kDrawGoblin)
			return say(kApproaching);
		if (!say(kComing))
			return false;
		ram[kTrackingGap] = 10;
		return true;
	case kHitGoblin:
	case kInsultGoblin:
	case kAskGoblin: {
		if (!(field(kStunPhase) & 0x80))
			return say(kNoEffect);
		const byte range = entry == kHitGoblin ? byte(kReach) : actorSpeechRange();
		if (!withinRange(range))
			return sayOutOfRange(range);
		if (entry == kAskGoblin)
			return say(kNotSaying, npcDistance());
		field(kStagger) = 3;
		if (entry == kHitGoblin) {
			field(kStun) = 30;
			field(kPause) = 0;
			const byte margin = _audio ? _audio->playSpeechEffect(kHitSound) : byte(kHitSound);
			if (!say(kMommy, margin))
				return false;
		} else {
			effect(16);
			field(kPause) = 6;
			if (!say(kHuh))
				return false;
		}
		_player.lowerScore();
		return true;
	}
	case kGiveCup:
	case kGiveOther:
	case kGiveItem:
	case kGivePeach:
	case kGivePopcorn:
		if (!withinRange(kReach))
			return say(kTooFar);
		if (entry == kGiveCup)
			return say(kNoThanks);
		if (entry == kGiveOther)
			return say(kNoThanks, npcDistance());
		if (entry == kGiveItem)
			return say(kLaugh, npcDistance()) && removeItem();
		if (entry == kGivePeach) {
			field(kSleepDelay) = field(kPause) = _resident.appleRules ? 10 : 20;
			if (!say(kThatsNice, field(kPause)) || !removeItem())
				return false;
			_player.raiseScore();
			return true;
		}
		if (_player.popcornEaten & 0x80)
			return say(kEmptyGift, _player.popcornEaten);
		_player.raiseScore();
		field(kPause) = 40;
		if (!removeItem())
			return false;
		return say(kThatsNice, _wheel.itemCount(_wheel.inventorySlot()));
	case kEatTicket:
		return removeItem() && say(kTastyTicket);
	case kEatPopcorn:
		if (_player.popcornEaten & 0x80)
			return say(kEmptyBox, 2);
		_player.popcornEaten = 0xff;
		return say(kBadPopcorn, 2);
	case kAskDoor:
	case kHitDoor:
		return say(kNoEffect);
	case kCallJareth:
		return say(mode & 0x80 ? kJarethTaunt : kJarethBargain);
	case kCallRocks: {
		const byte previous = field(kRockReply);
		field(kRockReply) ^= 1;
		return say(previous ? kNameRocks : kHereRocks);
	}
	case kCallElephant:
		if (!_player.elephantDrawn)
			return say(kNoElephant);
		return mode == 1 ? drawCorridorExit(true) : say(kElephantAway);
	case kPraiseElephant:
		_player.raiseScore();
		return say(_player.elephantDrawn ? kElephantPleased : kNoElephant);
	case kDrawElephant:
		if (_player.elephantDrawn)
			return say(kAlreadyDrawn);
		_player.elephantDrawn = 1;
		effect(26);
		return say(kDrewElephant);
	case kDrawJareth:
		return !_audio || _audio->startResidentSong();
	case kDrawDoor:
	case kDrawWall: {
		const byte previous = _player.wallDrawing;
		_player.wallDrawing = previous ^ 1;
		return say(previous ? kCannotDraw : kMustBeJoking);
	}
	case kOpenDoor:
	case kCloseDoor:
		return corridorDoor(entry == kOpenDoor);
	case kTake:
		return takeCorridorItem();
	case kUseCamera:
		_player.camcorderState = 0;
		ram[kHoldingCamera] = 0;
		field(kFilmTicks) = 18;
		return true;
	case kManicureDoor:
	case kManicureWall:
	case kManicureOther:
	case kUseShears:
		if (_wheel.itemCount(kShears) & 0x80)
			return say(kNoShears);
		if (_player.damagedShears & 0x80)
			return say(kDamaged);
		effect(11);
		if (entry == kManicureOther || entry == kUseShears)
			return say(kNoEffect);
		_player.damagedShears = 0xff;
		effect(41);
		return say(kShearsBroken, 2);
	case kUseHelmet:
		if (!(ram[kHelmet] & 0x80))
			return say(kHelmetStuck);
		ram[kHelmet] = 0;
		effect(9);
		return true;
	case kTime:
		return tellTime();
	case kEatPeach:
		ram[SceneState::kPoseRamp] = 0;
		field(kPeachTicks) = 18;
		return removeItem();
	case kUsePerfume:
		return applyPerfume();
	case kLoadGame:
	case kSaveGame:
		_slotAction = entry == kLoadGame ? kReadSlot : kWriteSlot;
		return true;
	case kSpeakPassword:
		return speakPassword(kRefuseHelp, kSaveWord, kReleased);
	default:
		return false;
	}
}

} // namespace Labyrinth
