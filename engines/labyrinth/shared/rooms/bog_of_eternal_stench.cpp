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

enum BogCommand {
	kGiveItem = 0x90a6, kEatTicket = 0x90c3, kEatPopcorn = 0x90cd, kCallRocks = 0x90e7,
	kAdumbrateJareth = 0x9165, kUseCamcorder = 0x916a, kManicureRocks = 0x91b3, kManicureOther = 0x91c9,
	kUseShears = 0x91d5, kAskLudo = 0x91e1, kAskSirDidymus = 0x91ed, kCallLudo = 0x9217,
	kCallSirDidymus = 0x9247, kCongratulateSirDidymus = 0x92a5, kDropCup = 0x92b1, kDropHelmet = 0x92ba,
	kDropLog = 0x92d1, kDropRock = 0x92f4, kDropRuleBook = 0x9304, kDropOther = 0x9321,
	kGiveRuleBook = 0x9376, kGivePeach = 0x9396, kHitLudo = 0x94a1, kInsultLudo = 0x94d8,
	kProvokeDidymus = 0x94e4, kManicureLudo = 0x9525, kManicureSirDidymus = 0x9531, kUseLeg = 0x954f,
	kUseHelmet = 0x955b, kUsePlank = 0x95c4, kTellTime = 0x95cd, kEatPeach = 0x95d1, kUsePerfume = 0x95e4,
	kLoadGame = 0x95f9, kSaveGame = 0x95fc, kUseRuleBook = 0x95ff
};

enum BogData {
	kTargetOffset = 0x8d4a, kSpeechTicks = 0x8ed3, kBridgeTile = 0x8ed4, kLudoHits = 0x8ed5,
	kFirstUpdate = 0x8ed7, kGreetingPending = 0x8ed8, kDistance = 0x8ed9, kLudoAbsent = 0x8eda,
	kQuestion = 0x8edb, kRockBlocked = 0x8edc, kRockTicks = 0x8edd, kCollapseTicks = 0x8ede,
	kIdlePose = 0x8edf, kIdleTicks = 0x8ee0, kPeaches = 0x8ee1, kReaction = 0x8ee2, kAngry = 0x8ee3,
	kImmersed = 0x8ee4, kLeaveTicks = 0x8ee5, kBridgeLoad = 0x8ee6, kOffBridge = 0x8ee7, kCupCount = 0x8ee8,
	kSplashFlag = 0x8ee9, kLudoRoute = 0x8eea, kPerfumeSteps = 0x8eeb, kNearExit = 0x8eec,
	kNearEntry = 0x8eed, kFarExit = 0x8eee, kUnbalanced = 0x8eef, kSplashTicks = 0x8ef0,
	kSpeakingPoses = 0x8f75, kRestingPoses = 0x8f78, kFilmTicks = 0x9169, kQuestionHigh = 0x920e,
	kQuestionLow = 0x9211, kQuestionTicks = 0x9214, kHitHigh = 0x94d0, kHitLow = 0x94d4,
	kPeachTicks = 0x95d0, kHiddenWords = 0x9fce
};

enum BogFields {
	kNpcVisibleMode = 0x73, kHeadOffset = 0x220, kNpcMode = 0x24a, kSplashMode = 0x24b, kHelmet = 0x264,
	kVerticalHeading = 0x28f, kPlayerStep = 0x298, kNpcStep = 0x2a8, kNpcSpeed = 0x337, kNpcHeading = 0x33b,
	kNpcBearing = 0x33f, kNpcGap = 0x349, kNpcIdleAction = 0x34f, kNpcWalkAction = 0x350,
	kNpcDepthUp = 0x351, kNpcDepthDown = 0x352, kGapThreshold = 0x377, kDepthThreshold = 0x378,
	kBogCentre = 0x389, kBogDepth = 0x38a, kHeldItem = 0x3a8, kBogExit = 0x180, kBogEntry = 0x190
};

enum BogSpeech {
	kTooFar = 0x0da1, kPopcorn = 0x9617, kEmptyBox = 0x962f, kTicket = 0x9650,
	kNotHere = 0x9695, kLudoAway = 0x96db, kNoRocks = 0x96fb, kRefused = 0x972e,
	kNoEffect = 0x9754, kNoShears = 0x9882, kShearsBroken = 0x98a1, kAlreadyBroken = 0x98dd,
	kHomeMovie = 0x98f5, kHelmetStuck = 0x9945, kCongrats = 0x995f, kGreeting = 0x998e,
	kRules = 0x9a63, kLance = 0x9aa4, kFirstPeach = 0x9ab7, kMorePeach = 0x9ad3,
	kSecondPeach = 0x9af7, kRockCall = 0x9b0b, kFellIn = 0x9b5f, kStillSmelly = 0x9bc4,
	kScentCancelled = 0x9c1a, kBookReply = 0x9cb4, kLudoLeaves = 0x9ccc, kAlreadyHere = 0x9cda,
	kLudoReply = 0x9cf0, kDistantGuard = 0x9cfd, kGuardTrim = 0x9d11, kGuardWarning = 0x9d44,
	kGuardTaunt = 0x9d6e, kGuardAnswer = 0x9dad, kLogBridge = 0x9dbb, kLostItem = 0x9ddf,
	kLudoRefusal = 0x9e18, kLudoInsult = 0x9e29, kOutOfReach = 0x9e40, kLostPerfume = 0x9e56,
	kCallingLudo = 0x9e7c, kScentExpired = 0x9e8c, kHelmetOff = 0x9ec1, kBalanced = 0x9ed5,
	kGuardAsleep = 0x9ef7, kGuardGone = 0x9f46, kGuardStrike = 0x9f90, kLudoRefuses = 0x9c83
};

enum BogRules {
	kBridgeCell = 2, kRockCell = 3, kBridgeTerrain = 13, kBrokenBridge = 3, kLogGap = 5, kLogTile = 6,
	kCupItem = 5, kPerfumeItem = 14, kRockItem = 19, kShears = 21,
	kActionTicks = 18, kScentDelay = 20, kGreetingRange = 14, kStrikeRange = 15,
	kTalkRange = 28, kTalkDepth = 41, kGiftRange = 21, kSpecialGiftRange = 32,
	kAppleTalkRange = 23, kAppleStrikeRange = 13, kAppleGreetingRange = 20, kLudoGreetingRange = 25,
	kAppleRockCue = 3, kC64RockCue = 15,
	kSplash = 33, kDropSound = 37, kFootfall = 24, kNpcFootfall = 25, kBridgeStep = 35,
	kCollapseSound = 39, kLanceSound = 23, kRockSound = 29, kClang = 9, kSnip = 11,
	kSnap = 41, kFilmSound = 31, kPeachSound = 45, kPeachEcho = 16, kPlankTone = 7, kPlankEffect = 49,
	kBogInk = 9, kBogAction = 10, kSplashStart = 8, kSplashX = 158, kExitDepth = 28,
	kCentreStart = 24, kCentreEnd = 40, kMinDepth = 32, kMaxDepth = 104, kWaterLine = 24,
	kBankSlope = 0xd4, kLowestOffset = 0xc8, kBridgeUnderflow = 0xf6, kClearedTextPage = 0xff00,
	kImmersion = 0xf8, kPocketDepth = 0xde, kLudoApproach = 1, kLudoRetreat = 2,
	kFirstGift = 1, kSleep = 2, kDismiss = 3, kStrike = 4
};

} // namespace

bool RoomScript::bogReply(uint16 text, byte ticks) {
	field(kSpeechTicks) = ticks;
	return say(text, ticks);
}

void RoomScript::weighRocks() {
	const byte load = _wheel.itemCount(kRockItem) - 2;
	field(kBridgeLoad) = !load || (load & 0x80) ? 1 : load;
}

void RoomScript::checkPerfume() {
	if (_player.avatarInkOverride == 1)
		field(kPerfumeSteps) = kScentDelay;
}

void RoomScript::checkLudoScent() {
	if (!field(kLudoAbsent) && _player.avatarInkOverride)
		field(kLeaveTicks) = kScentDelay;
}

bool RoomScript::initBog() {
	field(kFirstUpdate) = 0;
	_video.restoreWheelColors();
	if (!_wheel.openRoom(_record, _resident, _player.currentScene, _player.beggarHint,
						 &field(kHiddenWords), kBogEnd - kHiddenWords))
		return false;
	checkPerfume();
	byte *ram = _sceneState.workRam;
	if (_player.bogNpcState & 0x80) {
		_player.didymusState = _player.bogNpcState;
		ram[kNpcSpeed] = 14;
		ram[kNpcIdleAction] = 0;
		ram[kNpcWalkAction] = 2;
		ram[kNpcDepthUp] = 3;
		ram[kNpcDepthDown] = 4;
		_sceneState.sceneMap[kBogExit] = field(kFarExit) = field(kNearExit) = kForestReturn;
		_sceneState.sceneMap[kBogEntry] = field(kNearEntry) = 3;
		ram[kDepthThreshold] = 5;
		ram[kGapThreshold] = 7;
	} else {
		field(kFarExit) = kForest;
		if (_player.didymusState & 0x80)
			ram[kNpcMode] = ram[kNpcVisibleMode] = _player.didymusState;
		else
			_player.didymusState = 0;
		ram[kDepthThreshold] = 120;
		ram[kGapThreshold] = 10;
	}
	if (!_player.bogCounter) {
		_player.bogCounter = 0xff;
		field(kCollapseTicks) = 0xff;
	}
	weighRocks();
	field(kCupCount) = _wheel.itemCount(kCupItem);
	return true;
}

void RoomScript::placeBogPlayer() {
	byte *ram = _sceneState.workRam;
	const byte depth = _player.actors[kPlayerActor].depth;
	ram[kBogCentre] = field(kOffBridge) = 0xff;
	ram[kBogDepth] = depth >= kMinDepth && depth < kMaxDepth ? 0 : 0xff;
	Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
	SceneState::ActorTile tile;
	if (!_sceneState.readActorTile(hook, tile))
		return;
	byte x = _player.actors[kPlayerActor].xLow;
	if (tile.terrain == kBridgeTerrain) {
		const byte offset = x & 63;
		if (offset >= kCentreStart && offset < kCentreEnd)
			ram[kBogCentre] = ram[kHeadOffset] = field(kSplashFlag) = 0;
		if (!ram[kBogDepth] && (ram[kBogCentre] || ((field(kUnbalanced) & 0x80) && ram[kVerticalHeading]))) {
			if (offset >= 12 && offset < 32)
				--x;
			else if (offset >= 32 && offset < 52)
				++x;
			_player.actors[kPlayerActor].xLow = x;
		}
	}
	byte target = depth <= kWaterLine ? 0 : byte(kWaterLine - depth);
	if (target && target < kBankSlope) {
		const byte high = _player.actors[kPlayerActor].xHigh;
		if ((high & 0x80) || (!high && x < 80)) {
			if (target < kLowestOffset)
				target = kLowestOffset;
		} else {
			const byte rise = ~target;
			target = rise >= 88 ? 0 : byte(rise - 88);
		}
	}
	field(kTargetOffset) = target;
	byte &head = ram[kHeadOffset];
	if (!target || (head && head < target))
		head = target;
	else if (head != target && ram[kBogCentre])
		head -= 2;
}

void RoomScript::advanceSplash() {
	byte &ticks = field(kSplashTicks);
	byte &mode = _sceneState.workRam[kSplashMode];
	if (--ticks & 0x80) {
		mode = ticks;
		const byte delay = _player.stepSeed() & 63;
		ticks = _resident.appleRules ? 4 + ((delay + 1) >> 1) : delay | kSplashStart;
	} else if (ticks == 7) {
		mode = 0;
		if (field(kRockTicks) & 0x80)
			effect(kDropSound);
		_player.actors[kItemActor].depth = (_player.stepSeed() & 63) + 36;
		if (!_player.bogCounter)
			return;
		const uint16 playerX = (_player.actors[kPlayerActor].xHigh << 8) | _player.actors[kPlayerActor].xLow;
		uint16 x;
		do {
			const byte random = _player.stepSeed() & 127;
			x = playerX + random + _player.seedWrapped() - 64;
		} while ((x >= 143 && x < 177) || (x >= 201 && x < 242));
		_player.actors[kItemActor].xLow = byte(x);
		_player.actors[kItemActor].xHigh = x >> 8;
	} else if (ticks < 7) {
		++mode;
	}
}

void RoomScript::playBogSteps() {
	if (field(kSplashTicks) < kSplashStart)
		return;
	const byte *ram = _sceneState.workRam;
	byte sound = 0;
	if (ram[kPlayerStep] == 3) {
		if (!(ram[kHeadOffset] & 0x80))
			sound = kFootfall;
		if (!field(kOffBridge) && _player.bogCounter)
			sound = kBridgeStep;
	}
	if (ram[kNpcStep] == 1)
		sound = kNpcFootfall;
	if (sound)
		effect(sound);
}

void RoomScript::collapseBridge() {
	const byte ticks = --field(kCollapseTicks);
	if (ticks & 0x80) {
		_player.bogCounter = ticks;
		return;
	}
	if (ticks == 52) {
		effect(kCollapseSound);
		return;
	}
	if (ticks == 42) {
		_sceneState.changeSceneTile(kBridgeCell, kBrokenBridge);
		if (!field(kOffBridge))
			++field(kSplashFlag);
		effect(kSplash);
	} else if (ticks >= 38 || (field(kSplashTicks) && !(field(kSplashTicks) & 0x80))) {
		return;
	}
	field(kSplashTicks) = kSplashStart;
	_player.actors[kItemActor].xHigh = 0;
	_player.actors[kItemActor].xLow = kSplashX;
}

bool RoomScript::setBogInk(byte ink, uint16 text) {
	_sceneState.workRam[SceneState::kActorInks] = ink;
	++_sceneState.workRam[SceneState::kSpriteRequest];
	checkLudoScent();
	return say(text);
}

bool RoomScript::loseBogScent(uint16 text) {
	--_player.avatarInkOverride;
	return setBogInk(kBogInk, text);
}

bool RoomScript::enterBog() {
	if (field(kImmersed) & 0x80)
		return true;
	field(kImmersed) = 0xff;
	if (!field(kSplashFlag)) {
		_sceneState.workRam[SceneState::kActorAction] = kBogAction;
		effect(kSplash);
		--field(kSplashFlag);
	}
	const byte scent = _player.avatarInkOverride;
	if (!scent)
		return loseBogScent(kFellIn);
	if (scent & 0x80)
		return setBogInk(kBogInk, kStillSmelly);
	_player.avatarInkOverride = scent - 1;
	return setBogInk(_player.playerColor, kScentCancelled);
}

bool RoomScript::reactDidymus(byte reaction) {
	field(kReaction) = 0;
	if (reaction == kFirstGift)
		return bogReply(kMorePeach, 18);
	uint16 text;
	if (reaction == kStrike) {
		_player.actors[kPlayerActor].depth = _resident.appleRules ? 50 : 40;
		if (_player.actors[kPlayerActor].xLow >= 108)
			_player.actors[kPlayerActor].xLow = 98;
		effect(kLanceSound);
		text = kGuardStrike;
		_message = kLanceCard;
	} else {
		if (reaction == kSleep) {
			_player.didymusState = 1;
			text = kGuardAsleep;
		} else if (reaction == kDismiss) {
			_player.didymusState = 0xff;
			text = kGuardGone;
		} else {
			_player.didymusState = 0;
			text = kClearedTextPage | reaction;
		}
		_sceneState.workRam[kNpcMode] = _sceneState.workRam[kNpcVisibleMode] = 0xff;
		_message = kDidymusCard;
	}
	return _video.beginCustomCard(*_overlay, text, false);
}

void RoomScript::idleDidymus() {
	const byte random = _player.stepSeed();
	if (random < 7) {
		field(kIdleTicks) = random;
		field(kIdlePose) = random & 1 ? 9 : 8;
	}
	if (field(kIdleTicks)) {
		--field(kIdleTicks);
		_sceneState.workRam[kNpcIdleAction] = field(kIdlePose);
	}
}

bool RoomScript::animateDidymus() {
	byte bearing = _sceneState.workRam[kNpcBearing] - 4;
	if (bearing & 0x80)
		bearing = 0;
	else if (bearing > 2)
		bearing = 2;
	byte &pose = _sceneState.workRam[kNpcIdleAction];
	pose = field(kRestingPoses + bearing);
	const byte previous = field(kSpeechTicks);
	if (previous) {
		if (--field(kSpeechTicks)) {
			pose = field(kAngry) && !(previous & 1) ? 3 : field(kSpeakingPoses + bearing);
			return true;
		}
		field(kAngry) = 0;
		_video.clearSpeechRows();
		if (field(kReaction) && !reactDidymus(field(kReaction)))
			return false;
		if (cardVisible())
			return true;
	}
	idleDidymus();
	return true;
}

bool RoomScript::callBogRocks() {
	if (field(kLudoAbsent) & 0x80)
		return say(kNoRocks);
	field(kRockBlocked) = 1;
	field(kRockTicks) = _resident.appleRules ? 8 : 20;
	if (_sceneState.workRam[SceneState::kPlayerCell] >= kBridgeCell) {
		const byte tile = field(kBridgeTile) = _sceneState.sceneMap[kRockCell];
		if (_sceneState.sceneMap[kOpeningTiles + tile] != tile)
			field(kRockBlocked) = 0;
	}
	return true;
}

bool RoomScript::advanceRockCall() {
	_sceneState.workRam[kNpcHeading] = 0;
	const byte ticks = --field(kRockTicks);
	if (ticks & 0x80)
		return true;
	_sceneState.workRam[kNpcIdleAction] = ticks < (_resident.appleRules ? 2 : 8) ? 6 : 5;
	if (ticks != (_resident.appleRules ? 1 : 4))
		return true;
	if (field(kRockBlocked))
		return say(kNoEffect);
	const byte tile = field(kBridgeTile) = _sceneState.sceneMap[kRockCell];
	_sceneState.changeSceneTile(kRockCell, _sceneState.sceneMap[kOpeningTiles + tile]);
	effect(kSplash);
	return say(kRockCall);
}

bool RoomScript::moveBogLudo() {
	byte &heading = _sceneState.workRam[kNpcHeading];
	byte &pose = _sceneState.workRam[kNpcIdleAction];
	const byte distance = field(kDistance);
	if (field(kLudoRoute) == kLudoRetreat) {
		heading = distance < 50 ? 6 : 0;
		return true;
	}
	if (field(kLudoAbsent) & 0x80) {
		if (field(kLudoRoute) == kLudoApproach) {
			heading = 2;
			if (distance < (_resident.appleRules ? kAppleGreetingRange : kLudoGreetingRange)) {
				field(kLudoAbsent) = field(kLudoRoute) = 0;
				return bogReply(kLudoReply, 6);
			}
		}
		return true;
	}
	if (!(field(kLeaveTicks) & 0x80) && !--field(kLeaveTicks)) {
		heading = 6;
		field(kLudoRoute) = kLudoRetreat;
		field(kLudoAbsent) = 0xff;
		return bogReply(kLudoLeaves, 4);
	}
	if (!(field(kRockTicks) & 0x80)) {
		if (field(kRockTicks) == (_resident.appleRules ? kAppleRockCue : kC64RockCue))
			effect(kRockSound);
		return advanceRockCall();
	}
	if (field(kSpeechTicks)) {
		pose = 1;
		heading = 0;
		if (!--field(kSpeechTicks)) {
			pose = 0;
			_video.clearSpeechRows();
		}
		return true;
	}
	heading = _sceneState.workRam[kNpcBearing];
	if ((heading == 1 || heading >= 7) && _player.actors[kNpcActor].depth >= 24)
		heading = 0;
	if (distance < (_resident.appleRules ? kAppleStrikeRange : kStrikeRange))
		pose = heading = 0;
	return true;
}

bool RoomScript::updateBog() {
	if (field(kFirstUpdate) & 0x80)
		return initBog();
	advanceSplash();
	const byte *ram = _sceneState.workRam;
	field(kOffBridge) = 0xff;
	if (ram[kBogDepth] & 0x80)
		field(kSplashFlag) = ram[kBogDepth];
	if ((ram[kBogDepth] | ram[kBogCentre] | ram[SceneState::kPlayerCell]) == kBridgeCell) {
		const byte remaining = _player.bogCounter - field(kBridgeLoad);
		_player.bogCounter = remaining >= kBridgeUnderflow ? 0 : remaining;
		field(kOffBridge) = 0;
	}
	playBogSteps();
	if (!(field(kPeachTicks) & 0x80)) {
		const byte previous = field(kPeachTicks)--;
		if (previous == 17 || previous == 14)
			effect(previous == 17 ? kPeachSound : kPeachEcho);
		if (!previous)
			return showCard(kPeachCard);
	}
	return finishBogTick();
}

bool RoomScript::finishBogTick() {
	if (_bogCard) {
		const byte card = _bogCard;
		_bogCard = 0;
		return resumeDidymus(card == kLanceCard);
	}
	byte *ram = _sceneState.workRam;
	if (!(field(kFilmTicks) & 0x80)) {
		const byte previous = field(kFilmTicks)--;
		if (!previous) {
			--ram[kHeldItem];
			if (!say(kHomeMovie))
				return false;
		} else if (previous == 16) {
			effect(kFilmSound);
		}
	}
	const bool nearExit = _player.actors[kPlayerActor].depth < kExitDepth;
	_sceneState.sceneMap[kBogExit] = field(nearExit ? kNearExit : kFarExit);
	_sceneState.sceneMap[kBogEntry] = nearExit ? field(kNearEntry) : 3;
	const byte head = ram[kHeadOffset];
	if (head & 0x80) {
		if (head < kImmersion && !enterBog())
			return false;
		if (head < kPocketDepth && !(_wheel.itemCount(kPerfumeItem) & 0x80)) {
			if (!removeItemAt(kPerfumeItem) || !say(kLostPerfume))
				return false;
		}
	} else {
		field(kImmersed) = head;
	}
	const byte gap = ram[kNpcGap];
	const byte distance = field(kDistance) = gap & 0x80 ? byte(0 - gap) : gap;
	if (!_player.bogNpcState) {
		if (distance < kGreetingRange && (field(kGreetingPending) & 0x80)) {
			++field(kGreetingPending);
			if (!bogReply(kGreeting, 28))
				return false;
		}
		if (distance >= (_resident.appleRules ? kAppleTalkRange : kTalkRange)) {
			field(kGreetingPending) = 0xff;
			field(kSpeechTicks) = 0;
		}
	}
	if ((field(kImmersed) & 0x80) && !(field(kPerfumeSteps) & 0x80) && ram[kPlayerStep] &&
		(--field(kPerfumeSteps) & 0x80) && !loseBogScent(kScentExpired))
		return false;
	if (!_player.didymusState && !animateDidymus())
		return false;
	return cardVisible() || finishBogCrossing();
}

bool RoomScript::resumeDidymus(bool struck) {
	++_sceneState.workRam[SceneState::kSpriteRequest];
	if (struck) {
		++field(kSplashFlag);
		if (!_resident.appleRules && !enterBog())
			return false;
	}
	idleDidymus();
	return finishBogCrossing();
}

bool RoomScript::finishBogCrossing() {
	if ((_player.bogNpcState & 0x80) && !moveBogLudo())
		return false;
	const byte depth = _player.actors[kPlayerActor].depth;
	if (!field(kCupCount) && !field(kOffBridge) && depth >= 50 && depth < 90)
		_player.bogCounter = 0;
	if (!_player.bogCounter)
		collapseBridge();
	return true;
}

bool RoomScript::dropBogItem() {
	if (!removeItem())
		return false;
	effect(kDropSound);
	return true;
}

bool RoomScript::bogCommand(uint16 entry) {
	byte *ram = _sceneState.workRam;
	const byte distance = field(kDistance);
	const byte guard = _player.didymusState;
	const byte rescued = _player.bogNpcState;
	const byte talkRange = _resident.appleRules ? kAppleTalkRange : kTalkRange;
	const byte strikeRange = _resident.appleRules ? kAppleStrikeRange : kStrikeRange;
	const bool deep = _player.actors[kPlayerActor].depth >= kTalkDepth;
	switch (entry) {
	case kAskSirDidymus:
	case kCallSirDidymus:
	case kCongratulateSirDidymus:
	case kManicureSirDidymus:
		if (guard)
			return say(kNotHere);
		if (distance >= talkRange || deep) {
			field(kSpeechTicks) = 8;
			return say(kDistantGuard);
		}
		break;
	case kAskLudo:
	case kHitLudo:
	case kInsultLudo:
	case kManicureLudo:
		if (field(kLudoAbsent) || distance >= talkRange || deep)
			return say(rescued ? kOutOfReach : kLudoAway);
		break;
	case kGiveItem:
	case kGiveRuleBook:
	case kGivePeach:
		if (!withinRange(entry == kGiveItem ? kGiftRange : kSpecialGiftRange))
			return say(kTooFar);
		if (deep)
			return say(kOutOfReach);
		if (guard)
			return bogReply(kLudoRefusal, 8);
		if (entry == kGiveItem)
			return bogReply(kRefused, 8);
		if (!removeItem())
			return false;
		if (entry == kGiveRuleBook)
			return bogReply(kBookReply, 8);
		field(kReaction) = ++field(kPeaches);
		return bogReply(field(kPeaches) == 1 ? kFirstPeach : kSecondPeach, 10);
	case kDropCup:
	case kDropHelmet:
	case kDropLog:
	case kDropRock:
	case kDropRuleBook:
	case kDropOther:
		if (!dropBogItem())
			return false;
		break;
	case kManicureRocks:
	case kManicureOther:
	case kUseShears:
		if (_wheel.itemCount(kShears) & 0x80)
			return say(kNoShears);
		if (_player.damagedShears & 0x80)
			return say(kAlreadyBroken);
		effect(kSnip);
		if (entry == kManicureOther)
			return say(kNotHere, 9);
		if (entry == kUseShears)
			return say(kNoEffect, 6);
		_player.damagedShears = 0xff;
		effect(kSnap);
		return say(kShearsBroken, 2);
	}

	switch (entry) {
	case kEatTicket:
		return removeItem() && say(kTicket);
	case kEatPopcorn:
		if (_player.popcornEaten & 0x80)
			return say(kEmptyBox, 2);
		_player.popcornEaten = 0xff;
		return say(kPopcorn, 2);
	case kCallRocks:
		return callBogRocks();
	case kAdumbrateJareth:
		return !_audio || _audio->startResidentSong();
	case kUseCamcorder:
		_player.camcorderState = 0;
		ram[kHeldItem] = 0;
		field(kFilmTicks) = kActionTicks;
		return true;
	case kAskLudo:
		return bogReply(kLudoReply, 6);
	case kAskSirDidymus: {
		byte &question = field(kQuestion);
		if (++question > 2)
			question = 2;
		return bogReply((field(kQuestionHigh + question) << 8) | field(kQuestionLow + question), field(kQuestionTicks + question));
	}
	case kCallLudo:
		if (!(rescued & 0x80))
			return say(kLudoAway);
		if (!field(kLudoRoute))
			return say(kAlreadyHere);
		if (_player.avatarInkOverride)
			return say(kLudoRefuses);
		field(kLudoRoute) = kLudoApproach;
		return say(kCallingLudo);
	case kCallSirDidymus:
		return bogReply(kGuardAnswer, 6);
	case kCongratulateSirDidymus:
		return bogReply(kCongrats, 18);
	case kDropCup:
		field(kCupCount) = 0xff;
		return true;
	case kDropHelmet:
		if (ram[kHelmet] & 0x80)
			return true;
		ram[kHelmet] = 0xff;
		++ram[SceneState::kSpriteRequest];
		return say(kHelmetOff);
	case kDropLog:
		if (ram[SceneState::kPlayerCell] != kRockCell || _sceneState.sceneMap[kRockCell] != kLogGap)
			return say(kLostItem);
		_sceneState.changeSceneTile(kRockCell, kLogTile);
		return say(kLogBridge);
	case kDropRock:
		weighRocks();
		return true;
	case kDropRuleBook:
		if (guard & 0x80)
			return say(kLostItem);
		field(kReaction) = kDismiss;
		return bogReply(kRules, 26);
	case kDropOther:
		return say(kLostItem);
	case kHitLudo: {
		if (distance >= strikeRange)
			return say(kNoEffect);
		byte &hits = field(kLudoHits);
		if (++hits > 3)
			hits = 3;
		return bogReply((field(kHitHigh + hits) << 8) | field(kHitLow + hits), 8);
	}
	case kInsultLudo:
		return bogReply(kLudoInsult, 4);
	case kProvokeDidymus:
		if (guard)
			return say(kNotHere);
		field(kAngry) = 1;
		if ((ram[kHeadOffset] & 0x80) && ram[kHeadOffset] < kImmersion)
			return bogReply(kGuardTaunt, 28);
		if (distance >= strikeRange)
			return bogReply(kGuardWarning, 20);
		field(kReaction) = kStrike;
		return bogReply(kLance, 12);
	case kManicureLudo:
		return bogReply(kLudoRefusal, 8);
	case kManicureSirDidymus:
		return bogReply(kGuardTrim, 18);
	case kUseLeg:
		field(kUnbalanced) = 0;
		return say(kBalanced);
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
		ram[SceneState::kPoseRamp] = 0;
		field(kPeachTicks) = kActionTicks;
		return removeItem();
	case kUsePerfume:
		if (field(kImmersed) & 0x80)
			return say(kNoEffect);
		if (!applyPerfume())
			return false;
		checkPerfume();
		checkLudoScent();
		return true;
	case kUseRuleBook:
		if (ram[SceneState::kSceneSetup] & 0x80)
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
