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
#include "labyrinth/shared/game/room_script.h"
#include "labyrinth/shared/sound.h"

namespace Labyrinth {

namespace {

enum FaceCommand {
	kOfferGift = 0x8dc2, kEatTicket = 0x8dd3, kEatPopcorn = 0x8de0, kAskDoor = 0x8dfb,
	kCallJareth = 0x8e08, kCallLudo = 0x8e1e, kCallRocks = 0x8e31, kCallElephant = 0x8e49,
	kCongratulateDoor = 0x8e5c, kCongratulateElephant = 0x8e66, kAdumbrateElephant = 0x8e79,
	kAdumbrateJareth = 0x8e94, kAdumbrateDoor = 0x8e98, kAdumbrateOther = 0x8e9b,
	kCloseDoor = 0x8eb3, kHitDoor = 0x8ed2, kOpenDoor = 0x8edc, kTakeItem = 0x8efb,
	kUseCamcorder = 0x8f13, kManicureDoor = 0x8f5e, kCutSurface = 0x8f61, kManicureOther = 0x8f77,
	kUseShears = 0x8f81, kUseHelmet = 0x8f8b, kAddressWall = 0x8fa5, kProvokeWall = 0x8fc0,
	kUsePlank = 0x908c, kTellTime = 0x9095, kEatPeach = 0x9099, kApplyPerfume = 0x90ac,
	kLoadGame = 0x90af, kSaveGame = 0x90b2, kUseRuleBook = 0x90b5
};

enum FaceData {
	kEyePoses = 0x8d5a, kSpeechTicks = 0x8d64, kHintHold = 0x8d65, kDoorTile = 0x8d66,
	kRockReply = 0x8d67, kFirstUpdate = 0x8d69, kGreetingPending = 0x8d6a, kDistance = 0x8d6b,
	kHintPhase = 0x8d6c, kHintSlots = 0x8db8, kCandidate = 0x8dbc, kChosenHint = 0x8dbd,
	kUnusedHints = 0x8dbe, kFilmTicks = 0x8f12, kWarningHigh = 0x900e, kWarningLow = 0x901e,
	kWarningTicks = 0x902e, kHintHigh = 0x903e, kHintLow = 0x9050, kHintTicks = 0x9062,
	kPeachTicks = 0x9098, kPronoun = 0x9474, kHiddenWords = 0x9d0a
};

enum FaceFields {
	kHelmet = 0x264, kFaceBearing = 0x33f, kFaceGap = 0x349, kEyes = 0x36a, kMouth = 0x36b,
	kGapThreshold = 0x377, kDepthThreshold = 0x378, kFaceItem = 0x3a8
};

enum FaceSpeech {
	kTooFar = 0x0da1, kPopcorn = 0x90cd, kEmptyBox = 0x9108, kTicket = 0x9129,
	kNothing = 0x9168, kNotHere = 0x9183, kAlreadyOpen = 0x91ae, kAlreadyClosed = 0x91c4,
	kDrewElephant = 0x91d9, kAlreadyDrawn = 0x91f0, kJoking = 0x9224, kCannotDraw = 0x923b,
	kBargain = 0x9256, kTaunt = 0x9285, kLudoAway = 0x92a3, kNoAnswer = 0x92be,
	kCallForRocks = 0x92d4, kNameRocks = 0x930b, kGiftRefused = 0x9381, kNoEffect = 0x93a7,
	kDoorReply = 0x9527, kElephantReply = 0x9544, kWhatElephant = 0x9572, kElephantAway = 0x95a7,
	kNoShears = 0x96ab, kShearsBroken = 0x96ca, kAlreadyBroken = 0x9706, kHomeMovie = 0x971e,
	kHelmetStuck = 0x974a, kNewHint = 0x9c7d, kRepeatHint = 0x9cc4, kKeepSecret = 0x9ce5
};

enum FaceRules {
	kFaceOffset = 32, kHintCount = 18, kHintSlotCount = 4, kHintMask = 31, kWarningMask = 15,
	kGreetingRange = 14, kResetRange = 28, kCenterRange = 4, kAddressRange = 20, kGiftRange = 21,
	kAppleGiftTicks = 4, kC64GiftTicks = 8,
	kProvokeRange = 24, kShears = 21, kActionTicks = 18, kOpenSound = 1, kCloseSound = 2,
	kClang = 9, kSnip = 11, kPeachEcho = 16, kFootfall = 24, kDrawing = 26, kFilmSound = 31,
	kSnap = 41, kPeachSound = 45, kPlankTone = 7, kPlankEffect = 49
};

} // namespace

void RoomScript::placeStoneFace() {
	const byte *ram = _sceneState.workRam;
	const uint view = READ_LE_UINT16(ram + SceneState::kViewOrigin + 1);
	_player.actors[kNpcActor].xHigh = ((view + kFaceOffset) >> 8) & ram[SceneState::kMapColumnMask];
}

bool RoomScript::initStoneFaces() {
	field(kFirstUpdate) = 0;
	_video.restoreWheelColors();
	if (!_wheel.openRoom(_record, _resident, kStoneFaces, _player.beggarHint,
						 &field(kHiddenWords), kStoneFacesEnd - kHiddenWords))
		return false;
	if (_player.playerSex)
		field(kPronoun) = kFemalePronoun;
	_sceneState.workRam[kDepthThreshold] = 5;
	_sceneState.workRam[kGapThreshold] = 10;
	for (int slot = kHintSlotCount - 1; slot >= 0; --slot) {
		byte &candidate = field(kCandidate);
		do {
			candidate = _player.stepSeed() & kHintMask;
		} while (candidate >= kHintCount || memchr(&field(kHintSlots), candidate, kHintSlotCount));
		field(kHintSlots + slot) = candidate;
	}
	return true;
}

bool RoomScript::warnPlayer() {
	const byte index = _player.stepSeed() & kWarningMask;
	field(kSpeechTicks) = field(kWarningTicks + index);
	return say((field(kWarningHigh + index) << 8) | field(kWarningLow + index), field(kWarningLow + index));
}

bool RoomScript::offerHint() {
	const byte slot = _player.stepSeed() & (kHintSlotCount - 1);
	field(kChosenHint) = field(kHintSlots + slot);
	const bool fresh = field(kUnusedHints + slot) & 0x80;
	if (_resident.appleRules)
		field(kCandidate) = slot;
	else if (fresh)
		++field(kUnusedHints + slot);
	field(kHintPhase) = 0;
	const byte duration = _resident.appleRules ? 7 : 14;
	field(kSpeechTicks) = fresh ? 2 * duration : duration;
	return say(fresh ? kNewHint : kRepeatHint, _resident.appleRules ? 0 : field(kSpeechTicks));
}

bool RoomScript::advanceHint() {
	_video.clearSpeechRows();
	byte &phase = field(kHintPhase);
	if (phase & 0x80)
		return true;
	if (phase) {
		field(kSpeechTicks) = _resident.appleRules ? 8 : 16;
		if (!say(kKeepSecret, field(kSpeechTicks)))
			return false;
		phase = 0xff;
		return true;
	}
	phase = 1;
	if (_resident.appleRules)
		field(kUnusedHints + field(kCandidate)) = 1;
	const byte index = field(kChosenHint);
	if (index >= kHintCount)
		return false;
	field(kSpeechTicks) = field(kHintHold) = field(kHintTicks + index);
	return say((field(kHintHigh + index) << 8) | field(kHintLow + index), field(kHintLow + index));
}

bool RoomScript::updateStoneFaces() {
	if ((field(kFirstUpdate) & 0x80) && !initStoneFaces())
		return false;
	if (_sceneState.workRam[SceneState::kPoseSteps + 1] == 3)
		effect(kFootfall);
	if (!(field(kPeachTicks) & 0x80)) {
		const byte previous = field(kPeachTicks)--;
		if (previous == 17 || previous == 14)
			effect(previous == 17 ? kPeachSound : kPeachEcho);
		if (!previous)
			return showCard(kPeachCard);
	}
	return finishFaceTick();
}

bool RoomScript::finishFaceTick() {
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
	const byte gap = ram[kFaceGap];
	const byte distance = field(kDistance) = gap & 0x80 ? byte(0 - gap) : gap;
	if (distance < kGreetingRange && (field(kGreetingPending) & 0x80)) {
		++field(kGreetingPending);
		if (!warnPlayer())
			return false;
	}
	byte &ticks = field(kSpeechTicks);
	if (distance >= kResetRange) {
		field(kGreetingPending) = 0xff;
		ticks = ram[kMouth] = 0;
		ram[kEyes] = 1;
		return true;
	}
	if (ticks) {
		ram[kMouth] ^= 1;
		if (!--ticks) {
			ram[kMouth] = 0;
			if (!(field(kHintHold) & 0x80)) {
				--field(kHintHold);
				++ticks;
			} else if (!advanceHint()) {
				return false;
			}
		}
	}
	byte bearing = ram[kFaceBearing];
	if (!bearing && distance >= kCenterRange)
		bearing = gap & 0x80 ? 2 : 6;
	ram[kEyes] = field(kEyePoses + bearing);
	return true;
}

bool RoomScript::stoneFaceCommand(uint16 entry) {
	byte *ram = _sceneState.workRam;
	const bool map = ram[SceneState::kSceneSetup] & 0x80;
	switch (entry) {
	case kOfferGift:
		if (!withinRange(kGiftRange))
			return say(kTooFar);
		field(kSpeechTicks) = _resident.appleRules ? kAppleGiftTicks : kC64GiftTicks;
		return say(kGiftRefused, field(kSpeechTicks));
	case kAddressWall:
		return withinRange(kAddressRange) ? warnPlayer() : say(kTooFar);
	case kProvokeWall:
		return withinRange(kProvokeRange) ? offerHint() : say(kTooFar);
	case kAskDoor:
	case kCongratulateDoor:
	case kAdumbrateDoor:
	case kCloseDoor:
	case kHitDoor:
	case kOpenDoor:
	case kManicureDoor: {
		Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
		SceneState::ActorTile tile;
		const ResidentVideo::GuardResult result = _video.checkTerrain(hook, &tile);
		if (result != ResidentVideo::kAllowed)
			return result == ResidentVideo::kRefused;
		if (entry == kOpenDoor || entry == kCloseDoor) {
			const bool open = entry == kOpenDoor;
			field(kDoorTile) = tile.tile;
			const byte replacement = _sceneState.sceneMap[(open ? kOpeningTiles : kClosingTiles) + tile.tile];
			if (replacement == tile.tile)
				return say(open ? kAlreadyOpen : kAlreadyClosed);
			_sceneState.changeSceneTile(tile.cell, replacement);
			effect(open ? kOpenSound : kCloseSound);
			return true;
		}
		break;
	}
	}
	switch (entry) {
	case kEatTicket:
		return removeItem() && say(kTicket, 12);
	case kEatPopcorn:
		if (_player.popcornEaten & 0x80)
			return say(kEmptyBox, 2);
		_player.popcornEaten = 0xff;
		return say(kPopcorn, 2);
	case kAskDoor:
		return say(kNoEffect, 6);
	case kHitDoor:
		return say(kNoEffect);
	case kCallJareth:
		return say(map ? kTaunt : kBargain);
	case kCallLudo:
		return say(_player.bogNpcState & 0x80 ? kNoAnswer : kLudoAway);
	case kCallRocks: {
		const byte old = field(kRockReply);
		field(kRockReply) ^= 1;
		return say(old ? kNameRocks : kCallForRocks);
	}
	case kCallElephant:
		return say(_player.elephantDrawn ? kElephantAway : kWhatElephant);
	case kCongratulateDoor:
		return say(kDoorReply);
	case kCongratulateElephant:
		return say(_player.elephantDrawn ? kElephantReply : kWhatElephant);
	case kAdumbrateElephant:
		if (_player.elephantDrawn)
			return say(kAlreadyDrawn);
		_player.elephantDrawn = 1;
		effect(kDrawing);
		return say(kDrewElephant);
	case kAdumbrateJareth:
		return !_audio || _audio->startResidentSong();
	case kAdumbrateDoor:
	case kAdumbrateOther: {
		const byte old = _player.wallDrawing;
		_player.wallDrawing = old ^ 1;
		return say(old ? kCannotDraw : kJoking);
	}
	case kTakeItem: {
		Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
		SceneState::ActorTile tile;
		if (!_sceneState.readActorTile(hook, tile))
			return false;
		return tile.terrain & 0x80 ? collectItem(0) : say(kNothing);
	}
	case kUseCamcorder:
		_player.camcorderState = 0;
		ram[kFaceItem] = 0;
		field(kFilmTicks) = kActionTicks;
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
		if (entry == kManicureOther || entry == kUseShears)
			return say(entry == kUseShears ? kNoEffect : kNotHere);
		_player.damagedShears = 0xff;
		effect(kSnap);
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
		field(kPeachTicks) = kActionTicks;
		return removeItem();
	case kApplyPerfume:
		return applyPerfume();
	case kUseRuleBook:
		if (map)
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
