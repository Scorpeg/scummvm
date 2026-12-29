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

enum KnockerCommand {
	kOfferOther = 0x8dec, kEatTicket = 0x8dfb, kEatPopcorn = 0x8e07, kAskDoor = 0x8e21,
	kCallJareth = 0x8e2b, kCallRocks = 0x8e3e, kCongratulateDoor = 0x8e56,
	kAdumbrateJareth = 0x8e60, kAdumbrateDoor = 0x8e64, kAdumbrateWall = 0x8e67,
	kCloseDoor = 0x8e7f, kRefuseDoorAction = 0x8eb0, kOpenDoor = 0x8eba, kTakeItem = 0x8f10,
	kUseCamcorder = 0x8f69, kManicureDoor = 0x8fb4, kCutSurface = 0x8fb7,
	kManicureOther = 0x8fcd, kUseHelmet = 0x8fd7, kCallKnocker = 0x8ff1,
	kHitKnocker = 0x8ffa, kInsultKnocker = 0x9000, kManicureKnocker = 0x90dc,
	kUseShears = 0x90df, kCongratulateKnocker = 0x90fe, kAskKnocker = 0x910e,
	kInsertRing = 0x9122, kInsertBracelet = 0x9127, kInsertKey = 0x917b, kGivePopcorn = 0x91a3,
	kInsertPopcorn = 0x91a9, kUsePlank = 0x92bf, kTellTime = 0x92c8, kEatPeach = 0x92cc,
	kApplyPerfume = 0x92df, kLoadGame = 0x92e2, kSaveGame = 0x92e5, kUseRuleBook = 0x92e8
};

enum KnockerData {
	kDoorTile = 0x8d72, kRockReply = 0x8d73, kFirstUpdate = 0x8d75, kLeftTicks = 0x8d76,
	kRightTicks = 0x8d77, kSpeechLength = 0x8d78, kArgument = 0x8d79, kArgumentStep = 0x8d7a,
	kAnswer = 0x8d7b, kAnswerPending = 0x8d7c, kTextLow = 0x8d7d, kTextHigh = 0x8d7e,
	kLeftSpeaker = 0x8d7f, kRightSpeaker = 0x8d80, kSpeechPhase = 0x8d81,
	kFinalTicks = 0x8d82, kClearTicks = 0x8d83, kRingUsed = 0x8d84, kTakeTypes = 0x8f01,
	kFilmTicks = 0x8f68, kInsultHigh = 0x9085, kInsultLow = 0x908d, kInsultTicks = 0x9095,
	kRetortHigh = 0x909d, kRetortLow = 0x90a5, kFinalHigh = 0x90ad, kFinalLow = 0x90b5,
	kFinalLengths = 0x90bd, kAnswerHigh = 0x90c4, kAnswerLow = 0x90cc, kAnswerTicks = 0x90d4,
	kReplyHigh = 0x92ae, kReplyLow = 0x92b2, kReplyTicks = 0x92b6, kPeachTicks = 0x92cb,
	kPronoun = 0x9628, kHiddenWords = 0x9d85
};

enum KnockerFields {
	kHelmet = 0x264, kLeftPose = 0x350, kRightPose = 0x351, kGapThreshold = 0x377,
	kDepthThreshold = 0x378, kRequestedSpeaker = 0x379, kActiveSpeaker = 0x37a,
	kFaceItem = 0x3a8, kExitScenes = 0x17e, kExitEntries = 0x18e
};

enum KnockerSpeech {
	kPopcorn = 0x930f, kEmptyBox = 0x934a, kTicket = 0x936b, kNothing = 0x93aa,
	kNotHere = 0x93c5, kAlreadyOpen = 0x93f0, kAlreadyClosed = 0x9406,
	kJoking = 0x941b, kCannotDraw = 0x9432, kBargain = 0x9447, kTaunt = 0x9476,
	kCallForRocks = 0x9494, kNameRocks = 0x94cb, kGiftReply = 0x9541, kDoorReply = 0x9567,
	kDoorThanksText = 0x96c8, kWrongSide = 0x97b3, kNoShears = 0x97d0, kShearsBroken = 0x97ef,
	kAlreadyBroken = 0x982b, kHomeMovie = 0x9843, kHelmetStuck = 0x986f,
	kLeftMuffled = 0x98c1, kRightMuffled = 0x98da, kMouthClosed = 0x98f5, kBraceletFits = 0x990a,
	kRightOpening = 0x9929, kLeftOpening = 0x9939, kKnockerCall = 0x9aea, kBetweenDoors = 0x9b04,
	kOutOfReach = 0x9b36, kMouthFull = 0x9b51, kSnipReply = 0x9b73, kThanks = 0x9b7c,
	kQuestion = 0x9b85, kDoorGone = 0x9d36, kNeedRing = 0x9d5a
};

enum KnockerRules {
	kOutsideCell = 0xff, kLeftCell = 1, kMiddleCell = 2, kRightCell = 3, kLeftVoice = 1, kRightVoice = 2,
	kKnockerActor = 2, kKeyItem = 9, kRingItem = 18, kShears = 21, kKeyType = 0xf7,
	kActionTicks = 18, kLastArgument = 7, kStartArgument = 5, kKeyTile = 3, kRingTile = 5,
	kOpenSound = 1, kCloseSound = 2, kClang = 9, kSnip = 11, kPeachEcho = 16, kPlayerStep = 24,
	kFilmSound = 31, kSnap = 41, kPeachSound = 45, kPlankTone = 7, kPlankEffect = 49
};

} // namespace

void RoomScript::placeKnocker() {
	byte *ram = _sceneState.workRam;
	const byte speaker = ram[kRequestedSpeaker];
	if (speaker != ram[kActiveSpeaker]) {
		ram[kActiveSpeaker] = speaker;
		ram[SceneState::kVisibleModes + kKnockerActor] = 0xff;
	}
	const bool left = speaker == kLeftVoice;
	ram[SceneState::kNpcIdleAction] = speaker ? ram[left ? kLeftPose : kRightPose] : 0;
	_player.actors[kNpcActor].xLow = !speaker ? 96 : (left ? 92 : 221) + (_resident.appleRules ? 1 : 0);
	_player.actors[kNpcActor].xHigh = speaker ? 0 : 4;
	const byte speakerDepth = left ? 48 : 56;
	_player.actors[kNpcActor].depth = speaker ? speakerDepth : 24;
}

bool RoomScript::queueKnocker(bool right, uint16 text, byte ticks) {
	byte *ram = _sceneState.workRam;
	field(kSpeechLength) = ticks;
	if (!((right ? _player.otherKnockerMuffled : _player.firstKnockerMuffled) & 0x80))
		text = right ? kRightMuffled : kLeftMuffled;
	if (right)
		ram[kRightPose] = _player.knockerRingStatus ? 6 : 9;
	else
		ram[kLeftPose] = 3;
	const byte speaker = field(right ? kRightSpeaker : kLeftSpeaker);
	if (!speaker) {
		ram[kLeftPose] = ram[kRightPose] = field(kArgumentStep) = 0;
		return say(kDoorGone);
	}
	ram[kRequestedSpeaker] = speaker;
	ram[kActiveSpeaker] = field(kSpeechPhase) = field(kClearTicks) = 0;
	field(kTextLow) = byte(text);
	field(kTextHigh) = text >> 8;
	return true;
}

bool RoomScript::advanceArgument() {
	const byte index = field(kArgument);
	switch (field(kArgumentStep)--) {
	case 5:
		return queueKnocker(true, kRightOpening, 4);
	case 4:
		return queueKnocker(false, kLeftOpening, 4);
	case 3:
		return queueKnocker(true, (field(kInsultHigh + index) << 8) | field(kInsultLow + index), field(kInsultTicks + index));
	case 2:
		return queueKnocker(false, (field(kRetortHigh + index) << 8) | field(kRetortLow + index), field(kInsultTicks + index) + 2);
	case 1: {
		field(kFinalTicks) = field(kFinalLengths + index);
		const uint16 text = (field(kFinalHigh + index) << 8) | field(kFinalLow + index);
		return index == kLastArgument ? say(text, index) : queueKnocker(true, text, field(kFinalTicks));
	}
	default:
		return true;
	}
}

bool RoomScript::updateKnocker() {
	byte *ram = _sceneState.workRam;
	if (field(kFirstUpdate) & 0x80) {
		field(kFirstUpdate) = 0;
		_video.restoreWheelColors();
		const byte scene = _player.currentScene;
		if (!_wheel.openRoom(_record, _resident, scene, _player.beggarHint, &field(kHiddenWords), kKnockerEnd - kHiddenWords))
			return false;
		if (_player.playerSex)
			field(kPronoun) = kFemalePronoun;
		ram[kGapThreshold] = ram[kDepthThreshold] = 5;
		field(kAnswer) = _player.stepSeed() & 7;
		for (byte cell : {kRightCell, kLeftCell}) {
			const byte tile = _sceneState.sceneMap[cell];
			const byte closed = _sceneState.sceneMap[kClosingTiles + tile];
			if (closed != tile) {
				_sceneState.changeSceneTile(cell, closed);
				effect(kCloseSound);
			}
		}
		if (scene != kDoorKnockers) {
			_sceneState.sceneMap[kExitScenes] = kUndergroundScene;
			_sceneState.sceneMap[kExitScenes + 1] = kSecretCorridor;
			_sceneState.sceneMap[kExitEntries] = 5;
			_sceneState.sceneMap[kExitEntries + 1] = 3;
		}
	}
	if (ram[SceneState::kPoseSteps + 1] == 3)
		effect(kPlayerStep);
	if (!(field(kPeachTicks) & 0x80)) {
		const byte previous = field(kPeachTicks)--;
		if (previous == 17 || previous == 14)
			effect(previous == 17 ? kPeachSound : kPeachEcho);
		if (!previous)
			return showCard(kPeachCard);
	}
	return finishKnockerTick();
}

bool RoomScript::finishKnockerTick() {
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
	byte &left = field(kLeftTicks);
	byte &right = field(kRightTicks);
	if (!left && !right && field(kClearTicks)) {
		if (!--field(kClearTicks))
			_video.clearSpeechRows();
		return true;
	}
	if (!field(kSpeechPhase)) {
		if (ram[kActiveSpeaker] && ram[kActiveSpeaker] == ram[kRequestedSpeaker]) {
			++field(kSpeechPhase);
			return true;
		}
	} else if (!(field(kSpeechPhase) & 0x80)) {
		field(kSpeechPhase) = 0xff;
		(ram[kActiveSpeaker] == kLeftVoice ? left : right) = field(kClearTicks) = field(kSpeechLength);
		if (!say((field(kTextHigh) << 8) | field(kTextLow), field(kSpeechLength)))
			return false;
	}
	if (field(kArgumentStep) && !left && !right && !advanceArgument())
		return false;
	if (left && !--left)
		ram[kLeftPose] = 0;
	if (right && !--right) {
		if (!field(kAnswerPending)) {
			field(kClearTicks) = 0;
			--field(kAnswerPending);
			const byte index = field(kAnswer);
			return queueKnocker(true, (field(kAnswerHigh + index) << 8) | field(kAnswerLow + index), field(kAnswerTicks + index));
		}
		ram[kRightPose] = 0;
	}
	return true;
}

bool RoomScript::changeKnockerDoor(byte tile, byte cell, bool open) {
	field(kDoorTile) = tile;
	const byte replacement = _sceneState.sceneMap[(open ? kOpeningTiles : kClosingTiles) + tile];
	if (tile == replacement)
		return say(open ? kAlreadyOpen : kAlreadyClosed);
	if (open && cell == kRightCell && (_player.knockerRingStatus & 0x80))
		return say(kNeedRing);
	_sceneState.changeSceneTile(cell, replacement);
	effect(open ? kOpenSound : kCloseSound);
	if (cell == kMiddleCell)
		return queueKnocker(false, kBetweenDoors, 20);
	const bool right = cell > kMiddleCell && cell != kOutsideCell;
	const byte voice = right ? kRightVoice : kLeftVoice;
	field(right ? kRightSpeaker : kLeftSpeaker) = open ? 0 : voice;
	if (open)
		_sceneState.workRam[kRequestedSpeaker] = 0;
	return true;
}

bool RoomScript::knockerCommand(uint16 entry) {
	byte *ram = _sceneState.workRam;
	const byte cell = ram[SceneState::kPlayerCell];
	const bool right = cell == kRightCell;
	Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
	SceneState::ActorTile tile;
	if (entry == kInsertRing)
		field(kRingUsed) = 0xff;
	switch (entry) {
	case kAskDoor:
	case kRefuseDoorAction:
	case kCongratulateDoor:
	case kAdumbrateDoor:
	case kCloseDoor:
	case kOpenDoor:
	case kManicureDoor: {
		const ResidentVideo::GuardResult result = _video.checkTerrain(hook, &tile);
		if (result != ResidentVideo::kAllowed)
			return result == ResidentVideo::kRefused;
		if (entry == kOpenDoor || entry == kCloseDoor)
			return changeKnockerDoor(tile.tile, tile.cell, entry == kOpenDoor);
		break;
	}
	case kOfferOther:
	case kInsultKnocker:
	case kCongratulateKnocker:
	case kAskKnocker:
	case kGivePopcorn:
		if (cell == kMiddleCell)
			return queueKnocker(false, kBetweenDoors, 20);
		if (cell < kMiddleCell || cell == kOutsideCell) {
			const byte index = _player.stepSeed() & 3;
			return queueKnocker(false, (field(kReplyHigh + index) << 8) | field(kReplyLow + index), field(kReplyTicks + index));
		}
		break;
	case kInsertRing:
	case kInsertBracelet:
	case kInsertKey:
	case kHitKnocker:
	case kManicureKnocker:
		if (cell != kLeftCell && !right)
			return say(kOutOfReach);
		break;
	}
	switch (entry) {
	case kOfferOther:
		return queueKnocker(true, kGiftReply, 6);
	case kEatTicket:
		return removeItem() && say(kTicket, 12);
	case kEatPopcorn:
		if (_player.popcornEaten & 0x80)
			return say(kEmptyBox, 2);
		_player.popcornEaten = 0xff;
		return say(kPopcorn, 2);
	case kAskDoor:
	case kRefuseDoorAction:
		return say(kDoorReply);
	case kCallJareth:
		return say(ram[SceneState::kSceneSetup] & 0x80 ? kTaunt : kBargain);
	case kCallRocks: {
		const byte old = field(kRockReply);
		field(kRockReply) ^= 1;
		return say(old ? kNameRocks : kCallForRocks);
	}
	case kCongratulateDoor:
		return say(kDoorThanksText);
	case kAdumbrateJareth:
		return !_audio || _audio->startResidentSong();
	case kAdumbrateDoor:
	case kAdumbrateWall: {
		const byte old = _player.wallDrawing;
		_player.wallDrawing = old ^ 1;
		return say(old ? kCannotDraw : kJoking);
	}
	case kTakeItem: {
		if (!_sceneState.readActorTile(hook, tile))
			return false;
		const byte type = field(kTakeTypes + tile.tile);
		if (!(type & 0x80))
			return say(kNothing);
		if (type == kKeyType) {
			_sceneState.changeSceneTile(tile.cell, tile.tile == kKeyTile ? 1 : 2);
			_player.knockerKeyStatus = 0xff;
			return grantItem(kKeyItem);
		}
		_sceneState.changeSceneTile(tile.cell, tile.tile == kRingTile ? 7 : 8);
		_player.knockerRingStatus = 0xff;
		_player.otherKnockerMuffled = 0xff;
		field(kRightTicks) = ram[kRightPose] = 0;
		return grantItem(kRingItem);
	}
	case kUseCamcorder:
		_player.camcorderState = 0;
		ram[kFaceItem] = 0;
		field(kFilmTicks) = kActionTicks;
		return true;
	case kManicureDoor:
	case kCutSurface:
	case kManicureOther:
	case kManicureKnocker:
	case kUseShears:
		if (_wheel.itemCount(kShears) & 0x80)
			return say(kNoShears);
		if (_player.damagedShears & 0x80)
			return say(kAlreadyBroken);
		effect(kSnip);
		if (entry == kManicureOther)
			return say(kNotHere);
		if (entry == kManicureKnocker || entry == kUseShears)
			return (cell != kLeftCell && !right) || queueKnocker(right, kSnipReply, 2);
		_player.damagedShears = 0xff;
		effect(kSnap);
		return say(kShearsBroken, 2);
	case kUseHelmet:
		if (!(ram[kHelmet] & 0x80))
			return say(kHelmetStuck);
		ram[kHelmet] = 0;
		effect(kClang);
		return true;
	case kCallKnocker:
		return queueKnocker(true, kKnockerCall, 8);
	case kHitKnocker:
	case kInsultKnocker:
		field(kArgument) = _player.stepSeed() & 7;
		field(kArgumentStep) = kStartArgument;
		return true;
	case kCongratulateKnocker:
		return queueKnocker(true, kThanks, 2);
	case kAskKnocker:
		field(kAnswerPending) = 0;
		return queueKnocker(true, kQuestion, 14);
	case kInsertRing:
	case kInsertBracelet:
		if (!right)
			return say(kWrongSide);
		if (!(_player.otherKnockerMuffled & 0x80))
			return say(kMouthFull);
		if (!field(kRightTicks))
			return say(kMouthClosed);
		if (!removeItem())
			return false;
		effect(kSnap);
		++_player.otherKnockerMuffled;
		field(kRightTicks) = ram[kRightPose] = field(kClearTicks) = 0;
		_player.knockerRingStatus = 0;
		if (!_sceneState.readActorTile(hook, tile))
			return false;
		_sceneState.changeSceneTile(tile.cell, tile.tile - 2);
		return (field(kRingUsed) & 0x80) || say(kBraceletFits);
	case kInsertKey:
		if (!right && !_sceneState.readActorTile(hook, tile))
			return false;
		if (right || (tile.terrain & 0x80))
			return say(kWrongSide);
		_sceneState.changeSceneTile(tile.cell, tile.tile + 2);
		if (!removeItem())
			return false;
		_player.knockerKeyStatus = 0;
		effect(kSnap);
		return true;
	case kGivePopcorn:
	case kInsertPopcorn: {
		if (_player.popcornEaten & 0x80)
			return say(kEmptyBox, 2);
		if (cell != kLeftCell && !right)
			return say(kOutOfReach);
		byte &muffled = right ? _player.otherKnockerMuffled : _player.firstKnockerMuffled;
		if (!(muffled & 0x80))
			return say(kMouthFull);
		++muffled;
		return queueKnocker(right, right ? kRightMuffled : kLeftMuffled, right ? 10 : 8);
	}
	case kUsePlank:
		if (_audio)
			_audio->playPitchedEffect(kPlankTone, kPlankEffect, 0);
		return true;
	case kTellTime:
		return tellTime();
	case kEatPeach:
		ram[SceneState::kPoseRamp] = 0;
		field(kPeachTicks) = kActionTicks;
		return removeItem();
	case kApplyPerfume:
		return applyPerfume();
	case kUseRuleBook:
		if (ram[SceneState::kSceneSetup] & 0x80)
			_message = kPenaltyCard;
		return _video.loseTenMinutes();
	case kLoadGame:
	case kSaveGame:
		_slotAction = entry == kLoadGame ? kReadSlot : kWriteSlot;
		return true;
	default:
		return false;
	}
}

} // namespace Labyrinth
