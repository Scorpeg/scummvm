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

enum VillageCommand {
	kGiveCup = 0x8d04, kOfferOther = 0x8d10, kGiveHelmet = 0x8d1f, kEatTicket = 0x8d3a,
	kEatPopcorn = 0x8d46, kAskGoblin = 0x8d60, kAskDoor = 0x8d6c, kCallGoblin = 0x8d76,
	kCallJareth = 0x8d9c, kCallLudo = 0x8daf, kCallElephant = 0x8dc2, kCongratulateElephant = 0x8ddd,
	kAdumbrateElephant = 0x8df3, kAdumbrateJareth = 0x8e0e, kAdumbrateDoor = 0x8e12,
	kAdumbrateWall = 0x8e15, kCloseDoor = 0x8e30, kCongratulateGoblin = 0x8e5e,
	kHitDoor = 0x8e72, kHitGoblin = 0x8e7c, kInsultGoblin = 0x8e9f, kOpenDoor = 0x8ebd,
	kTakeItem = 0x8ef2, kUseCamcorder = 0x8f06, kManicureDoor = 0x8f4e, kCutSurface = 0x8f51,
	kManicureOther = 0x8f67, kUseHelmet = 0x8f8d, kUsePlank = 0x903f, kTellTime = 0x9086,
	kEatPeach = 0x908a, kApplyPerfume = 0x909d, kLoadGame = 0x90a0, kSaveGame = 0x90a3,
	kUseRuleBook = 0x90a6, kSpeakPassword = 0x9b61
};

enum VillageData {
	kGuardRange = 0x8cc6, kFirstUpdate = 0x8cc7, kSpeaker = 0x8cc8, kFilmTicks = 0x8f05,
	kPeachTicks = 0x9089, kPronoun = 0x93df, kScentPronoun = 0x97ae, kScentEnding = 0x97c2,
	kHiddenWords = 0x97c6, kPause = 0x97d1, kRetreat = 0x97d3, kStun = 0x97d5,
	kStagger = 0x97d7, kRetreatDirections = 0x97d9, kStaggerDirections = 0x97e2,
	kStunPhase = 0x97ea, kTurnPending = 0x97ec, kTurnReady = 0x97ee, kChosenDirection = 0x97f0,
	kDisguise = 0x97f2, kScentDelay = 0x97f3, kElephantTiles = 0x9a4f, kPitInk = 0x9abb,
	kElephantAbsent = 0x9abc, kRowsLeft = 0x9abd, kDrawTarget = 0x9b23
};

enum VillageFields {
	kScreenX = 0x34, kScreenXHigh = 0x38, kScaleModes = 0x260, kHelmet = 0x264,
	kGuardStep = 0x2a0, kGuardSpeed = 0x336, kGuardHeading = 0x33a, kGuardBearing = 0x33e,
	kHookTerrain = 0x344, kExitEntry = 0x345, kExitScene = 0x346,
	kGap = 0x347, kDepthGap = 0x34b, kTerrainHooks = 0x355,
	kGapThreshold = 0x377, kDepthThreshold = 0x378, kFaceItem = 0x3a8
};

enum VillageSpeech {
	kTastyPopcorn = 0x90be, kEmptyBox = 0x90f9, kTastyTicket = 0x911a, kNothingToTake = 0x9159,
	kNotHere = 0x9174, kTooFar = 0x9186, kAlreadyOpen = 0x91a0, kAlreadyClosed = 0x91b6,
	kDrewElephant = 0x91cb, kAlreadyDrawn = 0x91e2, kJoking = 0x9232, kCannotDraw = 0x9249,
	kJarethBargain = 0x925e, kJarethTaunt = 0x928d, kCupReply = 0x92ec, kNoEffect = 0x9312,
	kElephantReply = 0x94ab, kWhatElephant = 0x94d9, kElephantAway = 0x950e,
	kNoShears = 0x9610, kHomeMovie = 0x962f, kShearsBroken = 0x965b, kAlreadyBroken = 0x9697,
	kInsultReply = 0x96af, kHitReply = 0x96b7, kPraiseReply = 0x96db, kGoblinReply = 0x96fe,
	kAcceptGift = 0x9719, kHelmetStuck = 0x9746, kLudoMissing = 0x9760, kLudoAway = 0x977b,
	kComing = 0x9791, kScentWarning = 0x97a6, kRefuseHelp = 0x9bc4, kSaveWord = 0x9bd9,
	kReleased = 0x9c06
};

enum VillageRules {
	kHoldPosition = 0xff, kFloorColor = 11, kClipCount = 36,
	kEdgeDepth = 22, kEdgeLeft = 91, kEdgeRight = 98, kExitTerrain = 10, kGuardStride = 8,
	kElephantHeight = 9, kElephantStart = 0xcd20,
	kStoneEntry = 29, kFastPace = 24, kNormalPace = 20, kSlowPace = 16, kSlowScore = 21,
	kScentMask = 0x7f, kScentMinimum = 0x3f,
	kShears = 21, kReach = 15, kHearing = 30, kStunTime = 30, kPraiseTime = 120,
	kFilmLength = 18, kPeachLength = 18, kPlankTone = 7, kPlankEffect = 49
};

enum VillageSounds {
	kOpening = 1, kClosing = 2, kGuardFootfall = 7, kClang = 9, kSnip = 11,
	kFallSound = 13, kLanding = 14, kAngry = 16, kFootstep = 24, kDrawing = 26,
	kFilmSound = 31, kBreakShears = 41, kHitSound = 45
};

} // namespace

bool RoomScript::villageTerrain(byte) {
	byte *ram = _sceneState.workRam;
	if (field(kPitInk) & 0x80) {
		ram[kScaleModes] = 1;
		ram[SceneState::kShapeDirty] = 0xff;
		_sceneState.sceneMap[kNarrowActors] = ram[SceneState::kActorWidthMode] = 0;
		field(kPitInk) = kFloorColor;
		if (_resident.appleRules) {
			memset(_video.appleClip, 0, sizeof(_video.appleClip));
		} else {
			_video.paintRoomFloor(kFloorColor);
			memset(ram + SceneState::kClipDepth, 0, kClipCount);
		}
		ram[kExitScene] = kStoneFaces;
		ram[kExitEntry] = kStoneEntry;
	} else {
		ram[kHookTerrain] = 0;
		if (!(ram[SceneState::kSceneSetup] & 0x80) && _player.actors[kPlayerActor].depth >= kEdgeDepth &&
			frontActorX() >= kEdgeLeft && frontActorX() < kEdgeRight && !(field(kElephantAbsent) & 0x80))
			ram[kHookTerrain] = kExitTerrain;
	}
	return true;
}

void RoomScript::drawPitElephant() {
	if (!(field(kElephantAbsent) & 0x80))
		return;
	field(kElephantAbsent) = 0;
	if (_resident.appleRules) {
		_video.drawAppleElephant(&field(kElephantTiles));
		field(kRowsLeft) = 0;
		effect(kDrawing);
		return;
	}
	uint dest = kElephantStart;
	uint source = kElephantTiles;
	for (field(kRowsLeft) = kElephantHeight; field(kRowsLeft); --field(kRowsLeft)) {
		_video.drawElephantRow(dest, &field(source));
		source += ResidentVideo::kElephantWidth;
		dest += kScreenColumns;
	}
	field(kDrawTarget) = byte(dest);
	field(kDrawTarget + 1) = dest >> 8;
	effect(kDrawing);
}

void RoomScript::steerVillageGuard(byte guard) {
	byte *ram = _sceneState.workRam;
	byte &heading = ram[kGuardHeading + guard];
	const byte bearing = ram[kGuardBearing + guard];
	byte &pending = field(kTurnPending + guard);
	byte &ready = field(kTurnReady + guard);
	byte &chosen = field(kChosenDirection + guard);
	const bool disguised = !(field(kDisguise) & 0x80);
	if (ram[SceneState::kActorAction + 1 + guard] != ram[SceneState::kNpcIdleAction]) {
		if (pending & 0x80)
			heading = chosen = disguised ? (_player.stepSeed() & 7) + 1 : bearing;
		else
			ready = 0;
	} else if (!bearing) {
		if (_goblinCapture && (_player.actorUpdateGate & 0x80)) {
			field(kPause + guard) = kHoldPosition;
			ram[SceneState::kDepthMotion] = 0;
		} else {
			heading = 0;
		}
	} else if (!((ready | pending) & 0x80)) {
		ready = pending = 0xff;
		heading = disguised ? (_player.stepSeed() & 7) + 1 : bearing;
	} else {
		if (guard) {
			if (++chosen == 9)
				chosen = 1;
		} else if (!--chosen) {
			chosen = 8;
		}
		heading = chosen;
		pending = 0;
		ready = 0xff;
	}
}

void RoomScript::moveVillageGuard(byte guard) {
	byte *ram = _sceneState.workRam;
	if (!(ram[SceneState::kSceneSetup] & 0x80))
		return;
	byte &heading = ram[kGuardHeading + guard];
	byte &pose = ram[SceneState::kPoseRamp + guard + 1];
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
		steerVillageGuard(guard);
	} else if (pause != kHoldPosition) {
		--pause;
		heading = 0;
	}
}

bool RoomScript::updateVillage() {
	byte *ram = _sceneState.workRam;
	if (field(kFirstUpdate) & 0x80) {
		field(kFirstUpdate) = 0;
		_video.restoreWheelColors();
		if (!_wheel.openRoom(_record, _resident, _player.currentScene, _player.beggarHint,
							 &field(kHiddenWords), kPause - kHiddenWords))
			return false;
		ram[kGuardHeading] = ram[kGuardHeading + 1] = 5;
		field(kPause) = field(kPause + 1) = 0;
		ram[kHelmet + 1] = 1;
		ram[SceneState::kActorInks + 1] = 7;
		const byte score = _player.donationScore;
		const byte pace = score < kSlowScore ? kNormalPace : kSlowPace;
		ram[kGuardSpeed] = ram[kGuardSpeed + 1] = score & 0x80 ? byte(kFastPace) : pace;
		ram[kHelmet + 2] = 0xff;
		ram[SceneState::kActorInks + 2] = 2;
		ram[kTerrainHooks] = 1;
		if (_player.playerSex) {
			field(kPronoun) = field(kScentPronoun) = kFemalePronoun;
			field(kScentEnding) = 'e';
			field(kScentEnding + 1) = 'r';
		}
		ram[kDepthThreshold] = 5;
		ram[kGapThreshold] = 10;
	}
	if (ram[SceneState::kDepthMotion] & 0x80) {
		byte sound = ram[SceneState::kPoseSteps + 1] == 3 ? kFootstep : 0;
		for (byte guard = 0; guard < 2; ++guard) {
			const byte step = ram[kGuardStep + guard * kGuardStride];
			if ((ram[SceneState::kSceneSetup] & ram[SceneState::kPoseRamp + guard + 1] & 0x80) &&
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
	return finishVillageTick();
}

bool RoomScript::finishVillageTick() {
	byte *ram = _sceneState.workRam;
	if (!(field(kFilmTicks) & 0x80)) {
		const byte previous = field(kFilmTicks)--;
		if (!previous) {
			--ram[kFaceItem];
			if (!say(kHomeMovie))
				return false;
		} else if (previous == 16) {
			effect(kFilmSound);
		}
	}
	if (ram[SceneState::kPoseRamp + 2] == 6 || ram[SceneState::kPoseRamp + 1] == 6) {
		effect(kClang);
		_video.clearSpeechRows();
	}
	field(kDisguise) = 0xff;
	if (!_player.avatarInkOverride) {
		if (!(ram[kHelmet] & 0x80))
			field(kDisguise) = ram[kHelmet];
	} else if ((ram[SceneState::kSceneSetup] & 0x80) && !(field(kScentDelay) & 0x80) && (--field(kScentDelay) & 0x80)) {
		field(kScentDelay) = (_player.stepSeed() & kScentMask) | kScentMinimum;
		if (!villageReply(kScentWarning))
			return false;
	}
	moveVillageGuard(0);
	moveVillageGuard(1);
	const byte phase = ram[SceneState::kDepthMotion];
	if (phase < 2)
		effect(kOpening);
	else if (phase == 2 || phase == 8)
		effect(phase == 2 ? kFallSound : kLanding);
	return true;
}

bool RoomScript::villageReply(uint16 text) {
	const byte *ram = _sceneState.workRam;
	const byte group = ram[SceneState::kActorOrder + field(kSpeaker)];
	const byte x = ram[byte(kScreenX + group)];
	byte margin = x < 40 ? 2 : MIN<int>((x - 40) / 4, 33);
	if (ram[byte(kScreenXHigh + group)])
		margin = ram[kGap + 2] & 0x80 ? 2 : 33;
	return say(text, margin);
}

bool RoomScript::villageCommand(uint16 entry) {
	byte *ram = _sceneState.workRam;
	const bool map = ram[SceneState::kSceneSetup] & 0x80;
	Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
	if (entry == kAskDoor || entry == kAdumbrateDoor || entry == kHitDoor || entry == kManicureDoor) {
		const ResidentVideo::GuardResult result = _video.checkTerrain(hook);
		if (result != ResidentVideo::kAllowed)
			return result == ResidentVideo::kRefused;
	}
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
		while (actor && (!(ram[SceneState::kPoseRamp + actor] & 0x80) ||
			   ABS(int(int8(ram[kGap + actor]))) >= range || ABS(int(int8(ram[kDepthGap + actor]))) >= range))
			--actor;
		if (!actor)
			return say(kTooFar);
		field(kSpeaker) = actor;
		const byte guard = actor - 1;
		if (entry == kGiveCup)
			return villageReply(kCupReply);
		if (entry == kGiveHelmet && !(ram[kHelmet] & 0x80))
			return say(kHelmetStuck);
		if (entry == kGiveHelmet || entry == kOfferOther)
			return villageReply(kAcceptGift) && removeItem();
		if (entry == kAskGoblin)
			return villageReply(kGoblinReply);
		if (entry == kCongratulateGoblin) {
			field(kPause + guard) = kPraiseTime;
			if (!villageReply(kPraiseReply))
				return false;
			_player.raiseScore();
			return true;
		}
		field(kStagger + guard) = 3;
		if (entry == kHitGoblin) {
			field(kStun + guard) = kStunTime;
			field(kPause + guard) = 0;
			effect(kHitSound);
			if (!villageReply(kHitReply))
				return false;
		} else {
			field(kPause + guard) = 6;
			if (!villageReply(kInsultReply))
				return false;
			effect(kAngry);
		}
		_player.lowerScore();
		return true;
	}
	case kCallGoblin: {
		bool found = false;
		for (int actor = 2; actor > 0; --actor) {
			if (!(ram[SceneState::kActorModes + actor] & 0x80)) {
				field(kPause + actor) = 0;
				field(kSpeaker) = actor;
				found = true;
			}
		}
		return found ? villageReply(kComing) : say(kTooFar);
	}
	case kEatTicket:
		return removeItem() && say(kTastyTicket, 12);
	case kEatPopcorn:
		if (_player.popcornEaten & 0x80)
			return say(kEmptyBox, 2);
		_player.popcornEaten = 0xff;
		return say(kTastyPopcorn, 2);
	case kAskDoor:
	case kHitDoor:
		return say(kNoEffect);
	case kCallJareth:
		return say(map ? kJarethTaunt : kJarethBargain);
	case kCallLudo:
		return say(_player.bogNpcState & 0x80 ? kLudoAway : kLudoMissing);
	case kCallElephant:
		if (!_player.elephantDrawn)
			return say(kWhatElephant);
		if (map)
			return say(kElephantAway);
		drawPitElephant();
		return true;
	case kCongratulateElephant:
		_player.raiseScore();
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
	case kAdumbrateWall: {
		const byte old = _player.wallDrawing;
		_player.wallDrawing = old ^ 1;
		return say(old ? kCannotDraw : kJoking);
	}
	case kCloseDoor:
	case kOpenDoor:
	case kTakeItem: {
		SceneState::ActorTile tile;
		if (!map && entry != kTakeItem)
			return say(kNoEffect);
		if (!_sceneState.readActorTile(hook, tile))
			return false;
		if (entry == kTakeItem)
			return tile.terrain & 0x80 ? collectItem(0) : say(kNothingToTake);
		const bool open = entry == kOpenDoor;
		if (tile.terrain != 2 && tile.terrain != 3)
			return say(kNoEffect);
		if (open == (tile.terrain == 3))
			return say(open ? kAlreadyOpen : kAlreadyClosed);
		_sceneState.changeSceneTile(tile.cell, _sceneState.sceneMap[(open ? kOpeningTiles : kClosingTiles) + tile.tile]);
		effect(open ? kOpening : kClosing);
		return true;
	}
	case kUseCamcorder:
		_player.camcorderState = 0;
		ram[kFaceItem] = 0;
		field(kFilmTicks) = kFilmLength;
		return true;
	case kManicureDoor:
	case kCutSurface:
	case kManicureOther:
		if (entry == kManicureOther && map)
			return say(kNotHere);
		if (_wheel.itemCount(kShears) & 0x80)
			return say(kNoShears);
		if (_player.damagedShears & 0x80)
			return say(kAlreadyBroken);
		effect(kSnip);
		if (entry == kManicureOther)
			return say(kNoEffect);
		_player.damagedShears = 0xff;
		effect(kBreakShears);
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
		field(kPeachTicks) = kPeachLength;
		return removeItem();
	case kApplyPerfume:
		return applyPerfume();
	case kLoadGame:
	case kSaveGame:
		_slotAction = entry == kLoadGame ? kReadSlot : kWriteSlot;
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

} // namespace Labyrinth
