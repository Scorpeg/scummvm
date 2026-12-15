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
enum HandsData {
	kTileY = 0x52,
	kRise = 0x218,
	kRiseHigh = 0x21c,
	kHead = 0x264,
	kFallSpeed = 0x2bf,
	kMargin = 0x342,
	kTerrain = 0x344,
	kExitTile = 0x345,
	kExitScene = 0x346,
	kGesture = 0x356,
	kFirstPart = 0x35a,
	kSecondPart = 0x35b,
	kLeftPart = 0x35d,
	kRightPart = 0x35e,
	kLastPart = 0x35f,
	kShiftY = 0x37c,
	kCamera = 0x3a8,
	kVariant = 0x16e,
	kDestination = 0x17e,
	kArrival = 0x18e,
	kSpeaking = 0x8e9f,
	kPreviousPose = 0x8ea0,
	kRockReply = 0x8ea1,
	kNextPose = 0x8ea3,
	kFirstTick = 0x8ea4,
	kQuestion = 0x8ea5,
	kClips = 0x8ea6,
	kFilmReply = 0x8ea7,
	kFirstTrim = 0x8ea8,
	kReplyTicks = 0x8eaa,
	kPraise = 0x8eab,
	kInsult = 0x8eac,
	kHeadTicks = 0x8ead,
	kHandPose = 0x8eae,
	kGreeting = 0x8eaf,
	kDurations = 0x9061,
	kReplyHigh = 0x9066,
	kReplyLow = 0x906b,
	kFilmTicks = 0x907a,
	kPeachTicks = 0x92e4,
	kHiddenWords = 0x9d12,
	kBackdrop = 0x9d1c,
	kFloorInk = 0x9dbe,
	kGift = 0x8f41,
	kTicket = 0x8f8a,
	kPopcorn = 0x8f97,
	kCallJareth = 0x8fb2,
	kCallRocks = 0x8fc5,
	kCallElephant = 0x8fdd,
	kPraiseElephant = 0x8ff0,
	kDrawElephant = 0x9003,
	kDrawJareth = 0x901e,
	kDrawWall = 0x9022,
	kAskWall = 0x903d,
	kCallWall = 0x9070,
	kFilm = 0x907b,
	kUseShears = 0x90d5,
	kManicureWall = 0x90e2,
	kManicureRocks = 0x9167,
	kManicureOther = 0x917d,
	kPraiseWall = 0x9187,
	kProvokeWall = 0x920a,
	kOpenWall = 0x9271,
	kHelmet = 0x92ae,
	kTime = 0x92e1,
	kPeach = 0x92e5,
	kPerfume = 0x9304,
	kLoad = 0x9307,
	kSave = 0x930a,
	kSpeak = 0x9e17,
	kEatPopcorn = 0x9322,
	kEmptyBox = 0x935d,
	kEatTicket = 0x937e,
	kNoEffect = 0x93da,
	kElephantAppears = 0x9405,
	kAlreadyDrawn = 0x941c,
	kDrawFirst = 0x942f,
	kDrawAgain = 0x944c,
	kDrawPronoun = 0x9433,
	kCallFromPit = 0x9491,
	kCallFromHands = 0x94c0,
	kRocksFirst = 0x951f,
	kRocksNext = 0x9556,
	kBlocked = 0x95ce,
	kNerdPronoun = 0x966a,
	kWellDone = 0x96ed,
	kNoElephant = 0x971b,
	kHereElephant = 0x9750,
	kNoShears = 0x9855,
	kBreakShears = 0x9874,
	kBrokenShears = 0x98b0,
	kWearingHelmet = 0x98c8,
	kFilmFirst = 0x98e2,
	kFilmNext = 0x98fb,
	kCallReply = 0x9bb7,
	kNeedShears = 0x9ca3,
	kWallReply = 0x9cde,
	kCannotEat = 0x9cee,
	kRefuseHelp = 0x9e7a,
	kSaveWord = 0x9e8f,
	kReleased = 0x9ebc,
	kShears = 21,
	kVariantMask = 0x60,
	kHandsCell = 1,
	kFloorStart = 640,
	kFloorCells = 160,
	kFloorColor = 11,
	kEscapeX = 156,
	kFallingAction = 10,
	kDescentStop = 27,
	kLiftLimit = 128,
	kPitStart = 128,
	kPitEnd = 160,
	kShearsPenalty = 8,
	kFilmDuration = 18
};

enum HandGesture {
	kRest = 4,
	kTalk = 8,
	kRaise = 9,
	kLower = 10,
	kCatch = 11,
	kLift = 12,
	kDrop = 13
};
static const uint16 kPraiseReplies[] = {0x9a5b, 0x9a73, 0x9a7e, 0x9a91, 0x9aa6, 0x9ab8,
										0x9ac3, 0x9adb, 0x9aed, 0x9afb, 0x9b1d};
static const uint16 kGiftReplies[] = {0x9b2a, 0x9b38, 0x9b46, 0x9b5b, 0x9b6b, 0x9b7e, 0x9b95, 0x9ba0};
static const uint16 kAngryReplies[] = {0x99d4, 0x99e5, 0x99f1, 0x99fe, 0x9a0c, 0x9a2d, 0x9a3d, 0x9a46};
static const uint16 kTrimReplies[] = {0x9bd6, 0x9bf0, 0x9c07, 0x9c29, 0x9c45, 0x9c62, 0x9c74};
} // namespace

void RoomScript::moveHands() {
	byte *ram = _video.workRam;
	if (!(ram[ResidentVideo::kSceneSetup] & 0x80))
		return;
	byte &tile = _video.sceneMap[kHandsCell], &rise = ram[kRise], &row = ram[kTileY];
	byte &action = ram[ResidentVideo::kActorAction];
	byte next = ram[kGesture];
	if (next == kRaise || next == kLift) {
		if (next == kLift) {
			rise += 4;
			if (rise >= kLiftLimit) {
				const byte selector = _video.sceneMap[kVariant];
				byte offset = 0;
				if (selector == 1)
					offset = _player.get(kNameSum) & kVariantMask;
				else if (selector == 2)
					offset = _player.get(kGameVariant) & kVariantMask;
				else if (selector)
					offset = _player.stepSeed() & kVariantMask;
				_player.requestScene(_video.sceneMap[kArrival + offset], _video.sceneMap[kDestination + offset]);
				action = 0;
				return;
			}
		}
		if (++row >= 16)
			row = 0;
		next = tile + 1;
		if (next >= 4)
			next = 0;
	} else if (next == kCatch || next == kLower) {
		if (next == kCatch) {
			rise -= 3;
			action = kFallingAction;
			if (rise < kDescentStop) {
				ram[kGesture] = kRest;
				action = 0;
			}
		}
		if (--row >= 16)
			row = 15;
		next = tile - 1;
		if (next >= 4)
			next = 3;
	} else if (next == kTalk) {
		next = tile == 5 ? 6 : 5;
	} else if (next == kDrop) {
		if (--row >= 16)
			row = 15;
		action = kFallingAction;
		next = kRest;
		if (tile == kRest)
			ram[kShiftY] = 1;
		const byte speed = ++ram[kFallSpeed];
		if (rise < speed)
			--ram[kRiseHigh];
		rise -= speed;
		if (rise >= kPitStart && rise < kPitEnd && (ram[kRiseHigh] & 0x80)) {
			ram[ResidentVideo::kSceneSetup] = rise = ram[kRiseHigh] = action = ram[kFallSpeed] = 0;
		}
	}
	if (tile != next)
		_player.set(kRequestedScene, 0);
	tile = next;
}

bool RoomScript::touchHands(byte) {
	byte *ram = _video.workRam;
	if (field(kFloorInk) & 0x80) {
		field(kFloorInk) = kFloorColor;
		memset(_video.cellColors + kFloorStart, kFloorColor, kFloorCells);
		ram[kExitScene] = kAlphAndRalph;
		ram[kExitTile] = 2;
		return true;
	}
	ram[kTerrain] = 0;
	const byte depth = _player.get(kPlayerDepth);
	if (!(ram[ResidentVideo::kSceneSetup] & 0x80) && depth >= 8 && depth < 24 && frontActorX() >= kEscapeX &&
		(ram[ResidentVideo::kDepthMotion] & 0x80)) {
		effect(14);
		ram[ResidentVideo::kDepthMotion] = 0;
	}
	return true;
}

byte RoomScript::turnHand(byte pose) {
	if (!pose)
		++pose;
	field(kPreviousPose) = pose;
	if (!(_player.stepSeed() & 1)) {
		++pose;
		while (pose >= 5) {
			pose -= 2;
			if (pose & 0x80)
				break;
		}
	} else if (!--pose)
		return 2;
	return pose;
}

void RoomScript::animateHands() {
	byte *ram = _video.workRam;
	ram[kLeftPart] = ram[kRightPart] = 3;
	byte &ticks = field(kHeadTicks);
	if ((ram[kHead] & 0x80) && !(ticks & 0x80) && !--ticks) {
		const byte roll = _player.stepSeed() & 31;
		ram[kLastPart] = roll < 15 ? 1 : 4;
		ticks = roll | 7;
	}
	byte &pose = field(kHandPose);
	pose = turnHand(pose);
	if (pose != 2 && pose != 4)
		ram[kFirstPart] = pose;
	ram[kSecondPart] = turnHand(ram[kSecondPart]);
}

byte RoomScript::handMargin() {
	byte roll;
	do {
		roll = _player.stepSeed() & 15;
	} while (roll >= 14);
	return _video.workRam[kMargin] = roll + 11;
}

bool RoomScript::handsReply(uint16 text) {
	return say(text, handMargin());
}

bool RoomScript::askHands() {
	if (!(_video.workRam[ResidentVideo::kSceneSetup] & 0x80))
		return say(kBlocked);
	const byte question = field(kQuestion)++;
	if (question >= 4)
		field(kQuestion) = 0;
	field(kSpeaking) = field(kDurations + question);
	return say((field(kReplyHigh + question) << 8) | field(kReplyLow + question), 21);
}

bool RoomScript::congratulateHands() {
	if (!(_video.workRam[ResidentVideo::kSceneSetup] & 0x80))
		return say(kBlocked);
	if (field(kPraise) & 0x80) {
		field(kPraise) = field(kSpeaking) = 0;
		field(kReplyTicks) = 39;
		field(kNextPose) = kLift;
		_video.workRam[kGesture] = kRaise;
	}
	byte reply;
	do {
		reply = _player.stepSeed() & 15;
	} while (reply >= ARRAYSIZE(kPraiseReplies));
	return handsReply(kPraiseReplies[reply]);
}

bool RoomScript::provokeHands() {
	if (!(_video.workRam[ResidentVideo::kSceneSetup] & 0x80))
		return say(kBlocked);
	if (field(kInsult) & 0x80) {
		field(kInsult) = field(kSpeaking) = 0;
		field(kReplyTicks) = 31;
		field(kNextPose) = kDrop;
		_video.workRam[kGesture] = kLower;
	}
	return handsReply(kAngryReplies[_player.stepSeed() & 7]);
}

bool RoomScript::updateHands() {
	byte *ram = _video.workRam;
	if (field(kFirstTick) & 0x80) {
		field(kFirstTick) = 0;
		_video.restoreWheelColors();
		if (!_wheel.openRoom(_record, _resident, kWallOfHands, _player.get(kBeggarHint), &field(kHiddenWords), kBackdrop - kHiddenWords))
			return false;
		if (_player.get(kPlayerSex))
			field(kDrawPronoun) = field(kNerdPronoun) = kFemalePronoun;
		animateHands();
	}
	if (!(ram[ResidentVideo::kSceneSetup] & 0x80) && (ram[ResidentVideo::kDepthMotion] & 0x80) && ram[ResidentVideo::kPoseSteps + 1] == 3)
		effect(24);
	if (!(field(kPeachTicks) & 0x80)) {
		const byte prior = field(kPeachTicks)--;
		if (prior == 17 || prior == 14)
			effect(prior == 17 ? 45 : 16);
		if (!prior)
			return showCard(kPeachCard);
	}
	return finishHandsTick();
}

bool RoomScript::finishHandsTick() {
	byte *ram = _video.workRam;
	if (!(field(kFilmTicks) & 0x80)) {
		const byte prior = field(kFilmTicks)--;
		if (!prior) {
			--ram[kCamera];
			const byte reply = field(kFilmReply);
			field(kFilmReply) ^= 1;
			if (!handsReply(reply ? kFilmNext : kFilmFirst))
				return false;
		} else if (prior == 16)
			effect(31);
	}
	handMargin();
	if (!ram[ResidentVideo::kActorAction]) {
		if (ram[ResidentVideo::kSceneSetup] & 0x80)
			animateHands();
		if (field(kGreeting) & 0x80) {
			++field(kGreeting);
			if (!askHands())
				return false;
		}
	}
	byte &gesture = ram[kGesture], &ticks = field(kReplyTicks);
	if (field(kSpeaking)) {
		if (!ram[kTileY] || ram[kTileY] >= 14) {
			gesture = kTalk;
			if (!--field(kSpeaking)) {
				gesture = field(kNextPose);
				ticks = 0;
				_video.clearSpeechRows();
			}
		} else if (gesture < kTalk)
			gesture = kLower;
		return true;
	}
	if (ticks && !--ticks)
		gesture = field(kNextPose);
	if (!(field(kPraise) & 0x80) && (ticks & 7) == 7 && !congratulateHands())
		return false;
	if (!(field(kInsult) & 0x80)) {
		if (ticks == 30)
			effect(18);
		ram[kLastPart] = 3;
		ram[kLeftPart] = (ticks & 1) ? 0 : 3;
		ram[kRightPart] = (ticks & 1) ? 4 : 3;
		if ((ticks & 7) == 7 && !provokeHands())
			return false;
	}
	if (gesture == kRaise)
		ram[kLastPart] = 2;
	if (gesture == kLift || gesture == kDrop)
		memset(ram + kFirstPart, 0, kLastPart - kFirstPart + 1);
	return true;
}

bool RoomScript::trimHands(uint16 entry) {
	const bool wall = entry == kUseShears || entry == kManicureWall;
	if (entry == kUseShears && (field(kFirstTrim) & 0x80))
		field(kFirstTrim) = field(kClips) = 0;
	if (wall && !(_video.workRam[ResidentVideo::kSceneSetup] & 0x80))
		return say(kBlocked);
	if (_resident.program[kWheelBase - kResidentBase + kInventoryOffset + kShears] & 0x80) {
		if (!wall)
			return say(kNoShears);
		field(kSpeaking) = 20;
		return say(kNeedShears, 21);
	}
	if (_player.get(kDamagedShears) & 0x80)
		return say(kBrokenShears);
	effect(11);
	if (entry == kManicureRocks) {
		_player.set(kDamagedShears, 0xff);
		effect(41);
		return say(kBreakShears, 2);
	}
	if (!wall)
		return say(kNoEffect);
	const byte clips = ++field(kClips);
	if (!clips)
		return false;
	if (clips == kShearsPenalty)
		return showCard(kHourLostCard);
	if (clips > kShearsPenalty) {
		_video.workRam[kGesture] = field(kNextPose) = kLift;
		return handsReply(kTrimReplies[0]);
	}
	_video.workRam[kGesture] = kRaise;
	field(kNextPose) = kRest;
	field(kReplyTicks) = 16;
	return handsReply(kTrimReplies[clips - 1]);
}

bool RoomScript::handsCommand(uint16 entry) {
	byte *ram = _video.workRam;
	const bool held = ram[ResidentVideo::kSceneSetup] & 0x80;
	switch (entry) {
	case kGift:
		return removeItem() && handsReply(kGiftReplies[_player.stepSeed() & 7]);
	case kTicket:
		return removeItem() && say(kEatTicket, 12);
	case kPopcorn:
		if (_player.get(kPopcornEaten) & 0x80)
			return say(kEmptyBox, 2);
		_player.set(kPopcornEaten, 0xff);
		return say(kEatPopcorn, 2);
	case kCallJareth:
		return say(held ? kCallFromHands : kCallFromPit);
	case kCallRocks: {
		const byte reply = field(kRockReply);
		field(kRockReply) ^= 1;
		return say(reply ? kRocksNext : kRocksFirst);
	}
	case kCallElephant:
		return say(_player.get(kElephantDrawn) ? kHereElephant : kNoElephant);
	case kPraiseElephant:
		return say(_player.get(kElephantDrawn) ? kWellDone : kNoElephant);
	case kDrawElephant:
		if (_player.get(kElephantDrawn))
			return say(kAlreadyDrawn);
		_player.set(kElephantDrawn, 1);
		effect(26);
		return say(kElephantAppears);
	case kDrawJareth:
		return !_audio || _audio->startResidentSong();
	case kDrawWall: {
		if (!held)
			return say(kBlocked);
		const byte drawing = _player.get(kWallDrawing);
		_player.set(kWallDrawing, drawing ^ 1);
		return handsReply(drawing ? kDrawAgain : kDrawFirst);
	}
	case kAskWall:
		return askHands();
	case kCallWall:
		return held ? handsReply(kCallReply) : say(kBlocked);
	case kFilm:
		_player.set(kCamcorderState, 0);
		ram[kCamera] = 0;
		field(kFilmTicks) = kFilmDuration;
		return true;
	case kUseShears:
	case kManicureWall:
	case kManicureRocks:
	case kManicureOther:
		return trimHands(entry);
	case kPraiseWall:
		return congratulateHands();
	case kProvokeWall:
		return provokeHands();
	case kOpenWall:
		if (!held)
			return say(kBlocked);
		if (!handsReply(kWallReply))
			return false;
		ram[kGesture] = field(kNextPose) = kDrop;
		return true;
	case kHelmet:
		if (!(ram[kHead] & 0x80))
			return say(kWearingHelmet);
		ram[kHead] = 0;
		effect(9);
		return true;
	case kTime:
		return tellTime();
	case kPeach:
		if (held)
			return say(kCannotEat);
		ram[ResidentVideo::kPoseRamp] = 0;
		field(kPeachTicks) = 18;
		return removeItem();
	case kPerfume:
		return applyPerfume();
	case kLoad:
	case kSave:
		slotAction = entry == kLoad ? kReadSlot : kWriteSlot;
		return true;
	case kSpeak:
		return speakPassword(kRefuseHelp, kSaveWord, kReleased);
	default:
		return false;
	}
}

} // namespace Labyrinth
