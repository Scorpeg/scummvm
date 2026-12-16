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

enum RescueCommand {
	kGiveCup = 0x8cfd,
	kOfferOther = 0x8d0c,
	kGiveHelmet = 0x8d1e,
	kEatTicket = 0x8d39,
	kEatPopcorn = 0x8d43,
	kAskGoblin = 0x8d5d,
	kAskDoor = 0x8d69,
	kCallGoblin = 0x8d75,
	kCallJareth = 0x8d9b,
	kCallElephant = 0x8dae,
	kCongratulateElephant = 0x8dc1,
	kAdumbrateElephant = 0x8dd7,
	kAdumbrateJareth = 0x8df2,
	kAdumbrateDoor = 0x8df6,
	kCloseDoor = 0x8e14,
	kCongratulateGoblin = 0x8e44,
	kHitDoor = 0x8e58,
	kHitGoblin = 0x8e64,
	kInsultGoblin = 0x8e87,
	kOpenDoor = 0x8ea5,
	kTakeItem = 0x8ede,
	kUseCamcorder = 0x8ef4,
	kManicureDoor = 0x8f40,
	kManicureOther = 0x8f59,
	kManicureLudo = 0x8f68,
	kHitLudo = 0x8fc3,
	kUseHelmet = 0x9016,
	kUsePlank = 0x9116,
	kTellTime = 0x911f,
	kEatPeach = 0x9123,
	kApplyPerfume = 0x9136,
	kLoadGame = 0x9139,
	kSaveGame = 0x913c,
	kUseRuleBook = 0x913f,
	kAdumbrateOther = 0x8df9,
	kCutSurface = 0x8f43,
	kUseShears = 0x8f7e,
	kAskLudo = 0x8fd4,
	kSpeakPassword = 0x9bab
};

enum RescueData {
	kGuardRange = 0x8ccc,
	kFirstUpdate = 0x8ccd,
	kSpeaker = 0x8cce,
	kFilmTicks = 0x8ef3,
	kLudoCells = 0x8ffb,
	kPeachTicks = 0x9122,
	kPronoun = 0x945b,
	kHiddenWords = 0x9920,
	kPause = 0x992b,
	kRetreat = 0x992d,
	kStun = 0x992f,
	kStagger = 0x9931,
	kRetreatDirections = 0x9933,
	kStaggerDirections = 0x993c,
	kStunPhase = 0x9944,
	kTurnPending = 0x9946,
	kTurnReady = 0x9948,
	kChosenDirection = 0x994a,
	kGuardIndex = 0x994c,
	kPitTiles = 0x9a95,
	kPitInk = 0x9b37,
	kOtherPause = 0x992c
};

enum RescueFields {
	kScreenX = 0x34, kScreenXHigh = 0x38, kScaleModes = 0x260, kHelmet = 0x264,
	kGuardStep = 0x2a0, kGuardSpeed = 0x336, kGuardHeading = 0x33a, kGuardBearing = 0x33e,
	kSpeechMargin = 0x342, kHookTerrain = 0x344, kExitEntry = 0x345, kExitScene = 0x346,
	kGap = 0x347, kDepthGap = 0x34b, kTerrainHooks = 0x355, kPlayerCellId = 0x371,
	kGapThreshold = 0x377, kDepthThreshold = 0x378, kFaceItem = 0x3a8
};

enum RescueSpeech {
	kTastyPopcorn = 0x9157, kEmptyBox = 0x916f, kTastyTicket = 0x9190, kNothingToTake = 0x91c0,
	kNotHere = 0x91db, kTooFar = 0x91ed, kAlreadyOpen = 0x9206, kAlreadyClosed = 0x921c,
	kDrewElephant = 0x9231, kAlreadyDrawn = 0x9248, kJoking = 0x9298, kCannotDraw = 0x92ac,
	kJarethBargain = 0x92c7, kJarethTaunt = 0x92f6, kCupReply = 0x9368, kNoEffect = 0x938e,
	kElephantReply = 0x952b, kWhatElephant = 0x9559, kElephantAway = 0x958e,
	kNoShears = 0x9690, kHomeMovie = 0x96af, kShearsBroken = 0x96db, kAlreadyBroken = 0x9717,
	kInsultReply = 0x972f, kHitReply = 0x9737, kPraiseReply = 0x977f, kGoblinReply = 0x97a2,
	kAcceptGift = 0x97bd, kHelmetStuck = 0x97ea, kLudoReply = 0x9804, kLudoGift = 0x9811,
	kLudoHurt = 0x982c, kNotClose = 0x987e, kComing = 0x9894, kGuardsPresent = 0x98a9,
	kLudoFreed = 0x98e3, kRefuseHelp = 0x9c0e, kSaveWord = 0x9c23, kReleased = 0x9c50
};

enum RescueRules {
	kHoldPosition = 0xff, kFloorStart = 0x280, kFloorColor = 11, kFloorCells = 160, kClipCount = 36,
	kEdgeDepth = 16, kEdgeX = 80, kPitTerrain = 5, kGuardStride = 8, kGuardPace = 24,
	kShears = 21, kReach = 15, kHearing = 30, kStunTime = 30, kPraiseTime = 120,
	kFilmLength = 18, kPeachLength = 18, kPlankTone = 7, kPlankEffect = 49
};

enum RescueSounds {
	kOpening = 1, kClosing = 2, kGuardFootfall = 7, kClang = 9, kSnip = 11,
	kFallSound = 13, kLanding = 14, kAngry = 16, kFootstep = 24, kDrawing = 26,
	kFilmSound = 31, kBreakShears = 41, kHitSound = 45
};

}

bool RoomScript::rescueTerrain(byte) {
	byte *ram = _video.workRam;
	if (field(kPitInk) & 0x80) {
		ram[kScaleModes] = 1;
		ram[ResidentVideo::kShapeDirty] = 0xff;
		_video.sceneMap[kNarrowActors] = ram[ResidentVideo::kActorWidthMode] = 0;
		field(kPitInk) = kFloorColor;
		memset(_video.cellColors + kFloorStart, kFloorColor, kFloorCells);
		memset(ram + ResidentVideo::kClipDepth, 0, kClipCount);
		ram[kExitScene] = kBogOfEternalStench;
		ram[kExitEntry] = 1;
	} else if (!(ram[ResidentVideo::kSceneSetup] & 0x80) && _player.get(kPlayerDepth) >= kEdgeDepth && frontActorX() < kEdgeX) {
		ram[kHookTerrain] = kPitTerrain;
		if (ram[ResidentVideo::kDepthMotion] & 0x80) {
			ram[ResidentVideo::kDepthMotion] = 0;
			effect(kFallSound);
			effect(kLanding);
		}
	}
	return true;
}

void RoomScript::steerRescueGuard(byte guard) {
	byte *ram = _video.workRam;
	byte &heading = ram[kGuardHeading + guard];
	const byte bearing = ram[kGuardBearing + guard];
	byte &pending = field(kTurnPending + guard);
	byte &ready = field(kTurnReady + guard);
	if (ram[ResidentVideo::kActorAction + 1 + guard] != ram[ResidentVideo::kNpcIdleAction]) {
		if (pending & 0x80)
			heading = field(kChosenDirection + guard) = bearing;
		else
			ready = 0;
	} else if (!bearing) {
		if (_goblinCapture && (_player.get(kActorUpdateGate) & 0x80)) {
			field(kPause + guard) = 0xff;
			ram[ResidentVideo::kDepthMotion] = 0;
		} else {
			heading = 0;
		}
	} else if (!((ready | pending) & 0x80)) {
		ready = pending = 0xff;
		heading = bearing;
	} else {
		field(kGuardIndex) = guard;
		const byte random = _player.stepSeed();
		heading = field(kChosenDirection + guard) = (random & 7) + 1;
		pending = 0;
		ready = 0xff;
	}
}

void RoomScript::moveRescueGuard(byte guard) {
	byte *ram = _video.workRam;
	if (!(ram[ResidentVideo::kSceneSetup] & 0x80))
		return;
	byte &heading = ram[kGuardHeading + guard];
	byte &pose = ram[ResidentVideo::kPoseRamp + guard + 1];
	byte &stun = field(kStun + guard);
	byte &stagger = field(kStagger + guard);
	byte &pause = field(kPause + guard);
	byte &retreat = field(kRetreat + guard);
	if (!(stun & 0x80)) {
		if (--stun & 0x80)
			field(kStunPhase + guard) = pose = 0xff;
		else if (field(kStunPhase + guard) & 0x80)
			pose = field(kStunPhase + guard) = heading = 0;
	} else if (!(retreat & 0x80)) {
		pose = 0xff;
		heading = field(kRetreatDirections + ram[kGuardBearing + guard]);
		--retreat;
	} else if (!(stagger & 0x80)) {
		heading = field(kStaggerDirections + stagger--);
	} else if (!pause) {
		steerRescueGuard(guard);
	} else if (pause != kHoldPosition) {
		--pause;
		heading = 0;
	}
}

bool RoomScript::updateRescue() {
	byte *ram = _video.workRam;
	if (field(kFirstUpdate) & 0x80) {
		field(kFirstUpdate) = 0;
		_video.restoreWheelColors();
		if (!_wheel.openRoom(_record, _resident, _player.get(kCurrentScene), _player.get(kBeggarHint),
							 &field(kHiddenWords), kPause - kHiddenWords))
			return false;
		ram[kGuardHeading] = ram[kGuardHeading + 1] = 5;
		field(kPause) = field(kOtherPause) = 0;
		ram[kHelmet + 1] = 1;
		ram[ResidentVideo::kActorInks + 1] = 7;
		ram[kGuardSpeed] = ram[kGuardSpeed + 1] = kGuardPace;
		ram[kHelmet + 2] = 0xff;
		ram[ResidentVideo::kActorInks + 2] = 2;
		ram[kTerrainHooks] = 1;
		if (_player.get(kPlayerSex))
			field(kPronoun) = kFemalePronoun;
		ram[kDepthThreshold] = 5;
		ram[kGapThreshold] = 10;
	}
	if (ram[ResidentVideo::kDepthMotion] & 0x80) {
		byte sound = ram[ResidentVideo::kPoseSteps + 1] == 3 ? kFootstep : 0;
		for (byte actor = 1; actor <= 2; ++actor) {
			const byte step = ram[kGuardStep + (actor - 1) * kGuardStride];
			if (!(ram[ResidentVideo::kActorModes + actor] & 0x80) &&
				(ram[ResidentVideo::kDepthMotion + actor] & ram[ResidentVideo::kPoseRamp + actor] & 0x80) &&
				(step == 3 || step == 7))
				sound = kGuardFootfall;
		}
		if (sound)
			effect(sound);
	}
	if (!(field(kPeachTicks) & 0x80)) {
		const byte previous = field(kPeachTicks)--;
		if (previous == 17 || previous == 14)
			effect(previous == 17 ? kHitSound : kAngry);
		if (!previous)
			return showCard(kPeachCard);
	}
	return finishRescueTick();
}

bool RoomScript::finishRescueTick() {
	byte *ram = _video.workRam;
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
	moveRescueGuard(0);
	moveRescueGuard(1);
	if (ram[ResidentVideo::kPoseRamp + 2] == 6 || ram[ResidentVideo::kPoseRamp + 1] == 6) {
		effect(kClang);
		_video.clearSpeechRows();
	}
	for (int actor = 2; actor >= 0; --actor) {
		const byte phase = ram[ResidentVideo::kDepthMotion + actor];
		if (phase < 2)
			effect(kOpening);
		else if (phase == 2 || phase == 8)
			effect(phase == 2 ? kFallSound : kLanding);
	}
	return true;
}

bool RoomScript::nearLudo() {
	for (int index = 3; index >= 0; --index)
		if (_video.workRam[kPlayerCellId] == field(kLudoCells + index))
			return true;
	return false;
}

bool RoomScript::guardReply(uint16 text) {
	const byte *ram = _video.workRam;
	const byte group = ram[ResidentVideo::kActorOrder + field(kSpeaker)];
	const byte x = ram[byte(kScreenX + group)];
	byte margin = x < 40 ? 2 : MIN<int>((x - 40) / 4, 33);
	if (ram[byte(kScreenXHigh + group)])
		margin = ram[kGap + 2] & 0x80 ? 2 : 33;
	return say(text, margin);
}

bool RoomScript::rescueCommand(uint16 entry) {
	byte *ram = _video.workRam;
	const bool map = ram[ResidentVideo::kSceneSetup] & 0x80;
	Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
	if (entry == kAskDoor || entry == kAdumbrateDoor || entry == kHitDoor || entry == kManicureDoor) {
		const ResidentVideo::GuardResult result = _video.checkTerrain(hook);
		if (result != ResidentVideo::kAllowed)
			return result == ResidentVideo::kRefused;
	}
	if ((entry == kGiveCup || entry == kOfferOther) && nearLudo() && !say(kLudoGift, ram[kSpeechMargin]))
		return false;
	switch (entry) {
	case kGiveCup:
	case kOfferOther:
	case kGiveHelmet:
	case kAskGoblin:
	case kCongratulateGoblin:
	case kHitGoblin:
	case kInsultGoblin: {
		const byte range = entry == kAskGoblin || entry == kCongratulateGoblin || entry == kInsultGoblin ? kHearing : kReach;
		field(kGuardRange) = range;
		int actor = map ? 2 : 0;
		while (actor && (!(ram[ResidentVideo::kPoseRamp + actor] & 0x80) ||
			   ABS(int(int8(ram[kGap + actor]))) >= range || ABS(int(int8(ram[kDepthGap + actor]))) >= range))
			--actor;
		if (!actor)
			return say(kTooFar);
		field(kSpeaker) = actor;
		const byte guard = actor - 1;
		if (entry == kGiveCup)
			return guardReply(kCupReply);
		if (entry == kGiveHelmet && !(ram[kHelmet] & 0x80))
			return say(kHelmetStuck);
		if (entry == kGiveHelmet || entry == kOfferOther)
			return guardReply(kAcceptGift) && removeItem();
		if (entry == kAskGoblin)
			return guardReply(kGoblinReply);
		if (entry == kCongratulateGoblin) {
			field(kPause + guard) = kPraiseTime;
			if (!guardReply(kPraiseReply))
				return false;
			_player.raiseScore();
			return true;
		}
		field(kStagger + guard) = 3;
		if (entry == kHitGoblin) {
			field(kStun + guard) = kStunTime;
			field(kPause + guard) = 0;
			effect(kHitSound);
			if (!guardReply(kHitReply))
				return false;
		} else {
			field(kPause + guard) = 6;
			if (!guardReply(kInsultReply))
				return false;
			effect(kAngry);
		}
		_player.lowerScore();
		return true;
	}
	case kCallGoblin: {
		bool found = false;
		for (int actor = 2; actor > 0; --actor) {
			if (!(ram[ResidentVideo::kActorModes + actor] & 0x80)) {
				field(kPause + actor) = 0;
				field(kSpeaker) = actor;
				found = true;
			}
		}
		return found ? guardReply(kComing) : say(kTooFar);
	}
	case kEatTicket:
		return removeItem() && say(kTastyTicket);
	case kEatPopcorn:
		if (_player.get(kPopcornEaten) & 0x80)
			return say(kEmptyBox, 2);
		_player.set(kPopcornEaten, 0xff);
		return say(kTastyPopcorn, 2);
	case kAskDoor:
	case kHitDoor:
		return say(kNoEffect, entry == kAskDoor ? 6 : 5);
	case kCallJareth:
		return say(map ? kJarethTaunt : kJarethBargain);
	case kCallElephant:
		return say(_player.get(kElephantDrawn) ? kElephantAway : kWhatElephant);
	case kCongratulateElephant:
		_player.raiseScore();
		return say(_player.get(kElephantDrawn) ? kElephantReply : kWhatElephant);
	case kAdumbrateElephant:
		if (_player.get(kElephantDrawn))
			return say(kAlreadyDrawn);
		_player.set(kElephantDrawn, 1);
		effect(kDrawing);
		return say(kDrewElephant);
	case kAdumbrateJareth:
		return !_audio || _audio->startResidentSong();
	case kAdumbrateDoor:
	case kAdumbrateOther: {
		const byte old = _player.get(kWallDrawing);
		_player.set(kWallDrawing, old ^ 1);
		return say(old ? kCannotDraw : kJoking);
	}
	case kCloseDoor:
	case kOpenDoor:
	case kTakeItem: {
		ResidentVideo::ActorTile tile;
		if (!map && entry != kTakeItem)
			return say(kNoEffect, 6);
		if (!_video.readActorTile(hook, tile))
			return false;
		if (entry == kTakeItem)
			return tile.terrain & 0x80 ? collectItem(0) : say(kNothingToTake);
		const bool open = entry == kOpenDoor;
		if (tile.terrain != 2 && tile.terrain != 3)
			return say(kNoEffect, 6);
		if (open == (tile.terrain == 3))
			return say(open ? kAlreadyOpen : kAlreadyClosed, 6);
		_video.changeSceneTile(tile.cell, _video.sceneMap[(open ? kOpeningTiles : kClosingTiles) + tile.tile]);
		effect(open ? kOpening : kClosing);
		return true;
	}
	case kUseCamcorder:
		_player.set(kCamcorderState, 0);
		ram[kFaceItem] = 0;
		field(kFilmTicks) = kFilmLength;
		return true;
	case kManicureDoor:
	case kCutSurface:
	case kManicureOther:
	case kManicureLudo:
	case kUseShears:
		if (!map && entry == kManicureOther)
			return say(kNotHere);
		if (_wheel.itemCount(kShears) & 0x80)
			return say(kNoShears, 4);
		if (_player.get(kDamagedShears) & 0x80)
			return say(kAlreadyBroken, 4);
		effect(kSnip);
		if (entry == kCutSurface || entry == kManicureDoor) {
			_player.set(kDamagedShears, 0xff);
			effect(kBreakShears);
			return say(kShearsBroken, 2);
		}
		if (entry == kManicureOther)
			return say(kNoEffect, 9);
		if (entry == kManicureLudo && !map)
			return say(kNotHere);
		if (!nearLudo())
			return say(entry == kManicureLudo ? kNotClose : kNoEffect, 6);
		if (!(ram[ResidentVideo::kActorModes + 1] & ram[ResidentVideo::kActorModes + 2] & 0x80))
			return say(kGuardsPresent);
		_player.set(kBogNpcState, 0xff);
		ram[ResidentVideo::kDepthMotion] = 0xff;
		memset(ram + ResidentVideo::kActorModes, 0xff, 3);
		memset(ram + ResidentVideo::kVisibleModes, 0xff, 3);
		++ram[ResidentVideo::kSpriteRequest];
		_message = kLudoCard;
		return _video.beginCustomCard(*_overlay, kLudoFreed, true);
	case kHitLudo:
	case kAskLudo:
		if (!map)
			return say(kNotHere);
		if (entry == kHitLudo && !nearLudo())
			return say(kNoEffect, 6);
		return say(entry == kHitLudo ? kLudoHurt : kLudoReply, ram[kSpeechMargin]);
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
		field(kPeachTicks) = kPeachLength;
		return removeItem();
	case kApplyPerfume:
		return applyPerfume();
	case kLoadGame:
	case kSaveGame:
		slotAction = entry == kLoadGame ? kReadSlot : kWriteSlot;
		return true;
	case kUseRuleBook:
		if (map)
			_message = kPenaltyCard;
		return _video.loseTenMinutes();
	case kSpeakPassword:
		return speakPassword(kRefuseHelp, kSaveWord, kReleased);
	default:
		return false;
	}
}

}
