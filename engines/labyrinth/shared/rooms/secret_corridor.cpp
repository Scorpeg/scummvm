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

enum SecretCommand {
	kGiveCup = 0x8d75, kOfferOther = 0x8d81, kGiveItem = 0x8d8f, kEatTicket = 0x8da0,
	kEatPopcorn = 0x8dac, kAskDoor = 0x8dc6, kCallJareth = 0x8dd2, kCallLudo = 0x8de5,
	kCallRocks = 0x8df8, kCallElephant = 0x8e10, kPraiseDoor = 0x8e23, kPraiseElephant = 0x8e2d,
	kDrawElephant = 0x8e40, kDrawJareth = 0x8e5b, kDrawDoor = 0x8e5f, kDrawOther = 0x8e62,
	kHitDoor = 0x8e7c, kHitWall = 0x8e86, kInsertPlank = 0x8eea, kInsertKey = 0x8f3f,
	kOpenDoor = 0x8f77, kTakeItem = 0x8f93, kUseCamcorder = 0x8fab, kManicureDoor = 0x8ff4,
	kCutSurface = 0x8ff7, kManicureOther = 0x900d, kUseShears = 0x9019, kUseHelmet = 0x9023,
	kTellTime = 0x9060, kEatPeach = 0x9064, kApplyPerfume = 0x9077, kLoadGame = 0x907a,
	kSaveGame = 0x907d, kUseRuleBook = 0x9080
};

enum SecretData {
	kReplyMargin = 0x8d34, kRockCall = 0x8d36, kFirstUpdate = 0x8d39, kPlankTicks = 0x8d3a,
	kDoorTerrain = 0x8d3b, kDoorCell = 0x8d3c, kKeyTicks = 0x8d3e, kHelmetWarning = 0x8d3f,
	kPitchOffset = 0x8edf, kTone = 0x8ee0, kFilmTicks = 0x8faa, kPeachTicks = 0x9063,
	kPronoun = 0x9430, kHiddenWords = 0x97af, kPitchOffsets = 0x97be
};

enum SecretSpeech {
	kTooFar = 0x0da1, kTastyPopcorn = 0x9098, kEmptyBox = 0x90d3, kTastyTicket = 0x90f4,
	kNothingToTake = 0x9133, kNotHere = 0x914e, kAlreadyOpen = 0x9179, kLocked = 0x918f,
	kDrewElephant = 0x91a6, kAlreadyDrawn = 0x91bd, kJoking = 0x91e6, kCannotDraw = 0x91fd,
	kJarethBargain = 0x9212, kJarethTaunt = 0x9241, kLudoMissing = 0x925f, kLudoAway = 0x927a,
	kHereRocks = 0x9290, kNoAnswer = 0x92c7, kRefuseGift = 0x9319, kRefuseCup = 0x933d,
	kNoEffect = 0x9363, kDoorReply = 0x94d0, kElephantReply = 0x94ed, kWhatElephant = 0x951b,
	kElephantAway = 0x9550, kNoKeyhole = 0x965c, kNoShears = 0x9691, kShearsBroken = 0x96b0,
	kAlreadyBroken = 0x96ec, kHomeMovie = 0x9704, kHelmetStuck = 0x9730,
	kHelmetRefusal = 0x974a, kOutOfReach = 0x9797
};

enum SecretRules {
	kHelmet = 0x264, kGapThreshold = 0x377, kDepthThreshold = 0x378, kFaceItem = 0x3a8,
	kPianoCell = 23, kGapTile = 1, kMovingTile = 2, kLockedTile = 3, kOpeningTile = 4,
	kOpenDoorTile = 5, kPassage = 3, kGapPage = 5, kGapLeft = 180, kGapRight = 210,
	kReachDepth = 21, kWarningDepth = 20, kGiftRange = 21, kShears = 21,
	kFilmLength = 18, kPeachLength = 18, kPlankDelay = 8, kKeyDelay = 2,
	kPageGroup = 4, kCellWidth = 64, kCellsPerPage = 4, kPlankTone = 7
};

enum SecretSounds {
	kDrop = 5, kClang = 9, kSnip = 11, kCaught = 16, kDullHit = 20, kSlide = 23,
	kStep = 24, kDrawing = 26, kFilmSound = 31, kBreakShears = 41, kUnlock = 41,
	kHit = 45, kLowKeys = 49, kMiddleKeys = 4, kHighKeys = 53
};

} // namespace

bool RoomScript::initSecret() {
	byte *ram = _sceneState.workRam;
	if (field(kFirstUpdate) & 0x80) {
		field(kFirstUpdate) = 0;
		_video.restoreWheelColors();
		if (!_wheel.openRoom(_record, _resident, _player.currentScene, _player.beggarHint,
							 &field(kHiddenWords), kPitchOffsets - kHiddenWords))
			return false;
		if (_player.playerSex)
			field(kPronoun) = kFemalePronoun;
		ram[kDepthThreshold] = 5;
		ram[kGapThreshold] = 10;
		_sceneState.sceneMap[kTerrainTypes + kOpenDoorTile] = ram[kHelmet] & 0x80 ? kPassage : 0;
	}
	return true;
}

bool RoomScript::updateSecret() {
	if (!initSecret())
		return false;
	if (_sceneState.workRam[SceneState::kPoseSteps + 1] == 3)
		effect(kStep);
	if (!(field(kPeachTicks) & 0x80)) {
		const byte previous = field(kPeachTicks)--;
		if (previous == 17 || previous == 14)
			effect(previous == 17 ? kHit : kCaught);
		if (!previous)
			return showCard(kPeachCard);
	}
	return finishSecretTick();
}

bool RoomScript::finishSecretTick() {
	byte *ram = _sceneState.workRam;
	if (!(field(kFilmTicks) & 0x80)) {
		const byte previous = field(kFilmTicks)--;
		if (!previous) {
			--ram[kFaceItem];
			if (!say(kHomeMovie))
				return false;
		} else if (previous == 16) {
			effect(kFilmSound);
		}
	}
	if (!(field(kPlankTicks) & 0x80)) {
		const byte ticks = --field(kPlankTicks);
		if (ticks == 2 || !ticks) {
			_sceneState.changeSceneTile(field(kDoorCell), ticks ? kMovingTile : kLockedTile);
			effect(kSlide);
		} else if (ticks & 0x80) {
			effect(kDrop);
		}
	}
	if (!(field(kKeyTicks) & 0x80) && (--field(kKeyTicks) & 0x80)) {
		effect(kDrawing);
		_sceneState.changeSceneTile(field(kDoorCell), kOpenDoorTile);
	}
	if ((_player.pianoUnlocked & 0x80) && !(ram[kHelmet] & 0x80)) {
		if (ram[SceneState::kPlayerCell] != kPianoCell) {
			field(kHelmetWarning) = 0;
		} else if (_player.actors[kPlayerActor].depth >= kWarningDepth && !(field(kHelmetWarning) & 0x80)) {
			if (!say(kHelmetRefusal))
				return false;
			field(kHelmetWarning) = 0xff;
		}
	}
	return true;
}

bool RoomScript::atPianoGap() const {
	const ActorPosition &player = _player.actors[kPlayerActor];
	return player.xHigh == kGapPage && player.xLow >= kGapLeft && player.xLow < kGapRight &&
		_sceneState.sceneMap[kPianoCell] == kGapTile && player.depth >= kReachDepth;
}

bool RoomScript::hitWall() {
	if (atPianoGap()) {
		effect(kDullHit);
		return true;
	}
	Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
	SceneState::ActorTile tile;
	if (!_sceneState.readActorTile(hook, tile))
		return false;
	if (tile.tile >= kMovingTile)
		return say(kNoEffect);
	const byte xLow = _player.actors[kPlayerActor].xLow;
	byte page = _player.actors[kPlayerActor].xHigh;
	byte sound = kLowKeys;
	if (page >= kPageGroup) {
		page -= kPageGroup;
		sound = kMiddleKeys;
	}
	if (page >= kPageGroup) {
		page -= kPageGroup;
		sound = kHighKeys;
	}
	field(kPitchOffset) = field(kPitchOffsets + xLow % kCellWidth);
	field(kTone) = page * kCellsPerPage + xLow / kCellWidth;
	if (_audio)
		_audio->playPitchedEffect(field(kTone), sound, field(kPitchOffset));
	return true;
}

void RoomScript::playPlank() {
	if (_audio)
		_audio->playPitchedEffect(_resident.appleRules ? 2 : kPlankTone, kLowKeys, 0);
}

bool RoomScript::insertPlank() {
	if (!atPianoGap())
		return say(kOutOfReach);
	field(kPlankTicks) = kPlankDelay;
	field(kDoorTerrain) = 0;
	field(kDoorCell) = kPianoCell;
	_sceneState.changeSceneTile(kPianoCell, 0);
	playPlank();
	return removeItem();
}

bool RoomScript::insertKey() {
	Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
	SceneState::ActorTile tile;
	if (!_sceneState.readActorTile(hook, tile))
		return false;
	if (tile.tile != kLockedTile || _player.actors[kPlayerActor].depth < kReachDepth)
		return say(kNoKeyhole);
	field(kKeyTicks) = kKeyDelay;
	field(kDoorTerrain) = tile.terrain;
	field(kDoorCell) = tile.cell;
	effect(kUnlock);
	_sceneState.changeSceneTile(tile.cell, kOpeningTile);
	_player.pianoUnlocked = 0xff;
	return removeItem();
}

bool RoomScript::secretCommand(uint16 entry) {
	byte *ram = _sceneState.workRam;
	const bool map = ram[SceneState::kSceneSetup] & 0x80;
	Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
	if (entry == kAskDoor || entry == kDrawDoor || entry == kPraiseDoor || entry == kHitDoor ||
		entry == kManicureDoor || (entry == kOpenDoor && ram[SceneState::kPlayerCell] != kPianoCell)) {
		const ResidentVideo::GuardResult result = _video.checkTerrain(hook);
		if (result != ResidentVideo::kAllowed)
			return result == ResidentVideo::kRefused;
	}
	switch (entry) {
	case kHitWall:
		return hitWall();
	case kInsertPlank:
		return insertPlank();
	case kInsertKey:
		return insertKey();
	case kOpenDoor:
		return say(_player.pianoUnlocked & 0x80 ? kAlreadyOpen : kLocked);
	case kGiveCup:
	case kOfferOther:
	case kGiveItem:
		if (!withinRange(kGiftRange))
			return say(kTooFar);
		if (entry == kGiveCup)
			return say(kRefuseCup);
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
		_sceneState.sceneMap[kTerrainTypes + kOpenDoorTile] = 0;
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
	default:
		return false;
	}
}

} // namespace Labyrinth
