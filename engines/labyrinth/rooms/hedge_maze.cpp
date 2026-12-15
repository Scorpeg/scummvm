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

enum HedgeData {
	kDoorTile = 0x8cc1,
	kRockReply = 0x8cc2,
	kFirstUpdate = 0x8cc5,
	kThreat = 0x8cc6,
	kFilmTicks = 0x904d,
	kTrimTicks = 0x909a,
	kTrimAction = 0x909b,
	kTrimPoses = 0x909c,
	kPeachTicks = 0x91ac,
	kPronoun = 0x9581,
	kHiddenWords = 0x99eb,
	kPause = 0x99f6,
	kRetreat = 0x99f7,
	kStun = 0x99f8,
	kStagger = 0x99f9,
	kGoblinKind = 0x99fa,
	kFloorInk = 0x9c89,
	kFloorStart = 0x280,
	kHeadPose = 0x3a7,
	kHelmet = 0x264,
	kGoblinHead = 0x266,
	kGoblinStep = 0x2a8,
	kGoblinSpeed = 0x337,
	kHookTerrain = 0x344,
	kExitTile = 0x345,
	kExitScene = 0x346,
	kRequestedKind = 0x354,
	kHookCount = 0x355,
	kHorizontalThreshold = 0x377,
	kDepthThreshold = 0x378,
	kHoldingCamera = 0x3a8
};

enum HedgeCommand {
	kOfferCup = 0x8cff,
	kOfferOther = 0x8d0e,
	kOfferGoods = 0x8d1b,
	kOfferRock = 0x8d46,
	kOfferPeach = 0x8d73,
	kOfferPopcorn = 0x8d85,
	kEatTicket = 0x8db2,
	kEatPopcorn = 0x8dbf,
	kAskGoblin = 0x8dda,
	kAddressDoor = 0x8de7,
	kCallGoblin = 0x8df4,
	kCallJareth = 0x8e11,
	kCallRocks = 0x8e27,
	kCallElephant = 0x8e44,
	kPraiseElephant = 0x8e59,
	kDrawElephant = 0x8e71,
	kDrawJareth = 0x8e8e,
	kDrawDoor = 0x8e92,
	kDrawWall = 0x8e95,
	kDrawGoblin = 0x8eb2,
	kPraiseGoblin = 0x8ecf,
	kHitDoor = 0x8f0f,
	kHitGoblin = 0x8f1b,
	kOpenDoor = 0x8f7b,
	kInsultGoblin = 0x8fbb,
	kTakeItem = 0x900b,
	kUseCamcorder = 0x904e,
	kManicureDoor = 0x90ff,
	kCutSurface = 0x9107,
	kCutRocks = 0x9118,
	kManicureOther = 0x911d,
	kUseHelmet = 0x9122,
	kTime = 0x91a9,
	kEatPeach = 0x91ad,
	kPerfume = 0x91c0,
	kLoadGame = 0x91c3,
	kSaveGame = 0x91c6,
	kSpeakPassword = 0x9cda
};

enum HedgeSpeech {
	kTooFar = 0x0da1,
	kCannotHear = 0x0d8f,
	kTastyPopcorn = 0x91de,
	kEmptyBox = 0x9219,
	kTastyTicket = 0x923a,
	kNothingToTake = 0x9279,
	kNotHere = 0x9294,
	kAlreadyOpen = 0x92bf,
	kDrewElephant = 0x92ea,
	kAlreadyDrawn = 0x9301,
	kJoking = 0x9330,
	kCannotDraw = 0x9347,
	kJarethBargain = 0x935c,
	kJarethTaunt = 0x938b,
	kHereRocks = 0x93d9,
	kNameRocks = 0x9410,
	kThanks = 0x9462,
	kNoThanks = 0x9486,
	kNoEffect = 0x94ac,
	kElephantReply = 0x9653,
	kWhatElephant = 0x9681,
	kElephantAway = 0x96b6,
	kNoShears = 0x97ba,
	kHomeMovie = 0x97d9,
	kShearsBroken = 0x9805,
	kAlreadyBroken = 0x9841,
	kNotFooled = 0x9859,
	kConfused = 0x9876,
	kGrunt = 0x987e,
	kWillGetYou = 0x9887,
	kAngry = 0x98a3,
	kMommy = 0x98b4,
	kApproaching = 0x98cd,
	kComing = 0x98e0,
	kHereAlready = 0x98ef,
	kThatsNice = 0x9904,
	kNiceRock = 0x9919,
	kNotSaying = 0x9927,
	kLaugh = 0x993a,
	kHappyToTake = 0x9942,
	kHelmetStuck = 0x996f,
	kCoveredInVines = 0x99a0,
	kGardening = 0x99bc,
	kNotClose = 0x99d8,
	kRefuseHelp = 0x9d3d,
	kSaveWord = 0x9d52,
	kReleased = 0x9d7f
};

enum TrimAction {
	kTrimDoor = 1,
	kTrimHedge,
	kTrimRocks,
	kTrimOther
};

enum GoblinItem {
	kHelmetItem = 8,
	kShears = 21
};

enum HedgeEffect {
	kOpenVines = 23,
	kPlayerStep = 24,
	kGoblinFootfall = 7,
	kSnip = 11,
	kBreakShears = 41,
	kFilmSound = 31,
	kDrawSound = 26,
	kHitSound = 9,
	kStunSound = 45,
	kInsultSound = 16
};

enum GoblinRule {
	kSnipTick = 3,
	kResolveTick = 1,
	kSpeedLimit = 26,
	kStepBoundary = 15,
	kFilmStart = 18,
	kPeachStart = 18,
	kFilmSoundTick = 16,
	kGoblinRange = 37,
	kHelmetGoblin = 3,
	kExitLeft = 114,
	kExitRight = 138,
	kReachDepth = 24,
	kExitTerrain = 4,
	kExitCell = 2,
	kFloorCells = 160,
	kFloorColor = 11,
	kTrimStart = 7,
	kContactRange = 21
};

} // namespace

bool RoomScript::hedgeTerrain(byte) {
	byte *ram = _video.workRam;
	if (field(kFloorInk) & 0x80) {
		field(kFloorInk) = kFloorColor;
		memset(_video.cellColors + kFloorStart, kFloorColor, kFloorCells);
		ram[kExitScene] = kAlphAndRalph;
		ram[kExitTile] = kExitCell;
	} else {
		ram[kHookTerrain] = 0;
		if (!(ram[ResidentVideo::kSceneSetup] & 0x80) && _player.get(kPlayerDepth) >= kReachDepth) {
			const byte x = frontActorX();
			if (x >= kExitLeft && x < kExitRight)
				ram[kHookTerrain] = kExitTerrain;
		}
	}
	return true;
}

bool RoomScript::updateHedgeMaze() {
	byte *ram = _video.workRam;
	if (field(kFirstUpdate) & 0x80) {
		field(kFirstUpdate) = 0;
		_video.restoreWheelColors();
		if (!_wheel.openRoom(_record, _resident, _player.get(kCurrentScene), _player.get(kBeggarHint),
							 &field(kHiddenWords), kPause - kHiddenWords))
			return false;

		ram[kHookCount] = 1;
		ram[kRequestedKind] = 0;
		moveGoblin();
		field(kPause) = 0;

		if (_player.get(kPlayerSex))
			field(kPronoun) = kFemalePronoun;
		ram[kHorizontalThreshold] = 10;
		ram[kDepthThreshold] = 5;
	}
	if (ram[ResidentVideo::kDepthMotion] & 0x80) {
		byte sound = ram[ResidentVideo::kPoseSteps + 1] == 3 ? kPlayerStep : 0;
		const byte cell = ram[ResidentVideo::kPlayerCell];
		if (!(ram[ResidentVideo::kActorModes + 2] & 0x80) && ((cell & 0x80) || cell < kStepBoundary) &&
			(ram[kGoblinStep] == 3 || ram[kGoblinStep] == 7))
			sound = kGoblinFootfall;
		if (sound)
			effect(sound);
	}
	if (!(field(kPeachTicks) & 0x80)) {
		const byte previous = field(kPeachTicks)--;
		if (previous == 17 || previous == 14)
			effect(previous == 17 ? 45 : 16);
		if (!previous)
			return showCard(kPeachCard);
	}
	return finishHedgeTick();
}

bool RoomScript::finishHedgeTick() {
	byte *ram = _video.workRam;
	if (!(field(kFilmTicks) & 0x80)) {
		const byte previous = field(kFilmTicks)--;
		if (!previous) {
			--ram[kHoldingCamera];
			if (!say(kHomeMovie, 4))
				return false;
		} else if (previous == kFilmSoundTick)
			effect(kFilmSound);
	}
	if (!(field(kTrimTicks) & 0x80) && !advanceTrimming())
		return false;
	moveGoblin();
	const byte phase = ram[ResidentVideo::kDepthMotion];
	if (phase < 2)
		effect(1);
	else if (phase == 2 || phase == 8)
		effect(phase == 2 ? 13 : 14);
	return true;
}

bool RoomScript::offerHedgeGift(uint16 entry) {
	if (!withinRange(kContactRange))
		return say(kTooFar);
	if (entry == kOfferCup)
		return say(kNoThanks);
	if (entry == kOfferOther)
		return say(kNoThanks, npcDistance());
	const byte kind = field(kGoblinKind);
	uint16 reply = kLaugh;
	if (entry == kOfferGoods && !kind)
		reply = kHappyToTake;
	if (entry == kOfferRock && kind == kHelmetGoblin)
		reply = kNiceRock;
	if (entry == kOfferPopcorn && kind == 2)
		reply = kThanks;
	if (reply != kLaugh) {
		field(kPause) = kind ? 30 : 10;
		field(kRetreat) = 5;
		_player.raiseScore();
	}
	return say(reply, 3) && removeItem();
}

bool RoomScript::addressHedgeGoblin(uint16 entry) {
	if (!(_video.workRam[ResidentVideo::kSceneSetup] & 0x80))
		return say(kNotHere);
	const bool near = npcDistance() < kGoblinRange;
	if (entry == kCallGoblin) {
		if (!say(near ? kHereAlready : kComing, 6))
			return false;
		field(kPause) = 0;
		return true;
	}
	if (entry == kDrawGoblin) {
		field(kPause) = 0;
		return say(near ? kNoEffect : kApproaching, 3);
	}
	const byte kind = field(kGoblinKind);
	uint16 reply = kNotHere;
	if (near) {
		if (kind > 2)
			field(kPause) = 120;
		reply = kind < 2 ? kNoEffect : kind == 2 ? kGrunt
												 : kThatsNice;
	}
	if (!say(reply, 6))
		return false;
	_player.raiseScore();
	return true;
}

bool RoomScript::provokeHedgeGoblin(bool insult) {
	if (!withinRange(insult ? kGoblinRange : kContactRange))
		return say(insult ? kCannotHear : kTooFar);
	byte *ram = _video.workRam;
	const byte kind = field(kGoblinKind);
	uint16 reply = kMommy;
	if (insult) {
		if (!kind) {
			reply = kNotFooled;
		} else if (kind == 1) {
			if (ram[kGoblinSpeed] < kSpeedLimit)
				++ram[kGoblinSpeed];
			reply = kAngry;
		} else if (kind == 2) {
			field(kThreat) = 0xff;
			reply = kWillGetYou;
		} else {
			effect(kInsultSound);
			field(kStagger) = 3;
			field(kPause) = 6;
			reply = kConfused;
		}
	} else {
		if (!kind) {
			field(kRetreat) = 4;
			effect(kHitSound);
			_player.lowerScore();
			return true;
		}
		if (kind == 1) {
			field(kStun) = 30;
			field(kRetreat) = 5;
			field(kStagger) = 3;
		} else if (kind == 2) {
			field(kRetreat) = 7;
		} else {
			field(kStagger) = 3;
			field(kStun) = 11;
			field(kPause) = 0;
		}
		effect(kind == 2 ? kHitSound : kStunSound);
	}
	if (!say(reply))
		return false;
	_player.lowerScore();
	return true;
}

bool RoomScript::inspectHedgeDoor(bool cut) {
	Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
	ResidentVideo::ActorTile tile;
	const ResidentVideo::GuardResult guard = _video.checkTerrain(hook, &tile);
	if (guard != ResidentVideo::kAllowed)
		return guard == ResidentVideo::kRefused;
	field(kDoorTile) = tile.tile;
	const byte opened = _video.sceneMap[kOpeningTiles + tile.tile];
	if (opened == tile.tile)
		return say(kAlreadyOpen);
	if (!cut)
		return say(kCoveredInVines);
	_video.changeSceneTile(tile.cell, opened);
	effect(kOpenVines);
	return true;
}

bool RoomScript::startTrimming(byte action) {
	field(kTrimAction) = action;
	if (_wheel.itemCount(kShears) & 0x80)
		return say(kNoShears);
	if (_player.get(kDamagedShears) & 0x80)
		return say(kAlreadyBroken);
	field(kTrimTicks) = kTrimStart;
	return true;
}

bool RoomScript::advanceTrimming() {
	const byte pose = field(kTrimTicks)--;
	_video.workRam[kHeadPose] = field(kTrimPoses + pose);
	if (pose == kSnipTick)
		effect(kSnip);
	if (pose != kResolveTick)
		return true;
	switch (field(kTrimAction)) {
	case kTrimDoor:
		return _player.get(kPlayerDepth) < kReachDepth ? say(kNotClose) : inspectHedgeDoor(true);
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

bool RoomScript::takeHedgeItem() {
	Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
	ResidentVideo::ActorTile tile;
	if (!_video.readActorTile(hook, tile))
		return false;
	if (tile.terrain & 0x80)
		return collectItem(0);
	byte &head = _video.workRam[kGoblinHead];
	if (npcDistance() >= kGoblinRange || field(kGoblinKind) != kHelmetGoblin || (field(kStun) & 0x80) ||
		(head & 0x80) || !(_wheel.itemCount(kHelmetItem) & 0x80))
		return say(kNothingToTake);
	head = _wheel.itemCount(kHelmetItem);
	if (!grantItem(kHelmetItem))
		return false;
	_player.lowerScore();
	return true;
}

bool RoomScript::hedgeCommand(uint16 entry) {
	byte *ram = _video.workRam;
	if (entry == kDrawDoor || entry == kAddressDoor || entry == kHitDoor || entry == kManicureDoor) {
		Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
		const ResidentVideo::GuardResult guard = _video.checkTerrain(hook);
		if (guard != ResidentVideo::kAllowed)
			return guard == ResidentVideo::kRefused;
	}
	switch (entry) {
	case kOfferCup:
	case kOfferOther:
	case kOfferGoods:
	case kOfferPeach:
	case kOfferRock:
	case kOfferPopcorn:
		return offerHedgeGift(entry);
	case kEatTicket:
		return removeItem() && say(kTastyTicket, 12);
	case kEatPopcorn:
		if (_player.get(kPopcornEaten) & 0x80)
			return say(kEmptyBox, 2);
		_player.set(kPopcornEaten, 0xff);
		return say(kTastyPopcorn, 2);
	case kAskGoblin:
		return withinRange(kGoblinRange) ? say(kNotSaying, npcDistance()) : say(kCannotHear);
	case kAddressDoor:
		return say(kNoEffect, 6);
	case kHitDoor:
		return say(kNoEffect);
	case kCallGoblin:
	case kDrawGoblin:
	case kPraiseGoblin:
		return addressHedgeGoblin(entry);
	case kCallJareth:
		return say(ram[ResidentVideo::kSceneSetup] & 0x80 ? kJarethTaunt : kJarethBargain);
	case kCallRocks: {
		const byte previous = field(kRockReply);
		field(kRockReply) ^= 1;
		return say(previous ? kNameRocks : kHereRocks, 4);
	}
	case kPraiseElephant:
		_player.raiseScore();
		return say(_player.get(kElephantDrawn) ? kElephantReply : kWhatElephant, 4);
	case kCallElephant:
		return say(_player.get(kElephantDrawn) ? kElephantAway : kWhatElephant, 4);
	case kDrawElephant:
		if (_player.get(kElephantDrawn))
			return say(kAlreadyDrawn, 6);
		_player.set(kElephantDrawn, 1);
		effect(kDrawSound);
		return say(kDrewElephant, 6);
	case kDrawJareth:
		return !_audio || _audio->startResidentSong();
	case kDrawDoor:
	case kDrawWall: {
		const byte old = _player.get(kWallDrawing);
		_player.set(kWallDrawing, old ^ 1);
		return say(old ? kCannotDraw : kJoking, 6);
	}
	case kOpenDoor:
		return inspectHedgeDoor(false);
	case kHitGoblin:
	case kInsultGoblin:
		return provokeHedgeGoblin(entry == kInsultGoblin);
	case kTakeItem:
		return takeHedgeItem();
	case kUseCamcorder:
		_player.set(kCamcorderState, 0);
		ram[kHoldingCamera] = 0;
		field(kFilmTicks) = kFilmStart;
		return true;
	case kManicureDoor:
		return startTrimming(kTrimDoor);
	case kCutSurface: {
		Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
		ResidentVideo::ActorTile tile;
		if (!_video.readActorTile(hook, tile))
			return false;
		return startTrimming(tile.tile ? kTrimDoor : kTrimHedge);
	}
	case kCutRocks:
		return startTrimming(kTrimRocks);
	case kManicureOther:
		return startTrimming(kTrimOther);
	case kUseHelmet:
		if (!(ram[kHelmet] & 0x80))
			return say(kHelmetStuck, 6);
		ram[kHelmet] = 0;
		effect(kHitSound);
		return true;
	case kTime:
		return tellTime();
	case kEatPeach:
		ram[ResidentVideo::kPoseRamp] = 0;
		field(kPeachTicks) = kPeachStart;
		return removeItem();
	case kPerfume:
		return applyPerfume();
	case kLoadGame:
	case kSaveGame:
		slotAction = entry == kLoadGame ? kReadSlot : kWriteSlot;
		return true;
	case kSpeakPassword:
		return speakPassword(kRefuseHelp, kSaveWord, kReleased);
	default:
		return false;
	}
}

} // namespace Labyrinth
