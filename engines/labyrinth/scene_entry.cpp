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

#include "labyrinth/character.h"
#include "labyrinth/resident_video.h"
#include "labyrinth/room.h"
#include "labyrinth/startup.h"
#include "labyrinth/state.h"

namespace Labyrinth {

namespace {

enum {
	kGateRiseStart = 0xb0,
	kBogNpcEntry = 0xfd,
	kPathEntry = 0x5d
};

enum SceneEntryData {
	kMapSuffix = 0x5088,
	kBlockSuffix = 0x508a,
	kGlyphSuffix = 0x508c,
	kRoomSuffix = 0x508e,
	kAvatarFileSuffix = 0x5090,
	kObjectSuffix = 0x5092,
	kNpcFileSuffix = 0x5094,
	kEntryTiles = 0x5080,
	kSavedActorModes = 0x5083,
	kTextMode = 0x6995,
	kCardInk = 0x6993,
	kSceneDrawing = 0x5097,
	kActorRise = 0x218,
	kActorRiseHigh = 0x21c,
	kHeadOffset = 0x220,
	kPreviousX = 0x224,
	kProjectedX = 0x230,
	kFacingLeft = 0x240,
	kBodyLow = 0x258,
	kBodyHigh = 0x25c,
	kScaleModes = 0x260,
	kScenePoses = 0x272,
	kMotionLocks = 0x294,
	kAnimationSteps = 0x29f,
	kSceneNpc = 0x2c5,
	kStripActors = 0x2ff,
	kStripHighX = 0x303,
	kNpcSpeed = 0x336,
	kNpcMotion = 0x33a,
	kPoseActions = 0x34f,
	kHandsStage = 0x356,
	kIdlePoseBase = 0x359,
	kOtherIdleParts = 0x36a,
	kTrackingThresholds = 0x377,
	kSceneSelections = 0x379,
	kItemThrowPose = 0x38b,
	kHeadThrowPose = 0x38c,
	kThrownItemFlight = 0x390,
	kPathNode = 0x392,
	kPathProgress = 0x396,
	kPathDirection = 0x39a,
	kPathTurn = 0x39e,
	kThrowLocks = 0x3a6,
	kItemPositions = 0xd2,
	kSceneMotion = 0xe2,
	kFrameTicks = 0xdc,
	kNpcColors = 0x5985,
	kNpcScale = 0x5993,
	kActionTableLow = 0x78d1,
	kActionTableHigh = 0x78e9,
	kNodeMask = 0x5516,
	kPathMasks = 0x5517,
	kDepthLines = 0x110,
	kFirstNpcEntry = 0x11b,
	kMapStripMode = 0x11d,
	kPathColumns = 0x800,
	kPathRows = 0x900,
	kPathExits = 0xb00,
	kGateRiseTrait = 0,
	kTunnelTrait = 1,
	kHandsStartX = 0x54,
	kHandsTrait = 2,
	kKnockerTrait = 5,
	kBogTrait = 7
};

enum {
	kCommandFlag = 0x8000,
	kDispatchPointers = 0x8bc0,
	kHandsCommand = 0x9187,
	kSpeechMargin = 0x342,
	kSubmitLatch = 0x665e,
	kTableSize = kDispatchPointers - kRoomLoadBase
};

enum {
	kGestureDelay = 0x8e9f,
	kNextGesture = 0x8ea3,
	kReplyDelay = 0x8eaa,
	kAwaitingPraise = 0x8eab,
	kBlockedReply = 0x95ce
};

enum {
	kLastBackdrop = 0x665f,
	kBackdropTable = 0x8c80,
	kBackdropInk = 12,
	kColorBands = 0x6998,
	kFieldInk = 0x2dd,
	kTerrainOverride = 0x344,
	kFirstHiddenWord = 0x6709,
	kSecondHiddenWord = 0x670c,
	kFieldTop = 4 * kScreenColumns
};

enum {
	kSceneMaps = 0x592a,
	kCachedScale = 0x2afb,
	kClearedGlyphs = 16,
	kObjectBase = 0xe800,
	kObjectEnd = 0xeb00
};

enum {
	kFilename = 0x508f
};

enum {
	kFilenames = 0x5969,
	kCachedName = 0x5093,
	kNpcEnd = 0xbc00
};

enum {
	kAnswerLength = 0x6682,
	kResetSceneOnExit = 0x0927
};

enum {
	kDirectionActivity = 0x6749
};

static const uint16 kPraiseReplies[] = {0x9a5b, 0x9a73, 0x9a7e, 0x9a91, 0x9aa6, 0x9ab8,
										0x9ac3, 0x9adb, 0x9aed, 0x9afb, 0x9b1d};

static const uint16 kSuffixes[] = {
	kMapSuffix, kBlockSuffix, kGlyphSuffix, kRoomSuffix, kObjectSuffix, kNpcFileSuffix, kAvatarFileSuffix};

} // namespace

bool ResidentVideo::dispatchRoomWord(Bytes &overlay, byte verb, byte noun, const Common::Functor1<uint16, bool> &handler) {
	if (overlay.size() < kPrgHeaderSize + 2 * kTableSize)
		return false;
	residentByte(kSubmitLatch) = 0;
	const byte *words = overlay.data() + kPrgHeaderSize;
	for (uint offset = 0; offset < kTableSize; offset += 2) {
		const byte left = words[offset];
		const byte right = words[offset + 1];
		if (left & 0x80)
			break;
		if ((left && left != verb) || (right && right != noun))
			continue;
		const uint16 target = words[kTableSize + offset] | (words[kTableSize + offset + 1] << 8);
		if (target & kCommandFlag) {
			if (target == kHandsCommand && sceneMap.size() > kRoomProgramName + 1 && sceneMap[kRoomProgramName + 1] == '5')
				return congratulateHands(overlay);
			return handler(target);
		}
		const uint16 record = target | kCommandFlag;
		const uint ink = kPrgHeaderSize + record + 1 - kRoomLoadBase;
		if (record < kRoomLoadBase || ink >= overlay.size())
			return false;
		return showEntranceSpeech(overlay, record, overlay[ink] & 0x80 ? workRam[kSpeechMargin] : 5);
	}
	return true;
}

bool ResidentVideo::congratulateHands(Bytes &overlay) {
	if (!(workRam[kSceneSetup] & 0x80))
		return showEntranceSpeech(overlay, kBlockedReply, 5);
	if (overlay.size() <= kPrgHeaderSize + kAwaitingPraise - kRoomLoadBase)
		return false;
	auto field = [&](uint address) -> byte & { return overlay[kPrgHeaderSize + address - kRoomLoadBase]; };
	if (field(kAwaitingPraise) & 0x80) {
		field(kAwaitingPraise) = field(kGestureDelay) = 0;
		field(kReplyDelay) = 39;
		field(kNextGesture) = 12;
		workRam[kHandsStage] = 9;
	}
	byte reply, margin;
	do {
		reply = _state->stepSeed() & 15;
	} while (reply >= ARRAYSIZE(kPraiseReplies));
	do {
		margin = _state->stepSeed() & 15;
	} while (margin >= 14);
	return showEntranceSpeech(overlay, kPraiseReplies[reply], margin + 11);
}

bool ResidentVideo::updateRoomBackdrop(const Bytes &overlay, const Common::Functor1<byte, bool> &roomHook) {
	const byte mode = workRam[kSceneSetup];
	byte &previous = residentByte(kLastBackdrop);
	if ((mode & 0x80) || mode == previous) {
		previous = mode;
		return true;
	}
	const uint table = kPrgHeaderSize + kBackdropTable - kRoomLoadBase + mode * 2;
	if (table + 2 > overlay.size() || sceneMap.size() <= kNarrowActors)
		return false;
	const uint address = overlay[table] | (overlay[table + 1] << 8);
	if (address < kRoomLoadBase)
		return false;
	prepareCardField(residentByte(kCardInk));
	clearSpeechRows();
	restoreWheelColors();
	memset(&residentByte(kColorBands), kBackdropInk, 4);
	paintColorBands();
	workRam[kPlayfieldHidden] = workRam[kShapeDirty] = workRam[kSceneIrqMode] = 0xff;
	residentByte(kFirstHiddenWord) = residentByte(kSecondHiddenWord) = 0xff;
	workRam[kScaleModes] = 1;
	workRam[kFieldInk] = workRam[kTerrainOverride] = sceneMap[kNarrowActors] = 0;
	workRam[kThrowLocks] = 0;
	workRam[kActorWidthMode] = workRam[kThrowLocks] = 0;
	workRam[kPoseRamp] = 6;
	memset(workRam + kVisibleModes, 0xff, 4);
	uint src = kPrgHeaderSize + address - kRoomLoadBase;
	uint dest = kFieldTop;
	while (src < overlay.size()) {
		const byte count = overlay[src++];
		if (!count) {
			previous = mode;
			return roomHook(MIN<byte>(mode, 2));
		}
		if (src >= overlay.size() || dest + count > sizeof(screen))
			return false;
		memset(screen + dest, overlay[src++], count);
		dest += count;
	}
	return false;
}

void ResidentVideo::beginTownIntro() {
	residentByte(kTextMode) = 0;
	for (int actor = 3; actor >= 0; --actor) {
		residentByte(kSavedActorModes + actor) = workRam[kActorModes + actor];
		workRam[kActorModes + actor] = workRam[kVisibleModes + actor] = 0xff;
	}
	++workRam[kSpriteRequest];
	publishPendingActors();
	workRam[kSceneIrqMode] = workRam[kPlayfieldHidden] = 0xff;
	residentByte(kCardInk) = kAnswerInk;
	prepareCardField(kAnswerInk);
	residentByte(kTextMode) = 1;
}

void ResidentVideo::finishTownIntro() {
	residentByte(kTextMode) = 0xff;
	for (int actor = 3; actor >= 0; --actor)
		workRam[kActorModes + actor] = residentByte(kSavedActorModes + actor);
	residentByte(kAvatarFileSuffix) = residentByte(kNpcFileSuffix) = residentByte(kBlockSuffix) = '-';
	_state->set(kTownIntroComplete, 0xff);
}

void ResidentVideo::clearSceneMembers() {
	for (uint16 suffix : kSuffixes)
		residentByte(suffix) = '-';
}

bool ResidentVideo::loadSceneMembers(const Common::Archive &media, Room &room, Bytes &overlay, bool &programChanged) {
	programChanged = false;
	const byte mapSuffix = residentByte(kSceneMaps + _state->get(kCurrentScene));
	if (!room.map().empty() && room.mapSuffix() == mapSuffix && residentByte(kMapSuffix) == mapSuffix && !overlay.empty())
		return true;
	residentByte(kMapSuffix) = '-';
	if (!room.load(media, mapSuffix))
		return false;
	sceneMap = room.map();
	_state->restoreSceneTiles(sceneMap);
	const byte suffix = room.graphicsSuffix();
	if (residentByte(kBlockSuffix) != suffix) {
		residentByte(kBlockSuffix) = suffix;
		memcpy(blockData, room.blocks().data(), room.blocks().size());
		residentByte(kCachedScale) = residentByte(kCachedScale + 1) = 0;
	}
	Bytes nextProgram;
	const byte code = sceneMap[kRoomProgramName + 1];
	if (overlay.empty() || residentByte(kRoomSuffix) != code) {
		const char name[] = {char(residentByte(kRoomSuffix - 1)), char(code), 0};
		if (!readPrgMember(media, name, nextProgram) || nextProgram.size() - kPrgHeaderSize > kNpcLoadBase - kRoomLoadBase)
			return false;
	}
	if (residentByte(kGlyphSuffix) != suffix) {
		residentByte(kGlyphSuffix) = suffix;
		memcpy(videoRam, room.characters().data(), room.characters().size());
		memset(videoRam + kGlyphBytes - kClearedGlyphs, 0, kClearedGlyphs);
	}
	const byte objects = sceneMap[kObjectName + 1];
	if (objects != '-' && objects != residentByte(kObjectSuffix)) {
		const char name[] = {char(residentByte(kObjectSuffix - 1)), char(objects), 0};
		Bytes member;
		if (!readPrgMember(media, name, member) || member.size() - kPrgHeaderSize > kObjectEnd - kObjectBase)
			return false;
		memcpy(videoRam + kObjectBase - kVideoRamBase, member.data() + kPrgHeaderSize, member.size() - kPrgHeaderSize);
		residentByte(kObjectSuffix) = objects;
	}
	if (!nextProgram.empty()) {
		overlay.swap(nextProgram);
		residentByte(kRoomSuffix) = code;
		programChanged = true;
	}
	residentByte(kMapSuffix) = mapSuffix;
	return true;
}

bool ResidentVideo::loadSceneAvatar(const Common::Archive &media, CharacterResource &avatar) {
	const char name[] = {char(residentByte(kFilename)), char(_state->get(kAvatarSuffix)), 0};
	if (avatar.payload().empty() || residentByte(kFilename + 1) != byte(name[1])) {
		if (!avatar.load(media, name, kRoomLoadBase - kTownLoadBase))
			return false;
		residentByte(kFilename + 1) = name[1];
	}
	return true;
}

bool ResidentVideo::loadSceneNpc(const Common::Archive &media, CharacterResource &body) {
	const byte npc = workRam[kSceneNpc];
	if (!npc)
		return true;
	const byte *pair = &residentByte(kFilenames + npc * 2);
	if (body.payload().empty() || pair[0] != residentByte(kCachedName) || pair[1] != residentByte(kCachedName + 1)) {
		const char name[] = {char(pair[0]), char(pair[1]), 0};
		if (!body.load(media, name, kNpcEnd - kNpcLoadBase))
			return false;
		residentByte(kCachedName) = pair[0];
		residentByte(kCachedName + 1) = pair[1];
	}
	return true;
}

void ResidentVideo::startSecondDelay(byte seconds) {
	_secondsLeft = seconds;
	startFrameDelay(60);
}

bool ResidentVideo::secondDelayDone() {
	if (!frameDelayDone())
		return false;
	if (!--_secondsLeft)
		return true;
	startFrameDelay(60);
	return false;
}

void ResidentVideo::beginCurtainWait(byte seconds) {
	_curtainQueue = workRam[kKeyQueueLength];
	_awaitFireRelease = false;
	startSecondDelay(seconds);
}

bool ResidentVideo::curtainWaitDone() {
	if (!_awaitFireRelease) {
		if (workRam[kSampledButtons]) {
			_awaitFireRelease = true;
		} else if (workRam[kKeyQueueLength] != _curtainQueue) {
			--workRam[kKeyQueueLength];
			_awaitFireRelease = true;
		} else if (secondDelayDone()) {
			_awaitFireRelease = true;
		}
	}
	if (!_awaitFireRelease || (workRam[kSampledButtons] & kStickFire))
		return false;
	workRam[kFireLatch] = 0xff;
	residentByte(kAnswerLength) = 0;
	if (residentByte(kResetSceneOnExit) & 0x80)
		_state->set(kRequestedScene, 0);
	return true;
}

void ResidentVideo::takeQueuedScene() {
	const byte queued = workRam[kQueuedScene];
	if (queued & 0x80)
		return;
	if (_state->get(kRequestedScene) & 0x80) {
		_state->set(kRequestedScene, queued);
		if (queued && _state->get(kEntryMode) == kNoEntryTile)
			_state->set(kEntryMode, 1);
	}
	workRam[kQueuedScene] = 0xff;
}

void ResidentVideo::captureEntryTiles() {
	residentByte(kEntryTiles) = _state->get(kEntryMode);
	if (_state->get(kRestorePosition) & 0x80) {
		residentByte(kEntryTiles) = kNoEntryTile;
		_state->set(kRestorePosition, 0);
	}
	residentByte(kEntryTiles + 1) = residentByte(kEntryTiles + 2) = 0xff;
}

void ResidentVideo::beginSceneEntry() {
	residentByte(kSceneDrawing) = 0xff;
	captureEntryTiles();
	memset(workRam + kActorModes, 0xff, 4);
	memset(workRam + kVisibleModes, 0xff, 4);
	workRam[kItemThrowPose] = workRam[kThrownItemFlight] = workRam[kHeadThrowPose] = 0xff;
	memset(workRam + kMotionLocks, 0, 2);
	memset(workRam + kNpcMotion, 0, 2);
	workRam[kScaleModes] = 0;
	memset(workRam + kStripActors, 0, 3);
	workRam[kStripHighX] = 0;
	memset(workRam + kItemPositions, 0, 2);
	workRam[kSceneMotion] = 0;
	memset(workRam + kAnimationSteps, 0, 16);
	memset(workRam + kScenePoses, 0, 16);
	memset(workRam + kIdlePoseBase, 0, 24);
	memset(workRam + kActorSpeed, 0, 24);
	++workRam[kSpriteRequest];
}

void ResidentVideo::beginSceneBlank() {
	workRam[kSceneIrqMode] = workRam[kSceneSetup] = residentByte(kCardInk) = 0xff;
	clearSpeechRows();
}

void ResidentVideo::clearSpeechRows() {
	for (uint column = 0; column < kScreenColumns; ++column) {
		const uint reverse = kScreenColumns - 1 - column;
		screen[reverse] = 0;
		screen[kScreenColumns + column] = 0;
		screen[2 * kScreenColumns + reverse] = 0;
		screen[3 * kScreenColumns + column] = 0;
	}
	residentByte(kDirectionActivity) = input.directionActivity = 0xff;
	residentByte(kSpeechActive) = 0xff;
}

void ResidentVideo::updateSpeech() {
	if (residentByte(kSpeechActive) & 0x80)
		return;
	byte &delay = residentByte(kSpeechTime);
	if (delay)
		--delay;
	else if (!(input.directionActivity & 0x80))
		clearSpeechRows();
}

void ResidentVideo::setSceneActorModes() {
	const byte ink = _state->get(kAvatarInkOverride);
	workRam[kActorInks] = ink ? (ink & 0x80 ? 9 : 11) : _state->get(kPlayerColor);
	workRam[kRoomStrip] = sceneMap[kMapStripMode];
	byte npc = sceneMap[kNpcType];
	if (npc && !(workRam[kSceneTraits + kBogTrait] & 0x80) && (_state->get(kBogNpcState) & 0x80))
		npc = 4;
	workRam[kSceneNpc] = npc;
	if (npc) {
		residentByte(kEntryTiles + 1) = sceneMap[kFirstNpcEntry];
		residentByte(kEntryTiles + 2) = sceneMap[kFirstNpcEntry + 1];
		workRam[kActorInks + 1] = workRam[kActorInks + 2] = residentByte(kNpcColors + npc);
		workRam[kScaleModes + 1] = workRam[kScaleModes + 2] = residentByte(kNpcScale + npc);
		workRam[kNpcMotion] = workRam[kNpcMotion + 1] = 0;
		workRam[kPoseActions] = 0;
		for (uint actor = 1; actor < 4; ++actor)
			workRam[kPoseActions + actor] = actor + 1;
		workRam[kNpcSpeed] = workRam[kNpcSpeed + 1] = 24;
	}
	const bool pathRoom = !(workRam[kDepthBands] & 0x80);
	memset(workRam + kBodyLow, 0, 3);
	workRam[kBodyHigh + 1] = workRam[kBodyHigh + 2] = kNpcLoadBase >> 8;
	workRam[kBodyHigh] = pathRoom ? kNpcLoadBase >> 8 : kAvatarLoadBase >> 8;
	uint16 table = (workRam[kBodyHigh] + 2) << 8;
	for (uint part = 0; part < 6; ++part, table += kActionTableSize) {
		residentByte(kActionTableLow + part) = byte(table);
		residentByte(kActionTableHigh + part) = table >> 8;
	}
	memset(workRam + kActorModes, 0xff, 4);
	memset(workRam + kVisibleModes, 0xff, 4);
	memset(workRam + kShapeDirty, 0xff, 4);
	memset(workRam + kPoseRamp, 0xff, 4);
	memset(workRam + kDepthMotion, 0xff, 4);
	memset(workRam + kRiseLock, 0xff, 4);
	memset(workRam + kThrowLocks, 0xff, 3);
	enabledSprites = 0xff;
	memset(workRam + kFacingLeft, 0, 4);
	workRam[kActorModes] = 1;
	memset(workRam + kClipDepth, 0, 36);
	workRam[kTrackingThresholds] = workRam[kTrackingThresholds + 1] = 5;
	workRam[kFrameTicks] = workRam[kActorRise] = workRam[kActorRiseHigh] = workRam[kHeadOffset] = 0;
	if (!(workRam[kSceneTraits + kGateRiseTrait] & 0x80)) {
		workRam[kRiseLock] = 0;
		workRam[kActorRise] = kGateRiseStart;
		workRam[kActorRiseHigh] = 0xff;
	}
	if (!(workRam[kSceneTraits + kTunnelTrait] & workRam[kSceneTraits + kKnockerTrait] & 0x80)) {
		residentByte(kEntryTiles) = 2;
		workRam[kSceneSelections] = workRam[kSceneSelections + 1] = 0;
	}
	if (!(workRam[kSceneTraits + kHandsTrait] & 0x80))
		residentByte(kEntryTiles) = 1;
	if (!(workRam[kSceneTraits + kBogTrait] & 0x80) && _state->get(kBogNpcState))
		residentByte(kEntryTiles + 2) = kBogNpcEntry;
	if (pathRoom) {
		memset(workRam + kScaleModes, 1, 4);
		residentByte(kEntryTiles) = kPathEntry;
	}
}

bool ResidentVideo::placeSceneActors(const Common::Functor1<byte, void> *hook) {
	for (int actor = 2; actor >= 0; --actor) {
		const byte tile = residentByte(kEntryTiles + actor);
		if (tile == kNoEntryTile)
			continue;
		if (!(workRam[kActorWidthMode] & 0x80)) {
			const uint16 x = uint16(tile) * 64 + 32;
			_state->setActorByte(kPlayerXLow, actor, x);
			_state->setActorByte(kPlayerXHigh, actor, x >> 8);
			_state->setActorByte(kPlayerDepth, actor, actor ? 24 : 6);
		} else {
			if (workRam[kDepthBands] & 0x80) {
				_state->setActorByte(kPlayerXLow, actor, (tile & 15) * 16 + 8);
				const uint row = kDepthLines + (tile >> 4);
				_state->setActorByte(kPlayerDepth, actor, (sceneMap[row] + sceneMap[row + 1]) >> 1);
			} else {
				if (!hook)
					return false;
				workRam[kPathNode + actor] = tile;
				const byte column = blockData[kPathColumns + tile], row = blockData[kPathRows + tile];
				_state->setActorByte(kPlayerXLow, actor, column * 8 + 6 + ((column >> 5) & 1));
				_state->setActorByte(kPlayerDepth, actor, row * 8 + 6 + ((row >> 5) & 1));
				residentByte(kNodeMask) = blockData[kPathExits + tile];
				byte direction = 0;
				for (int i = 3; i >= 0; --i) {
					direction = residentByte(kPathMasks + i);
					if (direction & residentByte(kNodeMask))
						break;
				}
				workRam[kPathDirection + actor] = direction;
				workRam[kPathProgress + actor] = workRam[kPathTurn + actor] = 0;
				workRam[kActorModes + actor] = 1;
				residentByte(kNodeMask) = actor;
				(*hook)(actor);
				actor = residentByte(kNodeMask);
			}
			_state->setActorByte(kPlayerXHigh, actor, 0);
		}
		_state->setActorByte(kDepthFraction, actor, 0);
		_state->setActorByte(kDepthHigh, actor, 0);
		_state->setActorByte(kPlayerXFraction, actor, 0x80);
		workRam[kPreviousX + actor] = workRam[kProjectedX + actor] = 0x80;
		workRam[kPreviousX + 4 + actor] = workRam[kProjectedX + 4 + actor] = _state->actorByte(kPlayerXLow, actor);
		workRam[kPreviousX + 8 + actor] = workRam[kProjectedX + 8 + actor] = _state->actorByte(kPlayerXHigh, actor);
		workRam[kActorModes + actor] = 1;
	}
	_state->set(kEntryMode, kNoEntryTile);
	return true;
}

void ResidentVideo::finishSceneEntry() {
	workRam[kCameraSectorX] = workRam[kCameraSectorY] = 0xff;
	resetCamera();
	if (!_state->get(kCurrentScene)) {
		workRam[kActorModes] = workRam[kVisibleModes] = 0xff;
		workRam[kMotionLocks + 1] = 1;
	}
	if (!(workRam[kSceneTraits + kHandsTrait] & 0x80)) {
		_state->set(kPlayerXLow, kHandsStartX);
		workRam[kActorRise] = 0x80;
		workRam[kHandsStage] = 11;
	}
	if (!(workRam[kSceneTraits + kKnockerTrait] & 0x80))
		memset(workRam + kOtherIdleParts, 4, 6);
	const uint16 x = (_state->get(kNpcXLow) | (_state->get(kNpcXHigh) << 8)) + int8(sceneMap[kNpcOffsetX]);
	_state->set(kNpcXLow, x);
	_state->set(kNpcXHigh, x >> 8);
	workRam[kPreviousX + 6] = workRam[kProjectedX + 6] = byte(x);
	workRam[kPreviousX + 10] = workRam[kProjectedX + 10] = x >> 8;
	const uint16 depth = (_state->get(kNpcDepth) | (_state->actorByte(kDepthHigh, 2) << 8)) + int8(sceneMap[kNpcOffsetY]);
	_state->set(kNpcDepth, depth);
	_state->setActorByte(kDepthHigh, 2, depth >> 8);
}

} // namespace Labyrinth
