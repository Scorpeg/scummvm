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

#include "labyrinth/hallway.h"
#include "labyrinth/score.h"

namespace Labyrinth {

namespace {

enum GoblinData {
	kRockReply = 0x8cba,
	kFirstUpdate = 0x8cbd,
	kThreat = 0x8cbe,
	kJamCoin = 0x8cbf,
	kFilmTicks = 0x90d2,
	kPeachTicks = 0x91cf,
	kPronoun = 0x9588,
	kHiddenWords = 0x99d2,
	kPause = 0x99dd,
	kRetreat = 0x99de,
	kStun = 0x99df,
	kStagger = 0x99e0,
	kGoblinKind = 0x99e1,
	kRetreatTable = 0x99e2,
	kStaggerTable = 0x99eb,
	kChosenDirection = 0x99f3,
	kStunPhase = 0x99f4,
	kPitTiles = 0x9d56,
	kPitInk = 0x9da6,
	kPitOpen = 0x9da7,
	kPitRows = 0x9da8,
	kPitScreen = 0x9e1b,
	kPitColors = 0x9e20,
	kScreenBase = 0xcc00,
	kColorBase = 0xd800,
	kPitFloor = 0x280,
	kPitMarker = 0x1c2,
	kScreenX = 0x34,
	kHelmet = 0x264,
	kGoblinHead = 0x266,
	kGoblinStep = 0x2a8,
	kGoblinSpeed = 0x337,
	kGoblinHeading = 0x33b,
	kBearing = 0x33f,
	kHookTerrain = 0x344,
	kExitTile = 0x345,
	kExitScene = 0x346,
	kRequestedKind = 0x354,
	kHookCount = 0x355,
	kTrackingGap = 0x377,
	kHoldingCamera = 0x3a8
};

enum GoblinCommand {
	kOfferOther = 0x8cf8,
	kOfferGoods = 0x8d05,
	kOfferRock = 0x8d30,
	kOfferPeach = 0x8d5d,
	kOfferPopcorn = 0x8d6f,
	kEatTicket = 0x8d9c,
	kEatPopcorn = 0x8da9,
	kAskGoblin = 0x8dc4,
	kAddressDoor = 0x8dd1,
	kCallGoblin = 0x8ddb,
	kCallJareth = 0x8df6,
	kCallRocks = 0x8e09,
	kCallElephant = 0x8e21,
	kPraiseElephant = 0x8e34,
	kDrawElephant = 0x8e4a,
	kDrawJareth = 0x8e65,
	kDrawDoor = 0x8e69,
	kDrawWall = 0x8e6c,
	kDrawGoblin = 0x8e84,
	kCloseDoor = 0x8e9e,
	kPraiseGoblin = 0x8ecf,
	kHitDoor = 0x8f0d,
	kHitGoblin = 0x8f17,
	kInsertNickel = 0x8f74,
	kInsertOther = 0x8f7f,
	kInsultGoblin = 0x9006,
	kOpenDoor = 0x9053,
	kTakeItem = 0x9084,
	kUseCamcorder = 0x90d3,
	kManicureDoor = 0x911e,
	kCutSurface = 0x9121,
	kManicureOther = 0x9135,
	kUseShears = 0x913f,
	kUseHelmet = 0x9149,
	kTime = 0x91cc,
	kEatPeach = 0x91d0,
	kPerfume = 0x91e3,
	kLoadGame = 0x91e6,
	kSaveGame = 0x91e9,
	kSpeakPassword = 0x9bce
};

enum GoblinSpeech {
	kTooFar = 0x0da1,
	kCannotHear = 0x0d8f,
	kTastyPopcorn = 0x9201,
	kEmptyBox = 0x9238,
	kTastyTicket = 0x9259,
	kNothingToTake = 0x9284,
	kNotHere = 0x929f,
	kAlreadyOpen = 0x92ca,
	kAlreadyClosed = 0x92e0,
	kDrewElephant = 0x92f5,
	kAlreadyDrawn = 0x930c,
	kJoking = 0x9340,
	kCannotDraw = 0x9357,
	kJarethBargain = 0x936c,
	kJarethTaunt = 0x939b,
	kHereRocks = 0x93e9,
	kNameRocks = 0x9420,
	kThanks = 0x9471,
	kNoThanks = 0x9495,
	kNoEffect = 0x94bb,
	kElephantReply = 0x9669,
	kWhatElephant = 0x96a8,
	kElephantAway = 0x96ba,
	kNoShears = 0x97ee,
	kHomeMovie = 0x980d,
	kShearsBroken = 0x9839,
	kAlreadyBroken = 0x9875,
	kNotFooled = 0x988d,
	kConfused = 0x98aa,
	kGrunt = 0x98b2,
	kWillGetYou = 0x98bb,
	kAngry = 0x98d7,
	kMommy = 0x98e5,
	kApproaching = 0x98f8,
	kComing = 0x990b,
	kHereAlready = 0x991a,
	kThatsNice = 0x992f,
	kNiceRock = 0x9944,
	kNotSaying = 0x9951,
	kLaugh = 0x9964,
	kHappyToTake = 0x996c,
	kHelmetStuck = 0x9999,
	kOutOfOrder = 0x99b3,
	kCoinJammed = 0x99c3,
	kRefuseHelp = 0x9c31,
	kSaveWord = 0x9c46,
	kReleased = 0x9c73,
	kNotClose = 0x9e66
};

enum GoblinItem {
	kHelmetItem = 8,
	kPerfumeItem = 14,
	kRockItem = 19,
	kShears = 21
};

enum GoblinRule {
	kGoblinRange = 37,
	kHelmetGoblin = 3,
	kHoldPosition = 0xff,
	kPitLeft = 69,
	kPitRight = 80,
	kPitTerrain = 10,
	kPitExitTile = 20,
	kPitTileCount = 160,
	kPitFloorInk = 11
};

static const byte kGoblinHeads[] = {1, 255, 255, 0};

static const byte kGoblinInks[] = {7, 5, 7, 9};

} // namespace

byte Hallway::frontActorX() const {
	return _video.workRam[byte(kScreenX + _video.workRam[ResidentVideo::kActorOrder])];
}

bool Hallway::terrainHook(byte vector) {
	if (vector > 2)
		return false;
	if (_player.get(kCurrentScene) == kHandsScene)
		return _overlay && touchHands();
	if (_player.get(kCurrentScene) != kGoblinScene)
		return true;
	if (!_overlay)
		return false;
	byte *ram = _video.workRam;
	if (field(kPitInk) & 0x80) {
		field(kPitInk) = kPitFloorInk;
		memset(_video.cellColors + kPitFloor, kPitFloorInk, kPitTileCount);
		_video.cellColors[kPitMarker] = 15;
		ram[kExitScene] = kHallwayScene;
		ram[kExitTile] = kPitExitTile;
	} else {
		const byte x = frontActorX();
		ram[kHookTerrain] = !(field(kPitOpen) & 0x80) && x >= kPitLeft && x < kPitRight ? kPitTerrain : 0;
	}
	return true;
}

void Hallway::randomizeGoblin() {
	_video.workRam[kGoblinHeading] = 1;
	field(kPause) = 0;
	byte kind;
	do {
		kind = _player.stepSeed() & 7;
	} while (kind >= 4);
	selectGoblin(kind);
}

void Hallway::selectGoblin(byte kind) {
	byte *ram = _video.workRam;
	field(kGoblinKind) = kind;
	const byte index = (byte(kind - 1) & 0x80) ? 0 : kind;
	if (index < 4) {
		ram[kGoblinHead] = kGoblinHeads[index];
		ram[ResidentVideo::kActorInks + 2] = kGoblinInks[index];
		ram[kGoblinSpeed] = index < 2 ? 24 : 12;
	}
	if (_player.get(kAvatarInkOverride))
		ram[kGoblinSpeed] += 10;
}

void Hallway::steerGoblin() {
	byte *ram = _video.workRam;
	const byte kind = field(kGoblinKind);
	const byte bearing = ram[kBearing];
	if (!(byte(kind - 1) & 0x80) && kind != 2) {
		if (kind != 1 && kind != kHelmetGoblin)
			return;
		if (bearing && bearing != 4 && bearing != 8 && (_player.stepSeed() & 3))
			return;
	}
	byte direction = bearing;
	if (!bearing) {
		if (_player.get(kActorUpdateGate) & 0x80) {
			direction = ram[ResidentVideo::kRiseLow] | ram[ResidentVideo::kRiseHigh];
			if (!direction) {
				field(kPause) = kHoldPosition;
				direction = ram[ResidentVideo::kActorModes + 2];
				if (!(direction & 0x80)) {
					ram[ResidentVideo::kDepthMotion] = 0;
					return;
				}
			}
		} else {
			ram[kGoblinHeading] = 0;
		}
	}
	const byte score = _player.get(kDonationScore);
	if ((_player.stepSeed() & 15) && !(score & 0x80)) {
		if (score >= 20) {
			direction = bearing;
			if (bearing == 2 || bearing == 3)
				--direction;
			if (bearing == 5 || bearing == 6)
				++direction;
		} else if (score >= 10) {
			direction = bearing;
			if (bearing == 1 || bearing == 3)
				direction = 2;
			if (bearing == 5 || bearing == 7)
				direction = 6;
		}
	}
	field(kChosenDirection) = ram[kGoblinHeading] = direction;
}

void Hallway::moveGoblin() {
	byte *ram = _video.workRam;
	byte &heading = ram[kGoblinHeading];
	if (ram[kRequestedKind] != field(kGoblinKind)) {
		heading = 0;
		selectGoblin(ram[kRequestedKind]);
		return;
	}
	if (!(ram[ResidentVideo::kSceneSetup] & 0x80))
		return;
	byte &pose = ram[ResidentVideo::kPoseRamp + 2];
	byte &stun = field(kStun);
	if (stun) {
		byte &phase = field(kStunPhase);
		if (!(stun & 0x80) && !--stun) {
			phase = pose = 0xff;
		} else if (phase & 0x80) {
			pose = phase = heading = 0;
			effect(43);
		} else if (!phase && pose == 7) {
			++phase;
			effect(9);
			_video.clearSpeechRows();
		}
	} else if (!(field(kRetreat) & 0x80)) {
		pose = 0xff;
		heading = field(kRetreatTable + ram[kBearing]);
		--field(kRetreat);
	} else if (!(field(kStagger) & 0x80)) {
		heading = field(kStaggerTable + field(kStagger));
		--field(kStagger);
	} else if (!field(kPause)) {
		steerGoblin();
	} else if (field(kPause) != kHoldPosition) {
		--field(kPause);
		heading = 0;
	}
}

void Hallway::playGoblinSteps() {
	const byte *ram = _video.workRam;
	if (!(ram[ResidentVideo::kDepthMotion] & 0x80))
		return;
	byte sound = ram[ResidentVideo::kPoseSteps + 1] == 3 ? 24 : 0;
	const byte cell = ram[ResidentVideo::kPlayerCell];
	if (!(ram[ResidentVideo::kActorModes + 2] & 0x80) && cell >= 15 && cell < 32 &&
		(ram[kGoblinStep] == 3 || ram[kGoblinStep] == 7))
		sound = 7;
	if (sound)
		effect(sound);
}

bool Hallway::updateGoblins() {
	byte *ram = _video.workRam;
	if (field(kFirstUpdate) & 0x80) {
		field(kFirstUpdate) = 0;
		_video.restoreWheelColors();
		if (!_wheel.openRoom(_record, _resident, _player.get(kCurrentScene), _player.get(kBeggarHint),
							 &field(kHiddenWords), kGoblinEnd - kHiddenWords))
			return false;
		ram[kRequestedKind] = 2;
		moveGoblin();
		field(kPause) = 0;
		ram[kHookCount] = 1;
		if (_player.get(kPlayerSex))
			field(kPronoun) = kFemalePronoun;
		ram[kTrackingGap] = 10;
		ram[kTrackingGap + 1] = 5;
	}
	moveGoblin();
	playGoblinSteps();
	if (!(field(kPeachTicks) & 0x80)) {
		const byte previous = field(kPeachTicks)--;
		if (previous == 17 || previous == 14)
			effect(previous == 17 ? 45 : 16);
		if (!previous)
			return showCard(kPeachCard);
	}
	return finishGoblinTick();
}

bool Hallway::finishGoblinTick() {
	byte *ram = _video.workRam;
	if (!(field(kFilmTicks) & 0x80)) {
		const byte previous = field(kFilmTicks)--;
		if (!previous) {
			--ram[kHoldingCamera];
			if (!say(kHomeMovie, 4))
				return false;
		} else if (previous == 16)
			effect(31);
	}
	const byte phase = ram[ResidentVideo::kDepthMotion];
	if (phase < 2)
		effect(1);
	else if (phase == 2 || phase == 8)
		effect(phase == 2 ? 13 : 14);
	return true;
}

bool Hallway::offerGift(uint16 entry) {
	if (!withinRange(21))
		return say(kTooFar);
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

bool Hallway::talkToGoblin(uint16 entry) {
	if (!(_video.workRam[ResidentVideo::kSceneSetup] & 0x80))
		return say(kNotHere);
	const bool near = npcDistance() < kGoblinRange;
	if (entry == kCallGoblin) {
		if (!say(near ? kHereAlready : kComing))
			return false;
		field(kPause) = 0;
		return true;
	}
	if (entry == kDrawGoblin) {
		field(kPause) = 0;
		return say(near ? kNoEffect : kApproaching);
	}
	const byte kind = field(kGoblinKind);
	uint16 reply = kNotHere;
	if (near) {
		if (kind > 2)
			field(kPause) = 120;
		reply = kind < 2 ? kNoEffect : kind == 2 ? kGrunt
												 : kThatsNice;
	}
	if (!say(reply))
		return false;
	_player.raiseScore();
	return true;
}

bool Hallway::hitGoblin(bool insult) {
	if (!withinRange(insult ? kGoblinRange : 21))
		return say(insult ? kCannotHear : kTooFar);
	byte *ram = _video.workRam;
	const byte kind = field(kGoblinKind);
	byte margin = npcDistance();
	uint16 reply = kMommy;
	if (insult) {
		if (!kind) {
			reply = kNotFooled;
			margin = 0;
		} else if (kind == 1) {
			margin = ram[kGoblinSpeed];
			if (margin < 26)
				++ram[kGoblinSpeed];
			reply = kAngry;
		} else if (kind == 2) {
			margin = field(kThreat) = 0xff;
			reply = kWillGetYou;
		} else {
			effect(16);
			field(kStagger) = 3;
			margin = field(kPause) = 6;
			reply = kConfused;
		}
	} else {
		if (!kind) {
			field(kRetreat) = 4;
			effect(9);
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
			field(kStun) = 60;
			field(kPause) = 0;
		}
		const byte sound = kind == 2 ? 9 : 45;
		margin = _audio ? _audio->playSpeechEffect(sound) : sound;
	}
	if (!say(reply, margin))
		return false;
	_player.lowerScore();
	return true;
}

bool Hallway::operateDoor(bool open) {
	if (!(_video.workRam[ResidentVideo::kSceneSetup] & 0x80))
		return say(kNoEffect);
	Common::Functor1Mem<byte, bool, Hallway> hook(this, &Hallway::terrainHook);
	ResidentVideo::ActorTile tile;
	if (!_video.readActorTile(hook, tile))
		return false;
	if (tile.terrain != 2 && tile.terrain != 3)
		return say(kNoEffect);
	if (open == (tile.terrain == 3))
		return say(open ? kAlreadyOpen : kAlreadyClosed);
	const uint table = open ? kOpeningTiles : kClosingTiles;
	_video.changeSceneTile(tile.cell, _video.sceneMap[table + tile.tile]);
	effect(open ? 1 : 2);
	_player.set(kOpenDoorCount, _player.get(kOpenDoorCount) + (open ? 1 : -1));
	return true;
}

bool Hallway::insertCoin(bool jam) {
	field(kJamCoin) = jam ? 0xff : 0;
	const bool pit = !(_video.workRam[ResidentVideo::kSceneSetup] & 0x80);
	ResidentVideo::ActorTile tile;
	Common::Functor1Mem<byte, bool, Hallway> hook(this, &Hallway::terrainHook);
	StateField status = kPitDispenserJam;
	if (pit) {
		if (_player.get(kPlayerDepth) < 22 || frontActorX() < 73 || frontActorX() >= 93)
			return say(kNotClose);
	} else {
		if (!_video.readActorTile(hook, tile))
			return false;
		if (tile.tile != 1)
			return say(kNoEffect);
		status = tile.cell < 16 ? kNearDispenserJam : kFarDispenserJam;
	}
	if ((status != kNearDispenserJam && (_player.get(status) & 0x80)) ||
		(status == kFarDispenserJam && !jam && (_player.get(kFarDispenserUsed) & 0x80))) {
		effect(4);
		return say(kOutOfOrder);
	}
	if (jam || (_player.get(status) & 0x80)) {
		if (jam)
			_player.set(status, 0xff);
		if (!removeItem())
			return false;
		effect(4);
		return say(kCoinJammed);
	}
	if (!pit) {
		if (status == kFarDispenserJam && !_video.readActorTile(hook, tile))
			return false;
		_video.changeSceneTile(tile.cell, status == kFarDispenserJam ? 2 : 3);
		if (status == kFarDispenserJam)
			_player.set(kFarDispenserUsed, 0xff);
		effect(41);
		return removeItem();
	}
	if (!removeItem())
		return false;
	effect(1);
	if (!(field(kPitOpen) & 0x80))
		return true;
	field(kPitOpen) = 0;
	field(kPitRows) = 10;
	uint tileIndex = 0;
	while (field(kPitRows)) {
		const uint screen = field(kPitScreen) | (field(kPitScreen + 1) << 8);
		const uint colors = field(kPitColors) | (field(kPitColors + 1) << 8);
		if (screen < kScreenBase || screen + 8 > kScreenBase + sizeof(_video.screen) ||
			colors < kColorBase || colors + 8 > kColorBase + sizeof(_video.cellColors))
			return false;
		for (int col = 7; col >= 0; --col) {
			_video.screen[screen - kScreenBase + col] = field(kPitTiles + tileIndex++);
			_video.cellColors[colors - kColorBase + col] = 15;
		}
		field(kPitScreen) = field(kPitColors) = byte(screen + kScreenColumns);
		if (byte(screen + kScreenColumns) < byte(screen)) {
			++field(kPitScreen + 1);
			++field(kPitColors + 1);
		}
		--field(kPitRows);
	}
	return true;
}

bool Hallway::takeGoblinItem() {
	Common::Functor1Mem<byte, bool, Hallway> hook(this, &Hallway::terrainHook);
	ResidentVideo::ActorTile tile;
	if (!_video.readActorTile(hook, tile))
		return false;
	if (tile.terrain & 0x80) {
		const byte item = byte(0 - tile.terrain);
		return collectItem(item == kRockItem || item == kPerfumeItem ? 1 : 0);
	}
	byte &head = _video.workRam[kGoblinHead];
	if (npcDistance() >= kGoblinRange || field(kGoblinKind) != kHelmetGoblin || !(field(kStun) & 0x80) ||
		(head & 0x80) || !(_wheel.itemCount(kHelmetItem) & 0x80))
		return say(kNothingToTake);
	head = _wheel.itemCount(kHelmetItem);
	return grantItem(kHelmetItem);
}

bool Hallway::useShears(bool cut) {
	if (_wheel.itemCount(kShears) & 0x80)
		return say(kNoShears);
	if (_player.get(kDamagedShears) & 0x80)
		return say(kAlreadyBroken);
	effect(11);
	if (!cut)
		return say(kNoEffect);
	_player.set(kDamagedShears, 0xff);
	effect(41);
	return say(kShearsBroken);
}

bool Hallway::speakPassword(uint16 refusal, uint16 later, uint16 release) {
	byte *ram = _video.workRam;
	const bool map = ram[ResidentVideo::kSceneSetup] & 0x80;
	if (!(_player.get(kCupStatus) & 0x80)) {
		if (!map)
			return say(refusal);
		effect(13);
		effect(14);
		ram[ResidentVideo::kDepthMotion] = 0;
		return true;
	}
	if (map)
		return say(later);
	const byte hours = ram[ResidentVideo::kHours] - 1;
	if (hours & 0x80)
		return say(refusal);
	ram[ResidentVideo::kHours] = hours;
	if (!say(release))
		return false;
	_video.startSecondDelay(8);
	_rescuing = true;
	return true;
}

void Hallway::finishRescue() {
	_rescuing = false;
	const bool hands = _player.get(kCurrentScene) == kHandsScene;
	_video.workRam[kExitScene] = hands ? kGuardScene : kHallwayScene;
	_video.workRam[kExitTile] = hands ? 2 : kPitExitTile;
	_video.workRam[ResidentVideo::kDepthMotion] = 0;
	effect(28);
}

bool Hallway::goblinCommand(uint16 entry) {
	byte *ram = _video.workRam;
	if (entry == kDrawDoor || entry == kAddressDoor || entry == kHitDoor || entry == kManicureDoor) {
		Common::Functor1Mem<byte, bool, Hallway> hook(this, &Hallway::terrainHook);
		const ResidentVideo::GuardResult guard = _video.checkTerrain(hook);
		if (guard != ResidentVideo::kAllowed)
			return guard == ResidentVideo::kRefused;
	}
	switch (entry) {
	case kOfferOther:
	case kOfferGoods:
	case kOfferPeach:
	case kOfferRock:
	case kOfferPopcorn:
		return offerGift(entry);
	case kEatTicket:
		return removeItem() && say(kTastyTicket);
	case kEatPopcorn:
		if (_player.get(kPopcornEaten) & 0x80)
			return say(kEmptyBox, 2);
		_player.set(kPopcornEaten, 0xff);
		return say(kTastyPopcorn, 2);
	case kAskGoblin:
		return withinRange(kGoblinRange) ? say(kNotSaying, npcDistance()) : say(kCannotHear);
	case kAddressDoor:
	case kHitDoor:
		return say(kNoEffect);
	case kCallGoblin:
	case kDrawGoblin:
	case kPraiseGoblin:
		return talkToGoblin(entry);
	case kCallJareth:
		return say(ram[ResidentVideo::kSceneSetup] & 0x80 ? kJarethTaunt : kJarethBargain);
	case kCallRocks: {
		const byte previous = field(kRockReply);
		field(kRockReply) ^= 1;
		return say(previous ? kNameRocks : kHereRocks);
	}
	case kPraiseElephant:
		_player.raiseScore();
		return say(_player.get(kElephantDrawn) ? kElephantReply : kWhatElephant);
	case kCallElephant:
		return say(_player.get(kElephantDrawn) ? kElephantAway : kWhatElephant);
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
		const byte old = _player.get(kWallDrawing);
		_player.set(kWallDrawing, old ^ 1);
		return say(old ? kCannotDraw : kJoking);
	}
	case kCloseDoor:
	case kOpenDoor:
		return operateDoor(entry == kOpenDoor);
	case kHitGoblin:
	case kInsultGoblin:
		return hitGoblin(entry == kInsultGoblin);
	case kInsertNickel:
	case kInsertOther:
		return insertCoin(entry == kInsertNickel && _player.get(kNickelStatus) == 1);
	case kTakeItem:
		return takeGoblinItem();
	case kUseCamcorder:
		_player.set(kCamcorderState, 0);
		ram[kHoldingCamera] = 0;
		field(kFilmTicks) = 18;
		return true;
	case kManicureDoor:
	case kCutSurface:
		return useShears(true);
	case kManicureOther:
	case kUseShears:
		return useShears(false);
	case kUseHelmet:
		if (!(ram[kHelmet] & 0x80))
			return say(kHelmetStuck);
		ram[kHelmet] = 0;
		effect(9);
		return true;
	case kTime:
		return tellTime();
	case kEatPeach:
		ram[ResidentVideo::kPoseRamp] = 0;
		field(kPeachTicks) = 18;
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
