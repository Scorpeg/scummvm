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

#include "labyrinth/room_script.h"
#include "labyrinth/score.h"

namespace Labyrinth {

namespace {

enum OuterHedgeCommand {
	kOfferOther = 0x8eea,
	kEatTicket = 0x8ef8,
	kEatPopcorn = 0x8f05,
	kAskDoor = 0x8f20,
	kCallJareth = 0x8f2d,
	kCallRocks = 0x8f55,
	kCallElephant = 0x8f9e,
	kCongratulateElephant = 0x8fb3,
	kAdumbrateElephant = 0x8fcb,
	kAdumbrateJareth = 0x8fe8,
	kAdumbrateDoor = 0x8fec,
	kAdumbrateOther = 0x8fef,
	kHitDoor = 0x900c,
	kOpenDoor = 0x9018,
	kTakeItem = 0x9058,
	kUseCamcorder = 0x90a2,
	kManicureDoor = 0x9168,
	kManicureWall = 0x9170,
	kCutSurface = 0x9181,
	kManicureOther = 0x9186,
	kCallLudo = 0x918b,
	kAskLudo = 0x91df,
	kHitLudo = 0x91fb,
	kInsultLudo = 0x9232,
	kManicureLudo = 0x923e,
	kUseHelmet = 0x9273,
	kUsePlank = 0x92b6,
	kTellTime = 0x92bf,
	kEatPeach = 0x92c3,
	kApplyPerfume = 0x92d6,
	kUseRuleBook = 0x92dc,
	kLoadGame = 0x92df,
	kSaveGame = 0x92e2
};

enum OuterHedgeData {
	kSpeechTicks = 0x8ceb,
	kFirstUpdate = 0x8cef,
	kLudoDistance = 0x8cf0,
	kRockDistance = 0x8cf7,
	kRockStep = 0x8cf8,
	kFilmTicks = 0x90a1,
	kTrimTicks = 0x9103,
	kTrimAction = 0x9104,
	kTrimPoses = 0x9105,
	kPeachTicks = 0x92c2,
	kPronoun = 0x96e2,
	kHiddenWords = 0x9bfc,
	kDoorTile = 0x8cea,
	kRockReply = 0x8cec,
	kHitCount = 0x8ced,
	kScentDelay = 0x8cf1,
	kLudoAbsent = 0x8cf2,
	kRockState = 0x8cf3,
	kCallTicks = 0x8cf4,
	kLudoModeState = 0x8cf5,
	kWarnedAboutScent = 0x8cf6,
	kIdleParts = 0x8eb0,
	kNearDirections = 0x8eb6,
	kFarDirections = 0x8ebf,
	kHitReplyHigh = 0x922a,
	kHitReplyLow = 0x922e
};

enum OuterHedgeFields {
	kHelmet = 0x264, kLudoStep = 0x2a8, kLudoHeading = 0x33b, kLudoBearing = 0x33f,
	kLudoGap = 0x349, kRockGap = 0x34a, kOtherIdleParts = 0x36a, kGapThreshold = 0x377,
	kDepthThreshold = 0x378, kHeadPose = 0x3a7, kFaceItem = 0x3a8
};

enum OuterHedgeSpeech {
	kTooFar = 0x0da1, kPopcorn = 0x92fa, kEmptyBox = 0x9335, kTicket = 0x9356,
	kNothing = 0x9395, kNotHere = 0x93b0, kAlreadyOpen = 0x93db, kDrewElephant = 0x9406,
	kAlreadyDrawn = 0x941d, kJoking = 0x9458, kCannotDraw = 0x946f, kBargain = 0x9484,
	kTaunt = 0x94b3, kWhereLudo = 0x94d1, kHereRocks = 0x9501, kNameRocks = 0x9538,
	kGiftReply = 0x959b, kNoEffect = 0x95c1, kElephantReply = 0x97a7, kWhatElephant = 0x97d5,
	kElephantAway = 0x980a, kNoShears = 0x990e, kHomeMovie = 0x992d, kShearsBroken = 0x9959,
	kAlreadyBroken = 0x9995, kHelmetStuck = 0x99ad, kVines = 0x99de, kGardening = 0x99fa,
	kNotClose = 0x9a16, kCallingLudo = 0x9a29, kTrimLudo = 0x9a39, kInsultReply = 0x9a4a,
	kOutOfReach = 0x9a61, kScentWarning = 0x9a77, kAlreadyHere = 0x9a85, kGreeting = 0x9a9b,
	kScentRefusal = 0x9aa8, kRockComing = 0x9ad9, kRockFilm = 0x9b2d, kRockTooFar = 0x9b5b,
	kEnoughRocks = 0x9b74, kRockPresent = 0x9b93, kTakeRocks = 0x9bbd, kRockLimit = 0x9bd7
};

enum OuterHedgeRules {
	kLudoActor = 2, kRockActor = 3, kRockSpawnGap = 128, kRightSector = 14,
	kRockDepth = 20, kRockReach = 10, kRockFilmRange = 21, kRockItem = 19, kShears = 21,
	kIdleCount = 6, kApproaching = 1, kAvoiding = 2, kFollowRange = 15, kGreetingRange = 25,
	kScentRange = 30, kSpeechRange = 28, kTrimReach = 24, kActionTicks = 18, kCallLength = 20,
	kTrimDoor = 1, kTrimHedge, kTrimRocks, kTrimOther
};

enum OuterHedgeSounds {
	kClang = 9, kSnip = 11, kPeachEcho = 16, kOpenVines = 23, kPlayerStep = 24,
	kLudoFootfall = 25, kDrawing = 26, kRockCall = 29, kFilmSound = 31, kBreakShears = 41,
	kPeachSound = 45, kRollSound = 48, kPlankTone = 7, kPlankEffect = 49
};

}

bool RoomScript::ludoReply(uint16 text, byte ticks) {
	field(kSpeechTicks) = ticks;
	return say(text, ticks);
}

bool RoomScript::warnAboutScent() {
	field(kWarnedAboutScent) = 4;
	return ludoReply(kScentWarning, 4);
}

void RoomScript::setLudoPose() {
	byte *ram = _video.workRam;
	memcpy(ram + kOtherIdleParts, &field(kIdleParts), kIdleCount);
	const uint table = _player.get(kNpcDepth) < 21 ? kNearDirections : kFarDirections;
	ram[kLudoHeading] = field(table + ram[kLudoBearing]);
}

void RoomScript::moveRock() {
	if (field(kRockDistance) < kRockReach) {
		field(kRockState) = 0;
		if (_audio)
			_audio->stopSong();
		return;
	}
	const int8 step = field(kRockStep);
	const uint16 x = (_player.actorByte(kPlayerXLow, kRockActor) | (_player.actorByte(kPlayerXHigh, kRockActor) << 8)) + step;
	_player.setActorByte(kPlayerXLow, kRockActor, byte(x));
	_player.setActorByte(kPlayerXHigh, kRockActor, x >> 8);
	byte &mode = _video.workRam[ResidentVideo::kActorModes + kRockActor];
	if (step < 0) {
		if (--mode < 2)
			mode = 4;
	} else if (++mode >= 5) {
		mode = 2;
	}
	if (mode == 2)
		effect(kRollSound);
}

bool RoomScript::moveLudo() {
	byte *ram = _video.workRam;
	byte &heading = ram[kLudoHeading];
	byte &pose = ram[ResidentVideo::kNpcIdleAction];
	byte &mode = field(kLudoModeState);
	const byte distance = field(kLudoDistance);
	if (field(kLudoAbsent) & 0x80) {
		if (mode == kApproaching) {
			heading = ram[kLudoBearing];
			if (distance < kGreetingRange) {
				field(kLudoAbsent) = mode = 0;
				return ludoReply(kGreeting, 6);
			}
		}
		return true;
	}
	if (!(field(kScentDelay) & 0x80) && !--field(kScentDelay)) {
		setLudoPose();
		mode = kAvoiding;
		return warnAboutScent();
	}
	if (mode == kAvoiding) {
		if (distance < kScentRange) {
			setLudoPose();
			return field(kWarnedAboutScent) || warnAboutScent();
		}
		field(kWarnedAboutScent) = heading = 0;
		if (!--field(kSpeechTicks))
			_video.clearSpeechRows();
		return true;
	}
	byte &ticks = field(kCallTicks);
	if (!(ticks & 0x80)) {
		if (ticks == 15)
			effect(kRockCall);
		heading = 0;
		if (--ticks & 0x80)
			return true;
		pose = ticks >= 8 ? 5 : 6;
		if (ticks != 4)
			return true;
		if (!(field(kRockState) & 0x80))
			return say(kNoEffect);
		effect(kRollSound);
		field(kRockState) = 1;
		ram[ResidentVideo::kActorModes + kRockActor] = 2;
		_player.setActorByte(kPlayerDepth, kRockActor, kRockDepth);
		_player.setActorByte(kDepthHigh, kRockActor, 0);
		const bool right = _player.get(kPlayerXHigh) >= kRightSector;
		field(kRockStep) = right ? 2 : -2;
		const uint16 x = (_player.get(kPlayerXLow) | (_player.get(kPlayerXHigh) << 8)) + (right ? -kRockSpawnGap : kRockSpawnGap);
		_player.setActorByte(kPlayerXLow, kRockActor, byte(x));
		_player.setActorByte(kPlayerXHigh, kRockActor, x >> 8);
		return say(kRockComing);
	}
	if (field(kSpeechTicks)) {
		pose = 1;
		heading = 0;
		if (!--field(kSpeechTicks)) {
			pose = 0;
			_video.clearSpeechRows();
		}
	} else {
		heading = ram[kLudoBearing];
		if (distance < kFollowRange)
			pose = heading = 0;
	}
	return true;
}

bool RoomScript::updateOuterHedge() {
	byte *ram = _video.workRam;
	if (field(kFirstUpdate) & 0x80) {
		field(kFirstUpdate) = 0;
		_video.restoreWheelColors();
		if (!_wheel.openRoom(_record, _resident, _player.get(kCurrentScene), _player.get(kBeggarHint),
							 &field(kHiddenWords), kOuterHedgeEnd - kHiddenWords))
			return false;
		if (_player.get(kPlayerSex))
			field(kPronoun) = kFemalePronoun;
		ram[ResidentVideo::kActorModes + kLudoActor] = 0xff;
		++ram[ResidentVideo::kSpriteRequest];
		ram[kDepthThreshold] = 5;
		ram[kGapThreshold] = 7;
	}
	if (ram[kLudoStep] == 1)
		effect(kLudoFootfall);
	else if (ram[ResidentVideo::kPoseSteps + 1] == 3)
		effect(kPlayerStep);
	if (!(field(kPeachTicks) & 0x80)) {
		const byte previous = field(kPeachTicks)--;
		if (previous == 17 || previous == 14)
			effect(previous == 17 ? kPeachSound : kPeachEcho);
		if (!previous)
			return showCard(kPeachCard);
	}
	return finishOuterHedgeTick();
}

bool RoomScript::finishOuterHedgeTick() {
	byte *ram = _video.workRam;
	if (!(field(kFilmTicks) & 0x80)) {
		const byte previous = field(kFilmTicks)--;
		if (!previous) {
			--ram[kFaceItem];
			const bool filmed = !(field(kRockState) & 0x80) && field(kRockDistance) < kRockFilmRange;
			_player.set(kCamcorderState, filmed ? 1 : 0);
			if (!say(filmed ? kRockFilm : kHomeMovie))
				return false;
		} else if (previous == 16) {
			effect(kFilmSound);
		}
	}
	if (!(field(kTrimTicks) & 0x80) && !trimOuterHedge())
		return false;
	field(kLudoDistance) = ABS(int(int8(ram[kLudoGap])));
	if (!(field(kRockState) & 0x80)) {
		_video.senseActor(kRockActor);
		field(kRockDistance) = ABS(int(int8(ram[kRockGap])));
	}
	if (field(kRockState) == 1)
		moveRock();
	return !(_player.get(kBogNpcState) & 0x80) || moveLudo();
}

bool RoomScript::cutHedgeDoor(bool cut) {
	Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
	ResidentVideo::ActorTile tile;
	const ResidentVideo::GuardResult result = _video.checkTerrain(hook, &tile);
	if (result != ResidentVideo::kAllowed)
		return result == ResidentVideo::kRefused;
	field(kDoorTile) = tile.tile;
	const byte replacement = _video.sceneMap[kOpeningTiles + tile.tile];
	if (replacement == tile.tile)
		return say(kAlreadyOpen);
	if (!cut)
		return say(kVines);
	_video.changeSceneTile(tile.cell, replacement);
	effect(kOpenVines);
	return true;
}

bool RoomScript::startHedgeTrim(byte action) {
	field(kTrimAction) = action;
	if (_wheel.itemCount(kShears) & 0x80)
		return say(kNoShears);
	if (_player.get(kDamagedShears) & 0x80)
		return say(kAlreadyBroken);
	field(kTrimTicks) = 7;
	return true;
}

bool RoomScript::trimOuterHedge() {
	const byte previous = field(kTrimTicks)--;
	_video.workRam[kHeadPose] = field(kTrimPoses + previous);
	if (previous == 3)
		effect(kSnip);
	if (previous != 1)
		return true;
	switch (field(kTrimAction)) {
	case kTrimDoor:
		return _player.get(kPlayerDepth) < kTrimReach ? say(kNotClose) : cutHedgeDoor(true);
	case kTrimHedge:
		return say(kGardening);
	case kTrimRocks:
		_player.set(kDamagedShears, 0xff);
		effect(kBreakShears);
		return say(kShearsBroken);
	case kTrimOther:
		return say(kNotHere);
	default:
		return true;
	}
}

bool RoomScript::outerHedgeCommand(uint16 entry) {
	byte *ram = _video.workRam;
	const bool map = ram[ResidentVideo::kSceneSetup] & 0x80;
	Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
	if (entry == kAskDoor || entry == kAdumbrateDoor || entry == kHitDoor || entry == kManicureDoor) {
		const ResidentVideo::GuardResult result = _video.checkTerrain(hook);
		if (result != ResidentVideo::kAllowed)
			return result == ResidentVideo::kRefused;
	}
	if (entry == kAskLudo || entry == kHitLudo || entry == kInsultLudo || entry == kManicureLudo) {
		if (field(kLudoAbsent))
			return say(_player.get(kBogNpcState) ? kNotHere : kWhereLudo);
		if (field(kLudoDistance) >= kSpeechRange && !say(kOutOfReach))
			return false;
	}
	switch (entry) {
	case kOfferOther:
		return withinRange(21) ? ludoReply(kGiftReply, 6) : say(kTooFar);
	case kEatTicket:
		return removeItem() && say(kTicket, 12);
	case kEatPopcorn:
		if (_player.get(kPopcornEaten) & 0x80)
			return say(kEmptyBox, 2);
		_player.set(kPopcornEaten, 0xff);
		return say(kPopcorn, 2);
	case kAskDoor:
	case kHitDoor:
		return say(kNoEffect, entry == kAskDoor ? 6 : 5);
	case kCallJareth:
		return say(map ? kTaunt : kBargain);
	case kCallRocks: {
		if (field(kLudoAbsent) & 0x80) {
			const byte old = field(kRockReply);
			field(kRockReply) ^= 1;
			return say(old ? kNameRocks : kHereRocks);
		}
		if (_player.get(kAvatarInkOverride))
			return warnAboutScent();
		if (!(field(kRockState) & 0x80))
			return say(kRockPresent);
		const byte count = _wheel.itemCount(kRockItem);
		if (!(count & 0x80) && count >= 8)
			return say(kEnoughRocks);
		field(kCallTicks) = kCallLength;
		return true;
	}
	case kCallElephant:
		return say(_player.get(kElephantDrawn) ? kElephantAway : kWhatElephant, 4);
	case kCongratulateElephant:
		_player.raiseScore();
		return say(_player.get(kElephantDrawn) ? kElephantReply : kWhatElephant, 4);
	case kAdumbrateElephant:
		if (_player.get(kElephantDrawn))
			return say(kAlreadyDrawn, 6);
		_player.set(kElephantDrawn, 1);
		effect(kDrawing);
		return say(kDrewElephant, 6);
	case kAdumbrateJareth:
		return !_audio || _audio->startResidentSong();
	case kAdumbrateDoor:
	case kAdumbrateOther: {
		const byte old = _player.get(kWallDrawing);
		_player.set(kWallDrawing, old ^ 1);
		return say(old ? kCannotDraw : kJoking, 6);
	}
	case kOpenDoor:
		return cutHedgeDoor(false);
	case kTakeItem: {
		if (field(kRockState) & 0x80)
			return say(kNothing);
		if (field(kRockDistance) > kRockReach)
			return say(kRockTooFar);
		field(kRockState) = ram[ResidentVideo::kActorModes + kRockActor] = 0xff;
		if (_audio)
			_audio->stopSong();
		const byte count = _wheel.itemCount(kRockItem);
		if (!_wheel.addItems(_resident, kRockItem, 3))
			return false;
		_message = kRockCard;
		return _video.beginCustomCard(*_overlay, !(count & 0x80) && count >= 6 ? kRockLimit : kTakeRocks, false);
	}
	case kUseCamcorder:
		ram[kFaceItem] = 0;
		field(kFilmTicks) = kActionTicks;
		return true;
	case kManicureDoor:
		return startHedgeTrim(kTrimDoor);
	case kManicureWall: {
		ResidentVideo::ActorTile tile;
		return _video.readActorTile(hook, tile) && startHedgeTrim(tile.tile ? kTrimDoor : kTrimHedge);
	}
	case kCutSurface:
		return startHedgeTrim(kTrimRocks);
	case kManicureOther:
		return startHedgeTrim(kTrimOther);
	case kCallLudo: {
		if (!(_player.get(kBogNpcState) & 0x80))
			return say(kWhereLudo);
		if (!field(kLudoModeState))
			return say(kAlreadyHere);
		if (_player.get(kAvatarInkOverride))
			return field(kLudoAbsent) ? say(kScentRefusal) : warnAboutScent();
		const byte sector = MAX<int>(0, int8(_player.get(kPlayerXHigh)));
		_player.set(kNpcXHigh, sector < 8 ? sector + 3 : sector - 3);
		ram[ResidentVideo::kActorModes + kLudoActor] = 0;
		field(kLudoModeState) = kApproaching;
		return say(kCallingLudo);
	}
	case kAskLudo:
		return ludoReply(kGreeting, 6);
	case kHitLudo: {
		if (field(kLudoDistance) >= kFollowRange)
			return say(kNoEffect);
		const byte index = MIN<byte>(++field(kHitCount), 3);
		field(kHitCount) = index;
		return ludoReply((field(kHitReplyHigh + index) << 8) | field(kHitReplyLow + index), 8);
	}
	case kInsultLudo:
		return ludoReply(kInsultReply, 4);
	case kManicureLudo:
		return ludoReply(kTrimLudo, 8);
	case kUseHelmet:
		if (!(ram[kHelmet] & 0x80))
			return say(kHelmetStuck, 6);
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
		ram[ResidentVideo::kPoseRamp] = 0;
		field(kPeachTicks) = kActionTicks;
		return removeItem();
	case kApplyPerfume:
		if (!applyPerfume())
			return false;
		if (!field(kLudoAbsent) && _player.get(kAvatarInkOverride))
			field(kScentDelay) = 20;
		return true;
	case kUseRuleBook:
		if (map)
			_message = kPenaltyCard;
		return _video.loseTenMinutes();
	case kLoadGame:
	case kSaveGame:
		slotAction = entry == kLoadGame ? kReadSlot : kWriteSlot;
		return true;
	default:
		return false;
	}
}

}
