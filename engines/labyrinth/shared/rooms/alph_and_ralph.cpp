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

enum GuardData {
	kLookTable = 0x8cc9,
	kRockReply = 0x8efe,
	kScratch = 0x8eff,
	kAlphTicks = 0x8f01,
	kRalphTicks = 0x8f02,
	kFirstUpdate = 0x8f03,
	kQuestions = 0x8f04,
	kSpeaker = 0x8f05,
	kTrapSide = 0x8f06,
	kLiar = 0x8f07,
	kAskedAlph = 0x8f08,
	kLastAnswer = 0x8f0a,
	kCanComment = 0x8f0b,
	kOffended = 0x8f0c,
	kFatal = 0x8f0d,
	kCommentDepth = 0x8f0e,
	kExitDepth = 0x8f0f,
	kFallTicks = 0x8f10,
	kLookPose = 0x8f11,
	kMouth = 0x8f12,
	kOpenBalance = 0x8f13,
	kGreeted = 0x8f14,
	kEarlyReplies = 0x8ffe,
	kSecondReplies = 0x9052,
	kThirdReplies = 0x907f,
	kFinalReplies = 0x90b9,
	kFilmTicks = 0x9155,
	kPeachTicks = 0x9357,
	kGreetingName = 0x9f2e,
	kHiddenWords = 0x9f84,
	kInk = 0x341,
	kMargin = 0x342,
	kBearing = 0x33f,
	kCamera = 0x3a8,
	kHead = 0x264,
	kShears = 21,
	kRequiredDoors = 15,
	kLastPass = 4,
	kClosedDoorLimit = 25,
	kTrapDepth = 40,
	kLaterCommentDepth = 54,
	kLaterExitDepth = 64,
	kSafeDoorTile = 2,
	kTrapDoorTile = 3,
	kFallDuration = 9,
	kExitSeconds = 4,
	kCorridorEntry = 7,
	kFallingSeconds = 10,
	kSilenceSeconds = 3,
	kLastWordsSeconds = 5,
	kGreetingRange = 25,
	kTalkingRange = 30,
	kSpeakingTicks = 12,
	kLeftDoor = 1,
	kRightDoor = 3,
	kAlph = 0,
	kRalph = 1
};

enum GuardCommand {
	kAskAlph = 0x8fa8,
	kAskRalph = 0x8fae,
	kCallAlph = 0x90c3,
	kCallRalph = 0x90cc,
	kPraiseAlph = 0x90e5,
	kPraiseRalph = 0x90eb,
	kHitAlph = 0x913f,
	kHitRalph = 0x9145,
	kFilm = 0x9156,
	kManicureDoor = 0x91a3,
	kCutSurface = 0x91a6,
	kManicureAlph = 0x91bc,
	kManicureRalph = 0x91c5,
	kManicureOther = 0x91d2,
	kUseShears = 0x91de,
	kGift = 0x91ea,
	kEatTicket = 0x91fa,
	kEatPopcorn = 0x9206,
	kAskDoor = 0x9220,
	kCallRocks = 0x922c,
	kPraiseDoor = 0x9246,
	kDrawJareth = 0x9252,
	kDrawDoor = 0x9256,
	kDrawWall = 0x9259,
	kCloseDoor = 0x9273,
	kHitDoor = 0x92a7,
	kOpenDoor = 0x92b3,
	kUseHelmet = 0x931f,
	kTime = 0x9354,
	kEatPeach = 0x9358,
	kPerfume = 0x936b,
	kLoad = 0x936e,
	kSave = 0x9371
};

enum GuardSpeech {
	kWorstPopcorn = 0x9447,
	kEmptyBox = 0x9482,
	kMeal = 0x94a3,
	kNotHere = 0x94ee,
	kAlreadyOpen = 0x9519,
	kAlreadyClosed = 0x952f,
	kJoking = 0x9544,
	kCannotDraw = 0x955b,
	kRocksFirst = 0x95be,
	kRocksNext = 0x95f5,
	kNoThanks = 0x9653,
	kNothing = 0x9679,
	kHere = 0x97b1,
	kComeHere = 0x97d7,
	kWoodenStare = 0x9838,
	kNoShears = 0x9942,
	kBreakShears = 0x9961,
	kBrokenShears = 0x999d,
	kFilmReply = 0x99b5,
	kHelmetStuck = 0x99e1,
	kImAlph = 0x99fb,
	kImRalph = 0x9a06,
	kOneDoor = 0x9a11,
	kNotSure = 0x9a6a,
	kFigureOut = 0x9abd,
	kSilent = 0x9b1d,
	kWhyTell = 0x9bb4,
	kDoorThanksText = 0x9c28,
	kGaveAway = 0x9c69,
	kHowSolved = 0x9c9a,
	kLieWell = 0x9d2c,
	kTruth = 0x9d52,
	kTooSoon = 0x9d78,
	kFickle = 0x9d9c,
	kWelcome = 0x9db4,
	kRevealedLie = 0x9dc9,
	kRevealedTruth = 0x9e10,
	kRetort = 0x9e58,
	kEndless = 0x9e68,
	kNotEndless = 0x9e97,
	kDontClose = 0x9eba,
	kNoDoor = 0x9ed8,
	kHelloAlph = 0x9eee,
	kHelloRalph = 0x9f08,
	kHelloAgain = 0x9f22,
	kLost = 0x9f44
};
static const uint16 kPronouns[] = {0x973a, 0x9bd2, 0x9c80, 0x9ca6, 0x9de2, 0x9e29};
static const uint16 kSkippedGlyphs[] = {0x9be2, 0x9c81, 0x9e33};
enum {
	kGenderSpace = 0x9e0e,
	kBlinkRight = 0x80
};

} // namespace

void RoomScript::selectGuard() {
	byte *ram = _sceneState.workRam;
	const byte high = ram[SceneState::kViewOrigin + 2];
	const bool ralph = high ? high < 32 : ram[SceneState::kViewOrigin + 1] >= 32;
	if (ralph == bool(_player.actors[kNpcActor].xHigh))
		return;
	_player.actors[kNpcActor].xHigh = ralph;
	ram[SceneState::kActorInks + 2] = ralph ? 6 : 2;
	++ram[SceneState::kSpriteRequest];
}

bool RoomScript::initGuards() {
	field(kFirstUpdate) = 0;
	_video.restoreWheelColors();
	if (!_wheel.openRoom(_record, _resident, kAlphAndRalph, _player.beggarHint, &field(kHiddenWords), kAlphAndRalphEnd - kHiddenWords))
		return false;
	field(kTrapSide) = _player.stepSeed() & 1;
	field(kLiar) = _player.stepSeed() & 1;
	if (_player.guardPassCount >= 2) {
		field(kCommentDepth) = kLaterCommentDepth;
		field(kExitDepth) = kLaterExitDepth;
	}
	if (_player.openDoorCount < kRequiredDoors)
		_player.doorThanks = 0xff;
	if (_player.playerSex) {
		for (auto a : kPronouns)
			field(a) = kFemalePronoun;
		for (auto a : kSkippedGlyphs)
			field(a) = '@';
		field(kGenderSpace) = ' ';
	}
	byte length = 0;
	while (length < 20 && _player.playerName[length]) {
		field(kGreetingName + length) = _player.playerName[length];
		++length;
	}
	field(kGreetingName + length++) = '.';
	field(kScratch) = length + 13;
	field(kHelloAgain) = 34 - field(kScratch);
	field(kGreetingName + length) = 0;
	return true;
}

void RoomScript::setSpeaker(byte guard) {
	byte *ram = _sceneState.workRam;
	ram[kInk] = guard ? 7 : 5;
	ram[kMargin] = guard ? 32 : (ram[SceneState::kPlayerCell] == kLeftDoor ? 6 : 0);
	field(guard ? kRalphTicks : kAlphTicks) = kSpeakingTicks;
}

bool RoomScript::guardSpeech(uint16 text) { return say(text, _sceneState.workRam[kMargin]); }

bool RoomScript::askGuard() {
	if (field(kOffended) & 0x80)
		return guardSpeech(kSilent);
	const byte doors = _player.openDoorCount;
	const byte pass = _player.guardPassCount;
	byte &count = field(kQuestions);
	if (doors >= kRequiredDoors) {
		if (_player.doorThanks & 0x80) {
			_player.doorThanks = doors;
			return guardSpeech(kDoorThanksText);
		}
		if (pass == 1) {
			++count;
			if (count == 1)
				return guardSpeech(kOneDoor);
			--count;
			return guardSpeech(field(kOpenBalance) ? kFigureOut : kNotSure);
		}
	}
	byte index = count++;
	uint table = kEarlyReplies;
	uint width = 3;
	if (doors < kRequiredDoors) {
		if (index >= 2)
			count = 2;
	} else if (pass == 2 || pass == 3) {
		table = pass == 2 ? kSecondReplies : kThirdReplies;
		width = 4;
		if (index >= 2) {
			count = 2;
			field(kLastAnswer) = field(kSpeaker);
			if (field(kSpeaker) == field(kTrapSide))
				++index;
		}
	} else {
		table = kFinalReplies;
		width = 5;
		if (index >= 3) {
			count = 3;
			field(kAskedAlph + field(kSpeaker)) = 1;
			if (field(kLiar) == field(kTrapSide))
				++index;
		}
	}
	return guardSpeech((field(table + index) << 8) | field(table + width + index));
}

bool RoomScript::talkToGuard(uint16 entry, byte guard) {
	const bool far = npcDistance() >= kTalkingRange;
	if (far && !say(kNotHere, 4))
		return false;
	const byte nearby = far ? 0xff : _player.actors[kNpcActor].xHigh;
	if (entry == kGift) {
		field(far && _resident.appleRules ? kEarlyReplies + 5 : kAlphTicks + nearby) = 3;
		return guardSpeech(kNoThanks);
	}
	if (entry == kCallAlph || entry == kCallRalph) {
		setSpeaker(guard);
		return guardSpeech(nearby == guard ? kHere : kComeHere);
	}
	if (nearby & 0x80)
		return true;
	setSpeaker(nearby);
	if (nearby != guard)
		return guardSpeech(nearby ? kImRalph : kImAlph);
	field(kSpeaker) = guard;
	switch (entry) {
	case kAskAlph:
	case kAskRalph:
		return askGuard();
	case kManicureAlph:
	case kManicureRalph:
		return guardShears(entry);
	case kHitAlph:
	case kHitRalph:
		if (!guardSpeech(kRetort))
			return false;
		field(kOffended) = 0xff;
		return true;
	default:
		if (field(kOffended) & 0x80) {
			field(kOffended) = 0;
			return guardSpeech(kFickle);
		}
		if (_player.guardPassCount != kLastPass)
			return guardSpeech(kWelcome);
		if (!field(kAskedAlph + guard))
			return guardSpeech(kTooSoon);
		field(kLastAnswer) = guard;
		return guardSpeech(guard == field(kLiar) ? kLieWell : kTruth);
	}
}

bool RoomScript::guardShears(uint16 entry) {
	if (_resident.program[kWheelBase - kResidentBase + kInventoryOffset + kShears] & 0x80)
		return say(kNoShears, 4);
	if (_player.damagedShears & 0x80)
		return say(kBrokenShears, 4);
	effect(11);
	switch (entry) {
	case kManicureDoor:
	case kCutSurface:
		_player.damagedShears = 0xff;
		effect(41);
		return say(kBreakShears, 2);
	case kManicureOther:
		return say(kNotHere, 9);
	case kUseShears:
		return say(kNothing, 6);
	default:
		return guardSpeech(kNoThanks);
	}
}

bool RoomScript::guardDoor(uint16 entry) {
	Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
	SceneState::ActorTile tile;
	if (entry != kDrawWall) {
		if (!_sceneState.readActorTile(hook, tile))
			return false;
		if (!tile.terrain)
			return say(kNoDoor, 6);
	}
	switch (entry) {
	case kManicureDoor:
		return guardShears(entry);
	case kAskDoor:
		return say(kNothing, 6);
	case kHitDoor:
		return say(kNothing, 5);
	case kPraiseDoor:
		return say(kWoodenStare, 4);
	case kDrawDoor:
	case kDrawWall: {
		const byte drawing = _player.wallDrawing;
		_player.wallDrawing = drawing ^ 1;
		return say(drawing ? kCannotDraw : kJoking, 6);
	}
	case kCloseDoor: {
		field(kScratch) = tile.tile;
		if (_player.actors[kPlayerActor].depth >= kClosedDoorLimit)
			return say(kDontClose, 6);
		const byte closed = _sceneState.sceneMap[kClosingTiles + tile.tile];
		if (closed == tile.tile)
			return say(kAlreadyClosed);
		--field(kOpenBalance);
		_sceneState.changeSceneTile(tile.cell, closed);
		effect(2);
		return true;
	}
	case kOpenDoor: {
		const auto depth = _video.checkDepth();
		if (depth != ResidentVideo::kAllowed)
			return depth == ResidentVideo::kRefused;
		field(kScratch) = tile.tile;
		byte opened = _sceneState.sceneMap[kOpeningTiles + tile.tile];
		if (opened == tile.tile)
			return say(kAlreadyOpen);
		if (_player.guardPassCount == 1) {
			++field(kOpenBalance);
			opened = ((tile.cell == kLeftDoor) == !field(kTrapSide)) ? kTrapDoorTile : kSafeDoorTile;
		}
		_sceneState.changeSceneTile(tile.cell, opened);
		effect(1);
		return true;
	}
	default:
		return false;
	}
}

bool RoomScript::guardCommand(uint16 entry) {
	byte *ram = _sceneState.workRam;
	switch (entry) {
	case kAskAlph:
	case kHitAlph:
	case kPraiseAlph:
	case kCallAlph:
	case kManicureAlph:
	case kGift:
		return talkToGuard(entry, kAlph);
	case kAskRalph:
	case kHitRalph:
	case kPraiseRalph:
	case kCallRalph:
	case kManicureRalph:
		return talkToGuard(entry, kRalph);
	case kCutSurface:
	case kManicureOther:
	case kUseShears:
		return guardShears(entry);
	case kAskDoor:
	case kHitDoor:
	case kDrawDoor:
	case kDrawWall:
	case kCloseDoor:
	case kOpenDoor:
	case kManicureDoor:
	case kPraiseDoor:
		return guardDoor(entry);
	case kFilm:
		_player.camcorderState = 0;
		ram[kCamera] = 0;
		field(kFilmTicks) = 18;
		return true;
	case kEatTicket:
		return removeItem() && say(kMeal);
	case kEatPopcorn:
		if (_player.popcornEaten & 0x80)
			return say(kEmptyBox, 2);
		_player.popcornEaten = 0xff;
		return say(kWorstPopcorn, 2);
	case kCallRocks: {
		const byte reply = field(kRockReply);
		field(kRockReply) ^= 1;
		return say(reply ? kRocksNext : kRocksFirst, 4);
	}
	case kDrawJareth:
		return !_audio || _audio->startResidentSong();
	case kUseHelmet:
		if (!(ram[kHead] & 0x80))
			return say(kHelmetStuck, 6);
		ram[kHead] = 0;
		effect(9);
		return true;
	case kTime:
		return tellTime();
	case kEatPeach:
		ram[SceneState::kPoseRamp] = 0;
		field(kPeachTicks) = 18;
		return removeItem();
	case kPerfume:
		return applyPerfume();
	case kLoad:
	case kSave:
		_slotAction = entry == kLoad ? kReadSlot : kWriteSlot;
		return true;
	default:
		return false;
	}
}

void RoomScript::animateGuard() {
	byte *ram = _sceneState.workRam;
	byte &pose = ram[SceneState::kNpcIdleAction];
	byte &look = field(kLookPose);
	for (byte guard = kAlph; guard <= kRalph; ++guard) {
		byte &ticks = field(kAlphTicks + guard);
		if (!ticks)
			continue;
		if (!--ticks)
			_video.clearSpeechRows();
		if (bool(_player.actors[kNpcActor].xHigh) == bool(guard)) {
			field(kMouth) ^= 1;
			pose = field(kMouth) ? 8 : 4;
			return;
		}
		pose = 4;
	}
	if (ram[SceneState::kPlayerCell] == 2) {
		pose = look = 4;
		return;
	}
	const byte bearing = ram[kBearing];
	const byte target = field(kLookTable + bearing);
	const byte roll = _player.stepSeed();
	if (target == look) {
		if (!bearing || bearing == 4) {
			const byte blink = roll & 0xdf;
			if (!blink || blink == kBlinkRight) {
				pose = blink ? 10 : 9;
				return;
			}
		} else if (!(roll & 63)) {
			--look;
		} else if ((roll & 63) == 1) {
			++look;
		}
	} else if (!(roll & 7)) {
		if (target < look)
			--look;
		else
			++look;
	}
	if (!look)
		look = 1;
	if (look >= 8)
		look = 7;
	pose = look;
}

bool RoomScript::updateGuards() {
	if ((field(kFirstUpdate) & 0x80) && !initGuards())
		return false;
	byte *ram = _sceneState.workRam;
	if ((ram[SceneState::kDepthMotion] & 0x80) && ram[SceneState::kPoseSteps + 1] == 3)
		effect(24);
	if (!(field(kPeachTicks) & 0x80)) {
		const byte prior = field(kPeachTicks)--;
		if (prior == 17 || prior == 14)
			effect(prior == 17 ? 45 : 16);
		if (!prior)
			return showCard(kPeachCard);
	}
	return finishGuardTick();
}

bool RoomScript::finishGuardTick() {
	byte *ram = _sceneState.workRam;
	if (!(field(kFilmTicks) & 0x80)) {
		const byte prior = field(kFilmTicks)--;
		if (!prior) {
			--ram[kCamera];
			if (!say(kFilmReply, 4))
				return false;
		} else if (prior == 16) {
			effect(31);
		}
	}
	const byte cell = ram[SceneState::kPlayerCell];
	const byte pass = _player.guardPassCount;
	if ((field(kGreeted) & 0x80) && npcDistance() < kGreetingRange && (cell == kLeftDoor || cell == kRightDoor)) {
		field(kGreeted) = cell;
		setSpeaker(cell == kLeftDoor ? kAlph : kRalph);
		if (!guardSpeech(pass >= 2 ? kHelloAgain : (cell == kLeftDoor ? kHelloAlph : kHelloRalph)))
			return false;
	}
	animateGuard();
	if (!(field(kFallTicks) & 0x80)) {
		const byte prior = field(kFallTicks)--;
		if (prior == 8 || prior == 6) {
			effect(prior == 8 ? 1 : 13);
			return true;
		}
		if (field(kFallTicks))
			return true;
		if (field(kFatal)) {
			if (_audio && !_resident.appleRules)
				_audio->playDirectEffect(18);
			if (!say(kEndless, 6))
				return false;
			if (_audio && _resident.appleRules)
				_audio->playDirectEffect(18);
			_tunnel = kFalling;
			_sceneState.startRoomDelay(_resident.appleRules ? 1 : kFallingSeconds);
		} else {
			effect(14);
			_tunnel = kSafeExit;
			_sceneState.startRoomDelay(kExitSeconds);
		}
		return true;
	}
	const byte depth = _player.actors[kPlayerActor].depth;
	if (depth < kTrapDepth) {
		field(kCanComment) = 0xff;
	} else if ((cell == kLeftDoor) == !field(kTrapSide)) {
		ram[SceneState::kDepthMotion] = 0;
		field(kFatal) = 1;
		effect(1);
		field(kFallTicks) = kFallDuration;
		return true;
	}
	if ((field(kCanComment) & 0x80) && depth >= field(kCommentDepth)) {
		uint16 reply = kHowSolved;
		const byte answer = field(kLastAnswer);
		if (!(answer & 0x80)) {
			field(kSpeaker) = answer ^ 1;
			switch (pass) {
			case 2:
				reply = kWhyTell;
				break;
			case 3:
				reply = kGaveAway;
				break;
			case kLastPass:
				reply = answer == field(kLiar) ? kRevealedLie : kRevealedTruth;
				break;
			default:
				return false;
			}
		}
		setSpeaker(field(kSpeaker));
		if (!guardSpeech(reply))
			return false;
		field(kCanComment) = 0;
	}
	if (depth >= field(kExitDepth)) {
		ram[SceneState::kDepthMotion] = field(kFatal) = 0;
		field(kFallTicks) = kFallDuration;
	}
	return true;
}

bool RoomScript::advanceTunnel() {
	switch (_tunnel) {
	case kSafeExit: {
		_sceneState.workRam[SceneState::kQueuedScene] = _resident.hasWallOfHands ? kWallOfHands : kStoneCorridor;
		if (!_resident.hasWallOfHands)
			_player.entryMode = kCorridorEntry;
		const byte next = _player.guardPassCount + 1;
		_player.guardPassCount = next > kLastPass ? byte(kLastPass) : next;
		break;
	}
	case kFalling:
		if (!_resident.appleRules)
			effect(16);
		_video.clearSpeechRows();
		_sceneState.startRoomDelay(_resident.appleRules ? 1 : kSilenceSeconds);
		_tunnel = kSilence;
		return true;
	case kSilence:
		if (!say(kNotEndless, 2))
			return false;
		_sceneState.startRoomDelay(kLastWordsSeconds);
		_tunnel = kLastWords;
		return true;
	case kLastWords:
		_player.gameOutcome = 1;
		_message = kTunnelCard;
		if (!_video.beginCustomCard(*_overlay, kLost, true))
			return false;
		break;
	default:
		return false;
	}
	_tunnel = kNoTunnel;
	return true;
}

} // namespace Labyrinth
