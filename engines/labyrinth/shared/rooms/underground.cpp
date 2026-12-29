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

enum UndergroundCommand {
	kDropLog = 0x8e8c, kGiveCup = 0x8eb3, kOfferOther = 0x8ebf, kGiveItem = 0x8ecd,
	kEatTicket = 0x8ede, kEatPopcorn = 0x8eea, kAskDoor = 0x8f04, kCallJareth = 0x8f10,
	kCallLudo = 0x8f23, kCallRocks = 0x8f36, kCallElephant = 0x8f4e, kPraiseDoor = 0x8f61,
	kPraiseElephant = 0x8f6b, kDrawElephant = 0x8f7e, kDrawJareth = 0x8f99,
	kDrawDoor = 0x8f9d, kDrawOther = 0x8fa0, kHitDoor = 0x8fba, kTakeItem = 0x8fc4,
	kUseCamcorder = 0x8fe9, kManicureDoor = 0x9034, kCutSurface = 0x9037,
	kManicureOther = 0x904d, kUseShears = 0x9059, kUseHelmet = 0x9063, kUsePlank = 0x90bd,
	kTellTime = 0x90c6, kEatPeach = 0x90ca, kApplyPerfume = 0x90dd, kLoadGame = 0x90e0,
	kSaveGame = 0x90e3, kUseRuleBook = 0x90e6, kSpeakPassword = 0x97eb
};

enum UndergroundData {
	kReplyMargin = 0x8e2a, kRockCall = 0x8e2c, kFirstUpdate = 0x8e2e, kBreakDelay = 0x8e2f,
	kTravelSign = 0x8e30, kTurnDelay = 0x8e31, kLastSign = 0x8e32, kSigns = 0x8e33,
	kHeadings = 0x8e3b, kFilmTicks = 0x8fe8, kPeachTicks = 0x90c9, kPronoun = 0x94a1,
	kHiddenWords = 0x97e1, kHiddenEnd = 0x97eb, kPitInk = 0x996f, kTrapInk = 0x9970,
	kTrapPalette = 0x9971, kOnTrap = 0x99cf
};

enum UndergroundFields {
	kHelmet = 0x264, kBladeStep = 0x2ad, kWheelStep = 0x2a9, kPace = 0x337,
	kHeading = 0x33b, kBearing = 0x33f, kHookTerrain = 0x344, kExitEntry = 0x345,
	kExitScene = 0x346, kGap = 0x349, kIdleAction = 0x34f, kWalkAction = 0x350,
	kTerrainHooks = 0x355, kGapThreshold = 0x377, kDepthThreshold = 0x378, kFaceItem = 0x3a8
};

enum UndergroundSpeech {
	kTooFar = 0x0da1, kTastyPopcorn = 0x90fe, kEmptyBox = 0x9139, kTastyTicket = 0x915a,
	kNothingToTake = 0x9199, kNotHere = 0x91b4, kDrewElephant = 0x920a, kAlreadyDrawn = 0x9221,
	kJoking = 0x9257, kCannotDraw = 0x926e, kJarethBargain = 0x9283, kJarethTaunt = 0x92b2,
	kLudoMissing = 0x92d0, kLudoAway = 0x92eb, kHereRocks = 0x9301, kNoAnswer = 0x9338,
	kRefuseGift = 0x938a, kRefuseCup = 0x93ae, kNoEffect = 0x93d4, kDoorReply = 0x957a,
	kElephantReply = 0x9597, kWhatElephant = 0x95c5, kElephantAway = 0x95fa,
	kNoShears = 0x970b, kShearsBroken = 0x972a, kAlreadyBroken = 0x9766, kHomeMovie = 0x977e,
	kHelmetStuck = 0x97aa, kNoSpace = 0x97c4, kRefuseHelp = 0x984e, kSaveWord = 0x9863,
	kReleased = 0x9890
};

enum UndergroundRules {
	kLog = 1, kPlank = 2, kBrokenFloor = 3, kCrackedFloor = 4, kWholeFloor = 5, kBarrier = 6,
	kFloorColor = 11, kTrapLeft = 91, kTrapRight = 115, kTrapDepth = 14, kTrapExit = 4,
	kTrapColumn = 11, kTrapRow = 16, kTrapWidth = 8, kFirstInk = 6, kVillageEntry = 3,
	kWest = 6, kEast = 2, kTurnTicks = 24, kSteerTicks = 20, kCutTicks = 6,
	kTurnGap = 48, kReach = 15, kGiftRange = 21, kFloorDepth = 30, kFallDepth = 192,
	kSafeCell = 3, kLastCell = 30, kCellLimit = 48, kShears = 21, kPeachLength = 18,
	kFilmLength = 18, kPlankTone = 7, kPlankEffect = 49
};

enum UndergroundSounds {
	kOpening = 1, kDrop = 5, kBlade = 7, kClang = 9, kSnip = 11, kFall = 13,
	kLanding = 14, kCaught = 16, kBreak = 23, kStep = 24, kDrawing = 26, kFilmSound = 31,
	kBreakShears = 41, kHit = 45, kMotor = 50
};

} // namespace

const byte kAfterCutCell = kDrawing + 2;

bool RoomScript::undergroundTerrain(byte) {
	byte *ram = _sceneState.workRam;
	byte ink = kFloorColor;
	if (field(kPitInk) & 0x80) {
		field(kPitInk) = kFloorColor;
		if (!_resident.appleRules)
			_video.paintRoomFloor(kFloorColor);
		ink = kFirstInk + 1;
		field(kTrapInk) = kFirstInk;
		ram[kExitScene] = kGoblinVillage;
		ram[kExitEntry] = kVillageEntry;
		ram[SceneState::kDepthMotion] = 0xff;
	} else {
		const byte x = frontActorX();
		if ((ram[SceneState::kSceneSetup] & 0x80) || _player.actors[kPlayerActor].depth < kTrapDepth ||
			x < kTrapLeft || x >= kTrapRight) {
			field(kOnTrap) = 0;
			return true;
		}
		if (field(kOnTrap))
			return true;
		if (field(kTrapInk) == 1) {
			ram[kHookTerrain] = kTrapExit;
			if (!(ram[SceneState::kDepthMotion] & 0x80))
				return true;
			ram[SceneState::kDepthMotion] = 0;
		} else {
			ink = field(kTrapInk)--;
			field(kOnTrap) = 1;
		}
	}
	if (_resident.appleRules) {
		const byte color = field(kTrapPalette + ink);
		_video.drawAppleBlock(14, 15, kTrapWidth, 2, color, color);
		return true;
	}
	for (uint row = kTrapRow; row < kTrapRow + 2; ++row)
		memset(_video.cellColors + row * kScreenColumns + kTrapColumn, ink, kTrapWidth);
	return true;
}

byte RoomScript::clearSlasherTile(byte cell) {
	if (_sceneState.sceneMap[cell] == kBarrier) {
		_sceneState.changeSceneTile(cell, 0);
		effect(kDrawing);
		field(kTurnDelay) = kCutTicks;
		if (!_resident.appleRules && (!_audio || _audio->songState() == kSongFinished))
			return kAfterCutCell;
	}
	return cell + 1;
}

bool RoomScript::moveSlasher() {
	byte *ram = _sceneState.workRam;
	byte &heading = ram[kHeading];
	byte &mode = ram[SceneState::kActorModes + kNpcActor];
	if (!(ram[SceneState::kSceneSetup] & 0x80)) {
		heading = 0;
		mode = 0xff;
		return true;
	}
	if (!(ram[SceneState::kDepthMotion] & 0x80))
		return true;
	effect(kMotor);
	if (ram[kBladeStep] == 2)
		effect(kBlade);
	if (ram[kWheelStep] & 2)
		effect(kBreakShears);
	Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
	SceneState::ActorTile tile;
	if (!_sceneState.readActorTile(hook, tile, kNpcActor))
		return false;
	byte &sign = field(kTravelSign);
	if (tile.tile == kLog) {
		_sceneState.changeSceneTile(tile.cell, kPlank);
		sign = sign & 0x80 ? 1 : 0xff;
		heading = sign & 0x80 ? kWest : kEast;
		field(kTurnDelay) = kTurnTicks;
		effect(kDrawing);
		return true;
	}
	const byte gap = ram[kGap] & 0x80 ? byte(0 - ram[kGap]) : ram[kGap];
	if (!(field(kTurnDelay) & 0x80)) {
		--field(kTurnDelay);
	} else if (!mode || gap >= kTurnGap) {
		sign = field(kSigns + ram[kBearing]);
		if (sign != field(kLastSign))
			field(kTurnDelay) = kSteerTicks;
		field(kLastSign) = sign;
		heading = field(kHeadings + ram[kBearing]);
	}
	const byte next = tile.cell + 1;
	if (sign & 0x80) {
		if ((tile.cell - 1) & 0x80) {
			heading = kEast;
			sign = 0;
			return true;
		}
	} else if (next >= kLastCell && next < kCellLimit) {
		heading = kWest;
		sign = 0xff;
		return true;
	}
	if (npcDistance() < kReach && (_player.actorUpdateGate & 0x80)) {
		effect(kCaught);
		heading = 0;
		ram[SceneState::kDepthMotion] = 0;
	}
	if (!_sceneState.readActorTile(hook, tile, kNpcActor))
		return false;
	const byte nextCell = clearSlasherTile(tile.cell);
	if (!mode && !(sign & 0x80))
		clearSlasherTile(nextCell);
	return true;
}

bool RoomScript::updateUnderground() {
	byte *ram = _sceneState.workRam;
	if (field(kFirstUpdate) & 0x80) {
		field(kFirstUpdate) = 0;
		_video.restoreWheelColors();
		if (!_wheel.openRoom(_record, _resident, _player.currentScene, _player.beggarHint,
							 &field(kHiddenWords), kHiddenEnd - kHiddenWords))
			return false;
		if (_player.playerSex)
			field(kPronoun) = kFemalePronoun;
		ram[kTerrainHooks] = 1;
		ram[kDepthThreshold] = 20;
		ram[kGapThreshold] = 10;
		ram[kWalkAction] = 1;
		ram[kIdleAction] = 0;
		ram[kHeading] = kEast;
		ram[kPace] = 24;
		field(kTravelSign) = 0;
		_player.actors[kNpcActor].depth = 12;
	}
	if ((ram[SceneState::kDepthMotion] & 0x80) && ram[SceneState::kPoseSteps + 1] == 3)
		effect(kStep);
	if (!(field(kPeachTicks) & 0x80)) {
		const byte previous = field(kPeachTicks)--;
		if (previous == 17 || previous == 14)
			effect(previous == 17 ? kHit : kCaught);
		if (!previous)
			return showCard(kPeachCard);
	}
	return finishUnderground();
}

bool RoomScript::finishUnderground() {
	byte *ram = _sceneState.workRam;
	if (!(field(kFilmTicks) & 0x80)) {
		const byte previous = field(kFilmTicks)--;
		if (!previous) {
			--ram[kFaceItem];
			if (!say(kHomeMovie, 4))
				return false;
		} else if (previous == 16) {
			effect(kFilmSound);
		}
	}
	if (!moveSlasher())
		return false;
	const byte phase = ram[SceneState::kDepthMotion];
	if (phase < 2)
		effect(kOpening);
	else if (phase == 2 || phase == 8)
		effect(phase == 2 ? kFall : kLanding);
	byte &depth = _player.actors[kPlayerActor].depth;
	byte &delay = field(kBreakDelay);
	if (depth < kFloorDepth) {
		delay = 0;
		return true;
	}
	if ((delay & 0x80) || !(--delay & 0x80))
		return true;
	Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
	SceneState::ActorTile tile;
	if (!_sceneState.readActorTile(hook, tile))
		return false;
	if (tile.cell == kSafeCell)
		return true;
	if (tile.tile == kWholeFloor) {
		_sceneState.changeSceneTile(tile.cell, kCrackedFloor);
		effect(kBreak);
		delay = 0;
		ram[SceneState::kPoseRamp] = 0;
		depth = kFallDepth;
	} else if (tile.tile == kCrackedFloor) {
		_sceneState.changeSceneTile(tile.cell, kBrokenFloor);
		effect(kDrop);
		delay = 2;
	} else {
		ram[SceneState::kPoseRamp] = 0xff;
		delay = 0;
	}
	return true;
}

bool RoomScript::undergroundCommand(uint16 entry) {
	byte *ram = _sceneState.workRam;
	const bool map = ram[SceneState::kSceneSetup] & 0x80;
	Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
	if (entry == kAskDoor || entry == kDrawDoor || entry == kPraiseDoor || entry == kHitDoor || entry == kManicureDoor) {
		const ResidentVideo::GuardResult result = _video.checkTerrain(hook);
		if (result != ResidentVideo::kAllowed)
			return result == ResidentVideo::kRefused;
	}
	switch (entry) {
	case kDropLog: {
		if (!map)
			return say(kNoEffect);
		SceneState::ActorTile tile;
		if (!_sceneState.readActorTile(hook, tile))
			return false;
		if (tile.tile)
			return say(kNoSpace);
		_sceneState.changeSceneTile(tile.cell, kLog);
		if (!removeItem())
			return false;
		effect(kDrop);
		return true;
	}
	case kGiveCup:
	case kOfferOther:
	case kGiveItem:
		if (!withinRange(kGiftRange))
			return say(kTooFar);
		if (entry == kGiveCup && !say(kRefuseCup))
			return false;
		if (entry == kGiveItem && !removeItem())
			return false;
		field(kReplyMargin) = entry == kGiveItem ? 3 : 6;
		return say(entry == kGiveItem ? kRefuseGift : kRefuseCup, field(kReplyMargin));
	case kEatTicket:
		return removeItem() && say(kTastyTicket, 12);
	case kEatPopcorn:
		if (_player.popcornEaten & 0x80)
			return say(kEmptyBox, 2);
		_player.popcornEaten = 0xff;
		return say(kTastyPopcorn, 2);
	case kAskDoor:
		return say(kNoEffect, 6);
	case kCallJareth:
		return say(map ? kJarethTaunt : kJarethBargain);
	case kCallLudo:
		return say(_player.bogNpcState & 0x80 ? kLudoAway : kLudoMissing);
	case kCallRocks: {
		const byte old = field(kRockCall);
		field(kRockCall) ^= 1;
		return say(old ? kNoAnswer : kHereRocks);
	}
	case kCallElephant:
		return say(_player.elephantDrawn ? kElephantAway : kWhatElephant);
	case kPraiseDoor:
		return say(kDoorReply);
	case kPraiseElephant:
		return say(_player.elephantDrawn ? kElephantReply : kWhatElephant);
	case kDrawElephant:
		if (_player.elephantDrawn)
			return say(kAlreadyDrawn);
		_player.elephantDrawn = 1;
		effect(kDrawing);
		return say(kDrewElephant);
	case kDrawJareth:
		return !_audio || _audio->startResidentSong();
	case kDrawDoor:
	case kDrawOther: {
		const byte old = _player.wallDrawing;
		_player.wallDrawing ^= 1;
		return say(old ? kCannotDraw : kJoking, 6);
	}
	case kHitDoor:
		return say(kNoEffect);
	case kTakeItem: {
		SceneState::ActorTile tile;
		if (!_sceneState.readActorTile(hook, tile))
			return false;
		if (!(tile.terrain & 0x80))
			return say(kNothingToTake);
		if (tile.tile == kPlank && _audio)
			_audio->playPitchedEffect(0, kPlankEffect, kPlankTone);
		return collectItem(0);
	}
	case kUseCamcorder:
		_player.camcorderState = 0;
		ram[kFaceItem] = 0;
		field(kFilmTicks) = kFilmLength;
		return true;
	case kManicureDoor:
	case kCutSurface:
	case kManicureOther:
	case kUseShears:
		if (_wheel.itemCount(kShears) & 0x80)
			return say(kNoShears);
		if (_player.damagedShears & 0x80)
			return say(kAlreadyBroken);
		effect(kSnip);
		if (entry == kManicureOther)
			return say(kNotHere, 9);
		if (entry == kUseShears)
			return say(kNoEffect);
		_player.damagedShears = 0xff;
		effect(kBreakShears);
		return say(kShearsBroken, 2);
	case kUseHelmet:
		if (!(ram[kHelmet] & 0x80))
			return say(kHelmetStuck);
		ram[kHelmet] = 0;
		effect(kClang);
		return true;
	case kUsePlank:
		if (_audio)
			_audio->playPitchedEffect(kPlankTone, kPlankEffect, 0);
		return true;
	case kTellTime:
		return tellTime();
	case kEatPeach:
		ram[SceneState::kPoseRamp] = 0;
		field(kPeachTicks) = kPeachLength;
		return removeItem();
	case kApplyPerfume:
		return applyPerfume();
	case kLoadGame:
	case kSaveGame:
		_slotAction = entry == kLoadGame ? kReadSlot : kWriteSlot;
		return true;
	case kUseRuleBook:
		if (map)
			_message = kPenaltyCard;
		return _video.loseTenMinutes();
	case kSpeakPassword:
		return speakPassword(kRefuseHelp, kSaveWord, kReleased);
	default:
		return false;
	}
}

} // namespace Labyrinth
