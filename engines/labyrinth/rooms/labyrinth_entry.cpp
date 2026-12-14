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

#include "common/endian.h"

#include "labyrinth/score.h"

namespace Labyrinth {

namespace {

enum LabyrinthData {
	kIgnoredCalls = 0x8d85,
	kSpeakingTicks = 0x8d86,
	kRockReply = 0x8d87,
	kHoggleMode = 0x8d88,
	kFirstUpdate = 0x8d89,
	kFirstGreeting = 0x8d8a,
	kAskSequence = 0x8f15,
	kGiftsReceived = 0x8f16,
	kFilmTicks = 0x900c,
	kPeachTicks = 0x9072,
	kPronoun = 0x942f,
	kHiddenWords = 0x98c1,
	kTerrain = 0xb0,
	kHeadPart = 0x264,
	kHoggleStep = 0x2a8,
	kHoggleSpeed = 0x337,
	kHoggleDirection = 0x33b,
	kPlayerBearing = 0x33f,
	kHoggleGap = 0x349,
	kTrackingGap = 0x377,
	kHoldingCamera = 0x3a8,
	kDoorTerrain = 10
};

enum LabyrinthCommand {
	kInsultHoggle = 0x8db1,
	kHitHoggle = 0x8dd1,
	kGiveCup = 0x8df1,
	kOfferOther = 0x8e11,
	kGiveHelmet = 0x8e22,
	kGivePopcorn = 0x8e36,
	kGiveItem = 0x8e59,
	kEatTicket = 0x8e7e,
	kEatPopcorn = 0x8e8a,
	kAskHoggle = 0x8ea4,
	kAddressDoor = 0x8f0b,
	kCallHoggle = 0x8f17,
	kCallRocks = 0x8f45,
	kCallElephant = 0x8f5d,
	kPraiseElephant = 0x8f70,
	kPraiseHoggle = 0x8f83,
	kDrawElephant = 0x8fa1,
	kDrawJareth = 0x8fbc,
	kDrawDoor = 0x8fc0,
	kDrawWall = 0x8fc3,
	kOpenDoor = 0x8fdb,
	kOpenWall = 0x8fe1,
	kTakeItem = 0x8ff5,
	kUseCamcorder = 0x900d,
	kUseHelmet = 0x9050,
	kTellTime = 0x906f,
	kEatPeach = 0x9073,
	kUsePerfume = 0x9086,
	kRestoreGame = 0x9089,
	kSaveGame = 0x908c
};

enum LabyrinthSpeech {
	kBadPopcorn = 0x90a4,
	kEmptyBox = 0x90df,
	kTastyTicket = 0x9100,
	kAlreadyOpen = 0x916c,
	kDrewElephant = 0x9182,
	kAlreadyDrawn = 0x9199,
	kMustBeJoking = 0x91c2,
	kCannotDraw = 0x91d9,
	kHereRocks = 0x923c,
	kNameTheRocks = 0x9273,
	kThankYou = 0x92c5,
	kThanksForBox = 0x92d8,
	kNotHungry = 0x9311,
	kNoThanks = 0x9324,
	kNoEffect = 0x934a,
	kWhyHitMe = 0x935e,
	kRefusesCall = 0x947f,
	kComing = 0x94a2,
	kAlreadyHere = 0x94b1,
	kWhatDoYouWant = 0x94d7,
	kDistrustPraise = 0x94ec,
	kAcceptPraise = 0x9523,
	kElephantPleased = 0x9572,
	kGoodbye = 0x95a0,
	kNoElephant = 0x95cf,
	kElephantAbsent = 0x9604,
	kGraffitiHint = 0x96b6,
	kWordsHint = 0x96f4,
	kNoWayOut = 0x9737,
	kNeverReachCenter = 0x9776,
	kJarRiddle = 0x979f,
	kHomeMovie = 0x9826,
	kIntroduction = 0x9852,
	kNoDoor = 0x9891,
	kHelmetStuck = 0x98a7,
	kCannotHear = 0x0d8f,
	kTooFar = 0x0da1
};

static const uint16 kRiddleAnswers[] = {kNoWayOut, kNeverReachCenter, kJarRiddle, kNeverReachCenter};

} // namespace

bool RoomScript::openWheel() {
	_video.restoreWheelColors();
	return _wheel.openRoom(_record, _resident, _player.get(kCurrentScene), _player.get(kBeggarHint),
						   &field(kHiddenWords), kLabyrinthEnd - kHiddenWords);
}

bool RoomScript::updateLabyrinth() {
	byte *ram = _video.workRam;
	if (field(kFirstUpdate) & 0x80) {
		field(kFirstUpdate) = 0;
		if (!openWheel())
			return false;
		if (_player.get(kPlayerSex))
			field(kPronoun) = kFemalePronoun;
		ram[kTrackingGap] = 10;
		ram[kTrackingGap + 1] = 5;
	}
	if (ram[kHoggleStep] == 1)
		effect(25);
	else if (ram[ResidentVideo::kPoseSteps + 1] == 3)
		effect(24);
	if (!(field(kPeachTicks) & 0x80)) {
		const byte previous = field(kPeachTicks)--;
		if (previous == 17 || previous == 14)
			effect(previous == 17 ? 45 : 16);
		if (!previous)
			return showCard(kPeachCard);
	}
	return finishUpdate();
}

bool RoomScript::finishLabyrinthTick() {
	byte *ram = _video.workRam;
	if (!(field(kFilmTicks) & 0x80)) {
		const byte previous = field(kFilmTicks)--;
		if (!previous) {
			--ram[kHoldingCamera];
			if (!say(kHomeMovie))
				return false;
		} else if (previous == 16)
			effect(31);
	}
	if (field(kFirstGreeting) & 0x80) {
		const byte distance = npcDistance();
		if (distance < 20) {
			field(kFirstGreeting) = distance;
			field(kSpeakingTicks) = 28;
			if (!say(kIntroduction, 28))
				return false;
		}
	}
	ram[kHoggleSpeed] = 20;
	if (field(kSpeakingTicks)) {
		if (--field(kSpeakingTicks)) {
			ram[ResidentVideo::kNpcIdleAction] = 1;
			ram[kHoggleDirection] = 0;
			return true;
		}
		_video.clearSpeechRows();
	}
	const byte mode = field(kHoggleMode);
	const byte gap = ram[kHoggleGap];
	const byte bearing = ram[kPlayerBearing];
	byte &direction = ram[kHoggleDirection];
	if (mode == 2) {
		const byte wanted = (gap & 0x80) ? 6 : 2;
		if (direction && direction != wanted) {
			ram[ResidentVideo::kNpcIdleAction] = 4;
			direction = 0;
		} else
			direction = wanted;
	} else if (mode == 1) {
		if (npcDistance() < 21) {
			direction = 0;
			field(kHoggleMode) = (_player.get(kHoggleGiftStatus) & 0x80) ? 0 : 7;
			field(kSpeakingTicks) = 5;
			return say(kWhatDoYouWant, 5);
		}
		direction = bearing < 4 ? 2 : 6;
	} else {
		direction = 0;
		byte pose = mode;
		if (int8(gap) < -10)
			pose = 6;
		else if (int8(gap) >= 10)
			pose = 5;
		if (bearing && bearing < 3)
			pose = 6;
		else if (bearing >= 6)
			pose = 5;
		ram[ResidentVideo::kNpcIdleAction] = pose;
	}
	return true;
}

bool RoomScript::acceptGift(uint16 text, byte margin) {
	if (!say(text, margin) || !removeItem())
		return false;
	_player.set(kHoggleGiftStatus, 0);
	field(kIgnoredCalls) = 0;
	field(kHoggleMode) = 7;
	field(kSpeakingTicks) = 8;
	++field(kGiftsReceived);
	return true;
}

bool RoomScript::labyrinthCommand(uint16 entry) {
	byte *ram = _video.workRam;
	switch (entry) {
	case kAskHoggle:
	case kInsultHoggle:
	case kHitHoggle:
	case kPraiseHoggle:
	case kOfferOther:
	case kGiveCup:
	case kGiveHelmet:
	case kGiveItem:
	case kGivePopcorn: {
		const bool talking = entry == kAskHoggle || entry == kHitHoggle || entry == kInsultHoggle || entry == kPraiseHoggle;
		const byte range = talking ? 37 : 32;
		if (!withinRange(range))
			return say(range == 37 ? kCannotHear : kTooFar);
		break;
	}
	default:
		break;
	}
	if ((entry == kDrawDoor || entry == kOpenDoor || entry == kAddressDoor) && ram[kTerrain] != kDoorTerrain)
		return say(kNoDoor);
	switch (entry) {
	case kInsultHoggle:
	case kHitHoggle:
	case kGiveCup:
		_player.set(kHoggleGiftStatus, 0xff);
		field(kIgnoredCalls) = entry == kGiveCup ? 1 : 4;
		field(kHoggleMode) = 2;
		field(kSpeakingTicks) = entry == kInsultHoggle ? 8 : 5;
		return say(entry == kInsultHoggle ? kGoodbye : (entry == kHitHoggle ? kWhyHitMe : kNoThanks), field(kSpeakingTicks));
	case kOfferOther:
		field(kSpeakingTicks) = 5;
		return say(kNoThanks);
	case kGiveHelmet:
		if (!(ram[kHeadPart] & 0x80))
			return say(kHelmetStuck);
		return acceptGift(kThankYou, ram[kHeadPart]);
	case kGiveItem:
		return acceptGift(kThankYou, npcDistance());
	case kGivePopcorn:
		if (_player.get(kPopcornEaten) & 0x80) {
			if (!acceptGift(kThanksForBox, _player.get(kPopcornEaten)))
				return false;
			field(kSpeakingTicks) = 22;
			return true;
		}
		field(kSpeakingTicks) = 8;
		return say(kNotHungry, 8);
	case kEatTicket:
		return removeItem() && say(kTastyTicket, 12);
	case kEatPopcorn:
		if (_player.get(kPopcornEaten) & 0x80)
			return say(kEmptyBox, 2);
		_player.set(kPopcornEaten, 0xff);
		return say(kBadPopcorn, 2);
	case kAskHoggle: {
		field(kSpeakingTicks) = 15;
		if (!_player.get(kHoggleGiftStatus))
			return say(field(kGiftsReceived) ? kGraffitiHint : kWordsHint);
		byte &index = field(kAskSequence);
		const uint16 answer = kRiddleAnswers[index & 3];
		index = (index + 1) & 3;
		return say(answer);
	}
	case kCallHoggle: {
		const byte distance = npcDistance();
		if (distance < 37) {
			field(kSpeakingTicks) = 12;
			return say(kAlreadyHere, 12);
		}
		if (field(kIgnoredCalls)) {
			--field(kIgnoredCalls);
			return say(kRefusesCall, field(kIgnoredCalls) + 1);
		}
		field(kHoggleMode) = 1;
		return say(kComing, 1);
	}
	case kPraiseHoggle: {
		field(kSpeakingTicks) = 10;
		const byte gift = _player.get(kHoggleGiftStatus);
		return say(gift ? kDistrustPraise : kAcceptPraise, gift);
	}
	case kCallRocks: {
		byte &reply = field(kRockReply);
		const uint16 text = reply ? kNameTheRocks : kHereRocks;
		reply ^= 1;
		return say(text);
	}
	case kCallElephant:
	case kPraiseElephant:
		if (!_player.get(kElephantDrawn))
			return say(kNoElephant);
		return say(entry == kCallElephant ? kElephantAbsent : kElephantPleased);
	case kDrawElephant:
		if (_player.get(kElephantDrawn))
			return say(kAlreadyDrawn);
		_player.set(kElephantDrawn, 1);
		effect(26);
		return say(kDrewElephant);
	case kDrawJareth:
		return !_audio || _audio->startResidentSong();
	case kDrawDoor:
	case kDrawWall: {
		const byte previous = _player.get(kWallDrawing);
		_player.set(kWallDrawing, previous ^ 1);
		return say(previous ? kCannotDraw : kMustBeJoking);
	}
	case kAddressDoor:
		return say(kNoEffect);
	case kOpenDoor:
		return say(kAlreadyOpen);
	case kOpenWall:
		return say(ram[kTerrain] == kDoorTerrain ? kAlreadyOpen : kNoEffect);
	case kUseCamcorder:
		_player.set(kCamcorderState, 0);
		ram[kHoldingCamera] = 0;
		field(kFilmTicks) = 18;
		return true;
	case kUseHelmet:
		if (!(ram[kHeadPart] & 0x80))
			return say(kHelmetStuck);
		ram[kHeadPart] = 0;
		effect(9);
		return true;
	case kEatPeach:
		ram[ResidentVideo::kPoseRamp] = 0;
		field(kPeachTicks) = 18;
		return removeItem();
	case kUsePerfume:
		return applyPerfume();
	case kTellTime:
		return tellTime();
	case kTakeItem:
		return takeItem();
	case kRestoreGame:
	case kSaveGame:
		slotAction = entry == kSaveGame ? kWriteSlot : kReadSlot;
		return true;
	default:
		return false;
	}
}

} // namespace Labyrinth
