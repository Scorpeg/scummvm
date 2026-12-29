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

enum ForestCommand {
	kGiveCamcorder = 0x8cff, kGiveCup = 0x8d2b, kAskFirey = 0x8d39, kOfferOther = 0x8d62,
	kEatTicket = 0x8d7e, kEatPopcorn = 0x8d8b, kAskDoor = 0x8da6, kCallFirey = 0x8db1,
	kCallJareth = 0x8dfb, kCallLudo = 0x8e0e, kCallRocks = 0x8e21, kCallElephant = 0x8e39,
	kCongratulateDoor = 0x8e4c, kCongratulateElephant = 0x8e56, kCongratulateFirey = 0x8e69,
	kManicureFirey = 0x8e7a, kAdumbrateElephant = 0x8e88, kAdumbrateJareth = 0x8ea3,
	kAdumbrateDoor = 0x8ea7, kAdumbrateOther = 0x8eaa, kCloseDoor = 0x8ec2, kHitDoor = 0x8ee1,
	kHitFirey = 0x8eeb, kOpenDoor = 0x8f01, kTakeItem = 0x8f20, kUseCamcorder = 0x8f83,
	kManicureDoor = 0x8fce, kCutSurface = 0x8fd1, kManicureOther = 0x8fe7, kUseShears = 0x8ff1,
	kThrowHead = 0x8ffb, kUseHelmet = 0x90c9, kUsePlank = 0x910c, kTellTime = 0x9115,
	kEatPeach = 0x9119, kApplyPerfume = 0x912c, kLoadGame = 0x912f, kSaveGame = 0x9132,
	kUseRuleBook = 0x9135
};

enum ForestData {
	kSpeechTicks = 0x8cca, kDoorTile = 0x8ccb, kRockReply = 0x8ccc, kFirstUpdate = 0x8ccf,
	kThrowPhase = 0x8cd0, kFilmTicks = 0x8f82, kPeachTicks = 0x9118, kPronoun = 0x950f,
	kHiddenWords = 0x9a47, kHiddenWordBytes = 14, kFireyPause = 0x9a71, kDanceTicks = 0x9a72, kRetreatTicks = 0x9a73,
	kCallDelay = 0x9a74, kApproach = 0x9a75, kRetreat = 0x9a7f, kDanceSteps = 0x9a89,
	kScoutedExit = 0x9bec, kScoutedEntry = 0x9bed, kScoutedScene = 0x9bee
};

enum ForestFields {
	kTerrain = 0xb0, kHelmet = 0x264, kFireyStep = 0x2a8, kFireyHeading = 0x33b,
	kFireyBearing = 0x33f, kIdleParts = 0x350, kTerrainHooks = 0x355, kGapThreshold = 0x377,
	kDepthThreshold = 0x378, kHeadThrow = 0x38c, kVelocityHigh = 0x38e, kFaceItem = 0x3a8,
	kExitScenes = 0x17e, kExitEntries = 0x18e
};

enum ForestSpeech {
	kTooFar = 0x0da1, kPopcorn = 0x914d, kEmptyBox = 0x9188,
	kTicket = 0x91a9, kNothing = 0x91e8, kNotHere = 0x9203, kAlreadyOpen = 0x922e,
	kAlreadyClosed = 0x9244, kDrewElephant = 0x9259, kAlreadyDrawn = 0x9270, kJoking = 0x92b0,
	kCannotDraw = 0x92c7, kBargain = 0x92dc, kTaunt = 0x930b, kLudoAway = 0x933a,
	kNoAnswer = 0x936a, kCallForRocks = 0x9380, kNameRocks = 0x93b7, kNoWay = 0x941a,
	kNoEffect = 0x943a, kDoorReply = 0x95be, kElephantReply = 0x95db, kWhatElephant = 0x9609,
	kElephantAway = 0x963e, kNoShears = 0x9742, kShearsBroken = 0x9761, kAlreadyBroken = 0x979d,
	kHomeMovie = 0x97b5, kHelmetStuck = 0x97e1, kComing = 0x97fb, kAlreadyHere = 0x980a,
	kNotNice = 0x981f, kWantVideo = 0x9838, kSaveForLater = 0x9851, kOfferPart = 0x9867,
	kTakenEnough = 0x9886, kWrongVideo = 0x989c, kThanksForVideo = 0x98d6, kOfferHead = 0x9908,
	kOfferHand = 0x992e, kFootShorter = 0x9949, kNice = 0x9966, kSeeWiseMan = 0x9999,
	kSeeHedges = 0x99be, kSeeDoors = 0x99da, kSmellBog = 0x99f2, kMoreTrees = 0x9a11,
	kCannotThrow = 0x9a2b
};

enum ForestRules {
	kFireyActor = 2, kHeadActor = 3, kHeadItem = 7, kArmItem = 1, kLegItem = 10, kShears = 21,
	kContactRange = 21, kTooDeep = 30, kThrowLimit = 25, kArch = 7,
	kPartCount = 3, kActionTicks = 18, kDanceLength = 20, kWatchArch = 3, kCatchHead = 4,
	kOpenSound = 1, kCloseSound = 2, kClang = 9, kSnip = 11, kCatchSound = 16, kPeachEcho = 16,
	kHeadSound = 18, kThrowSound = 23, kDrawing = 26, kFilmSound = 31, kSnap = 41,
	kPeachSound = 45, kFootfall = 47, kPlankTone = 7, kPlankEffect = 49
};

const byte kFireyParts[] = {kHeadItem, kArmItem, kLegItem};

} // namespace

bool RoomScript::fireyReply(uint16 text, byte ticks) {
	field(kSpeechTicks) = ticks;
	return say(text, ticks);
}

void RoomScript::cycleFireyPose() {
	byte &pose = _sceneState.workRam[SceneState::kNpcIdleAction];
	pose = pose >= 2 ? 0 : pose + 1;
}

bool RoomScript::danceFirey() {
	byte *ram = _sceneState.workRam;
	byte &ticks = field(kDanceTicks);
	if (ticks & 0x80) {
		const byte seed = _player.stepSeed() & 15;
		if (seed != 15)
			return true;
		ram[kIdleParts] = (seed & 1) + 7;
		ticks = kDanceLength;
		const byte stage = _player.fireyExchangeStage;
		if (!stage)
			return fireyReply(kOfferHead, 22);
		return stage != 1 || fireyReply(kOfferHand, 12);
	}
	if (--ticks & 0x80) {
		field(kRetreatTicks) = kDanceLength;
		return true;
	}
	const byte step = field(kDanceSteps + ticks);
	ram[kFireyHeading] = step ? field((step == 1 ? kApproach : kRetreat) + ram[kFireyBearing]) : 0;
	return true;
}

bool RoomScript::moveFirey() {
	byte *ram = _sceneState.workRam;
	if (ram[SceneState::kActorModes + kFireyActor] & 0x80)
		return true;
	byte &delay = field(kCallDelay);
	if (!(delay & 0x80) && !--delay && !fireyReply(kComing, 0))
		return false;
	byte &heading = ram[kFireyHeading];
	if (field(kSpeechTicks)) {
		if (!--field(kSpeechTicks)) {
			ram[SceneState::kNpcIdleAction] = 0;
			_video.clearSpeechRows();
		} else {
			heading = 0;
			cycleFireyPose();
		}
		return true;
	}
	if (!heading)
		cycleFireyPose();
	byte &pause = field(kFireyPause);
	const bool outside = _resident.appleRules ? (npcDistance() & 0x80) != 0 :
		_player.actors[kPlayerActor].depth >= kTooDeep || (ram[SceneState::kShapeDirty + kFireyActor] & 0x80);
	if (pause & 0x80) {
		if (!outside)
			pause = 0;
		return true;
	}
	if (pause) {
		--pause;
		heading = 0;
		return true;
	}
	if (outside) {
		heading = field(kApproach + ram[kFireyBearing]);
		return true;
	}
	if (!delay) {
		--delay;
		_video.clearSpeechRows();
	}
	if (field(kRetreatTicks) & 0x80)
		return danceFirey();
	--field(kRetreatTicks);
	heading = field(kRetreat + ram[kFireyBearing]);
	return true;
}

bool RoomScript::reportForestExit(byte scene) {
	switch (scene) {
	case kWiseMansGarden:
	case kWiseMansGardenReturn:
		return say(kSeeWiseMan, 18);
	case kHedgeMazeSideB:
		return say(kSeeHedges, 18);
	case kDoorKnockers:
		return say(kSeeDoors, 18);
	case kBogOfEternalStench:
		return say(kSmellBog, 18);
	default:
		return say(kMoreTrees, 18);
	}
}

bool RoomScript::scoutForestExit() {
	Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
	if (!_sceneState.readActorTerrain(hook))
		return false;
	field(kScoutedExit) = _sceneState.findMapExit();
	const byte index = _sceneState.resolveMapExit(field(kScoutedExit));
	field(kScoutedEntry) = _sceneState.sceneMap[kExitEntries + index];
	field(kScoutedScene) = _sceneState.sceneMap[kExitScenes + index];
	return reportForestExit(field(kScoutedScene));
}

bool RoomScript::advanceHeadThrow() {
	byte *ram = _sceneState.workRam;
	byte &phase = field(kThrowPhase);
	if (phase < kWatchArch) {
		const byte previous = phase++;
		++ram[kHeadThrow];
		if (previous == 1 && !_resident.appleRules)
			effect(kThrowSound);
	} else if (phase == kWatchArch) {
		if (!(ram[kVelocityHigh] & 0x80))
			return true;
		++phase;
		ram[kHeadThrow] = 2;
		if (!_resident.appleRules)
			effect(kHeadSound);
		return ram[kTerrain] == kArch ? scoutForestExit() : say(kMoreTrees, 18);
	} else {
		const byte mode = ram[SceneState::kActorModes + kHeadActor];
		if (!(mode & 0x80))
			return true;
		if (phase == kCatchHead) {
			++phase;
			ram[kHeadThrow] = 0;
			if (!_resident.appleRules) {
				if (_audio)
					_audio->stopSong();
				effect(kCatchSound);
			}
		} else {
			ram[kHeadThrow] = phase = mode;
		}
	}
	return true;
}

bool RoomScript::updateForest() {
	byte *ram = _sceneState.workRam;
	byte &mode = ram[SceneState::kActorModes + kFireyActor];
	if (field(kFirstUpdate) & 0x80) {
		field(kFirstUpdate) = 0;
		_video.restoreWheelColors();
		if (!_wheel.openRoom(_record, _resident, _player.currentScene, _player.beggarHint,
							 &field(kHiddenWords), kHiddenWordBytes))
			return false;
		if (_player.playerSex)
			field(kPronoun) = kFemalePronoun;
		ram[SceneState::kNpcIdleAction] = 1;
		ram[kIdleParts] = 8;
		ram[kIdleParts + 2] = 2;
		ram[kIdleParts + 1] = 0;
		mode = 0xff;
		++ram[SceneState::kSpriteRequest];
		ram[kTerrainHooks] = 0;
		ram[kDepthThreshold] = 5;
		ram[kGapThreshold] = 10;
	}
	if ((field(kThrowPhase) & 0x80) && (ram[SceneState::kPoseSteps + 1] == 3 ||
			(!(mode & 0x80) && (ram[kFireyStep] == 3 || ram[kFireyStep] == 7))))
		effect(kFootfall);
	if (!(field(kPeachTicks) & 0x80)) {
		const byte previous = field(kPeachTicks)--;
		if (previous == 17 || previous == 14)
			effect(previous == 17 ? kPeachSound : kPeachEcho);
		if (!previous)
			return showCard(kPeachCard);
	}
	return finishForestTick();
}

bool RoomScript::finishForestTick() {
	if (!(field(kFilmTicks) & 0x80)) {
		const byte previous = field(kFilmTicks)--;
		if (!previous) {
			--_sceneState.workRam[kFaceItem];
			if (!say(kHomeMovie, 4))
				return false;
		} else if (previous == 16) {
			effect(kFilmSound);
		}
	}
	if (!(field(kThrowPhase) & 0x80) && !advanceHeadThrow())
		return false;
	if (_player.fireyExchangeStage == kPartCount) {
		if (!say(kFootShorter))
			return false;
		_player.fireyExchangeStage = kPartCount + 1;
	}
	return moveFirey();
}

bool RoomScript::callFirey() {
	field(kFireyPause) = field(kRetreatTicks) = 0;
	if (npcDistance() < actorSpeechRange())
		return fireyReply(kAlreadyHere, 10);
	byte &mode = _sceneState.workRam[SceneState::kActorModes + kFireyActor];
	if (!(mode & 0x80))
		return fireyReply(kComing, 0);
	++mode;
	const byte sector = _player.actors[kPlayerActor].xHigh & 15;
	_player.actors[kNpcActor].xHigh = sector < 8 ? sector + 1 : sector - 1;
	_player.actors[kNpcActor].xLow = _player.actors[kPlayerActor].xLow;
	field(kCallDelay) = 3;
	return true;
}

bool RoomScript::takeFireyPart() {
	Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
	SceneState::ActorTile tile;
	if (!_sceneState.readActorTile(hook, tile))
		return false;
	if (tile.terrain & 0x80)
		return collectItem(0);
	if (!withinRange(kContactRange))
		return say(kTooFar);
	const byte stage = _player.fireyExchangeStage;
	if (stage >= kPartCount)
		return say(kNothing);
	_player.fireyExchangeStage = stage + 1;
	if (!grantItem(kFireyParts[stage]))
		return false;
	_player.actors[kNpcActor].xHigh = _player.actors[kPlayerActor].xHigh - 2;
	if (stage == kPartCount - 1) {
		_sceneState.workRam[SceneState::kActorModes + kFireyActor] = 0xff;
		_sceneState.workRam[SceneState::kVisibleModes + kFireyActor] = 0xff;
	}
	field(kFireyPause) = 0xff;
	return true;
}

bool RoomScript::forestCommand(uint16 entry) {
	byte *ram = _sceneState.workRam;
	const bool map = ram[SceneState::kSceneSetup] & 0x80;
	const byte stage = _player.fireyExchangeStage;
	switch (entry) {
	case kGiveCamcorder:
	case kGiveCup:
	case kHitFirey:
		if (!withinRange(kContactRange))
			return say(kTooFar);
		break;
	case kAskFirey:
	case kOfferOther:
	case kCongratulateFirey:
	case kManicureFirey:
		if (!withinRange(actorSpeechRange()))
			return sayOutOfRange(actorSpeechRange());
		break;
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
	case kGiveCamcorder:
		if (!_player.camcorderState)
			return fireyReply(kWrongVideo, 28);
		_player.fireyExchangeStage = 0;
		if (!removeItem())
			return false;
		field(kFireyPause) = 10;
		return fireyReply(kThanksForVideo, 22);
	case kGiveCup:
		return fireyReply(kNoWay, 6);
	case kAskFirey:
	case kOfferOther:
		if (stage & 0x80)
			return fireyReply(kWantVideo, 14);
		if (entry == kOfferOther)
			return fireyReply(kSaveForLater, 10);
		return stage < kPartCount ? fireyReply(kOfferPart, 12) : fireyReply(kTakenEnough, 10);
	case kEatTicket:
		return removeItem() && say(kTicket, 12);
	case kEatPopcorn:
		if (_player.popcornEaten & 0x80)
			return say(kEmptyBox, 2);
		_player.popcornEaten = 0xff;
		return say(kPopcorn, 2);
	case kAskDoor:
	case kHitDoor:
		return say(kNoEffect);
	case kCallFirey:
		return callFirey();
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
	case kCongratulateFirey:
		_player.raiseScore();
		return fireyReply(kNice, 8);
	case kManicureFirey:
		return fireyReply(kNoWay, 4);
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
	case kHitFirey:
		_player.lowerScore();
		field(kRetreatTicks) = 70;
		return fireyReply(kNotNice, 8);
	case kTakeItem:
		return takeFireyPart();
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
	case kThrowHead:
		if (!(field(kThrowPhase) & 0x80))
			return true;
		if (_player.actors[kPlayerActor].depth >= kThrowLimit)
			return say(kCannotThrow);
		field(kThrowPhase) = ram[kHeadThrow] = 0;
		return true;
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
