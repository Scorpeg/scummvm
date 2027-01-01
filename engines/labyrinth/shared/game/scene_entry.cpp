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

#include "labyrinth/shared/game/state.h"
#include "labyrinth/shared/graphics/resident_video.h"

namespace Labyrinth {

namespace {

enum {
	kGateRiseStart = 0xb0,
	kBogNpcEntry = 0xfd,
	kPathEntry = 0x5d
};

enum SceneEntryData {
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
	kPlayerPoses = 0x26a,
	kScenePoses = 0x272,
	kMotionLocks = 0x294,
	kAnimationSteps = 0x29f,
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
	kSpeechMargin = 0x342,
	kSubmitLatch = 0x665e,
	kTableSize = kDispatchPointers - kRoomLoadBase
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
	kClearedGlyphs = 16
};

enum {
	kDirectionActivity = 0x6749
};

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
		if (target & kCommandFlag)
			return handler(target);
		const uint16 record = target | kCommandFlag;
		const uint ink = kPrgHeaderSize + record + 1 - kRoomLoadBase;
		if (record < kRoomLoadBase || ink >= overlay.size())
			return false;
		return showEntranceSpeech(overlay, record, overlay[ink] & 0x80 ? sceneState.workRam[kSpeechMargin] : 5);
	}
	return true;
}

bool ResidentVideo::updateRoomBackdrop(const Bytes &overlay, const Common::Functor1<byte, bool> &roomHook) {
	auto &ram = sceneState.workRam;
	const byte mode = ram[SceneState::kSceneSetup];
	byte &previous = residentByte(kLastBackdrop);
	if ((mode & 0x80) || mode == previous) {
		previous = mode;
		return true;
	}
	const uint table = kPrgHeaderSize + kBackdropTable - kRoomLoadBase + mode * 2;
	if (table + 2 > overlay.size() || sceneState.sceneMap.size() <= kNarrowActors)
		return false;
	const uint address = overlay[table] | (overlay[table + 1] << 8);
	if (address < kRoomLoadBase)
		return false;
	prepareCardField(residentByte(kCardInk));
	clearSpeechRows();
	restoreWheelColors();
	memset(&residentByte(kColorBands), kBackdropInk, 4);
	paintColorBands();
	ram[SceneState::kPlayfieldHidden] = ram[SceneState::kShapeDirty] = ram[SceneState::kSceneIrqMode] = 0xff;
	residentByte(kFirstHiddenWord) = residentByte(kSecondHiddenWord) = 0xff;
	ram[kScaleModes] = 1;
	ram[kFieldInk] = ram[kTerrainOverride] = sceneState.sceneMap[kNarrowActors] = 0;
	ram[kThrowLocks] = 0;
	ram[SceneState::kActorWidthMode] = ram[kThrowLocks] = 0;
	ram[SceneState::kPoseRamp] = 6;
	memset(ram + SceneState::kVisibleModes, 0xff, 4);
	uint src = kPrgHeaderSize + address - kRoomLoadBase;
	if (sceneState.image().appleRules) {
		if (!loadAppleBackdrop(overlay, src))
			return false;
		appleStrip.visible = false;
		previous = mode;
		return roomHook(MIN<byte>(mode, 2));
	}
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
	auto &ram = sceneState.workRam;
	residentByte(kTextMode) = 0;
	for (int actor = 3; actor >= 0; --actor) {
		residentByte(kSavedActorModes + actor) = ram[SceneState::kActorModes + actor];
		ram[SceneState::kActorModes + actor] = ram[SceneState::kVisibleModes + actor] = 0xff;
	}
	++ram[SceneState::kSpriteRequest];
	publishPendingActors();
	ram[SceneState::kSceneIrqMode] = ram[SceneState::kPlayfieldHidden] = 0xff;
	residentByte(kCardInk) = kAnswerInk;
	prepareCardField(kAnswerInk);
	residentByte(kTextMode) = 1;
}

void ResidentVideo::finishTownIntro() {
	residentByte(kTextMode) = 0xff;
	for (int actor = 3; actor >= 0; --actor)
		sceneState.workRam[SceneState::kActorModes + actor] = residentByte(kSavedActorModes + actor);
	residentByte(kAvatarFileSuffix) = residentByte(kNpcFileSuffix) = residentByte(kBlockSuffix) = '-';
	sceneState.player().townIntroComplete = 0xff;
}

void ResidentVideo::installGlyphs(const Bytes &glyphs) {
	if (!glyphs.empty() && glyphs.size() <= kGlyphBytes)
		memcpy(videoRam, glyphs.data(), glyphs.size());
	memset(videoRam + kGlyphBytes - kClearedGlyphs, 0, kClearedGlyphs);
}

void ResidentVideo::installObjects(const Bytes &objects) {
	if (sceneState.bound() && sceneState.image().appleRules) {
		appleObjects = objects;
		return;
	}
	if (!objects.empty() && objects.size() <= kObjectEnd - kObjectBase)
		memcpy(videoRam + kObjectBase - kVideoRamBase, objects.data(), objects.size());
}

void ResidentVideo::beginSceneEntry() {
	appleSpans.clear();
	memset(appleCells, 0, sizeof(appleCells));
	memset(appleClip, 0, sizeof(appleClip));
	auto &ram = sceneState.workRam;
	residentByte(kSceneDrawing) = 0xff;
	sceneState.captureEntryTiles();
	memset(ram + SceneState::kActorModes, 0xff, 4);
	memset(ram + SceneState::kVisibleModes, 0xff, 4);
	ram[kItemThrowPose] = ram[kThrownItemFlight] = ram[kHeadThrowPose] = 0xff;
	if (sceneState.image().appleRules) {
		ram[SceneState::kActorAction] = 0;
		if (!(ram[SceneState::kDepthMotion] & 0x80))
			memset(ram + kPlayerPoses, 0, 6);
	}
	memset(ram + kMotionLocks, 0, 2);
	memset(ram + kNpcMotion, 0, 2);
	ram[kScaleModes] = 0;
	memset(ram + kStripActors, 0, 3);
	ram[kStripHighX] = 0;
	memset(ram + kItemPositions, 0, 2);
	ram[kSceneMotion] = 0;
	memset(ram + kAnimationSteps, 0, 16);
	memset(ram + kScenePoses, 0, 16);
	memset(ram + kIdlePoseBase, 0, 24);
	memset(ram + SceneState::kActorSpeed, 0, 24);
	++ram[SceneState::kSpriteRequest];
}

void ResidentVideo::beginSceneBlank() {
	sceneState.workRam[SceneState::kSceneIrqMode] = sceneState.workRam[SceneState::kSceneSetup] = residentByte(kCardInk) = 0xff;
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
	residentByte(kDirectionActivity) = sceneState.input.directionActivity = 0xff;
	residentByte(kSpeechActive) = 0xff;
}

void ResidentVideo::updateSpeech() {
	if (residentByte(kSpeechActive) & 0x80)
		return;
	byte &delay = residentByte(kSpeechTime);
	if (delay)
		--delay;
	else if (!(sceneState.input.directionActivity & 0x80))
		clearSpeechRows();
}

void ResidentVideo::setSceneActorModes() {
	GameState &player = sceneState.player();
	auto &ram = sceneState.workRam;
	const byte ink = player.avatarInkOverride;
	ram[SceneState::kActorInks] = ink ? (ink & 0x80 ? 9 : 11) : player.playerColor;
	ram[SceneState::kRoomStrip] = sceneState.sceneMap[kMapStripMode];
	byte npc = sceneState.sceneMap[kNpcType];
	if (npc && !(ram[SceneState::kSceneTraits + kBogTrait] & 0x80) && (player.bogNpcState & 0x80))
		npc = 4;
	ram[SceneState::kSceneNpc] = npc;
	if (npc) {
		residentByte(SceneState::kEntryTiles + 1) = sceneState.sceneMap[kFirstNpcEntry];
		residentByte(SceneState::kEntryTiles + 2) = sceneState.sceneMap[kFirstNpcEntry + 1];
		ram[SceneState::kActorInks + 1] = ram[SceneState::kActorInks + 2] = residentByte(kNpcColors + npc);
		ram[kScaleModes + 1] = ram[kScaleModes + 2] = residentByte(kNpcScale + npc);
		ram[kNpcMotion] = ram[kNpcMotion + 1] = 0;
		ram[kPoseActions] = 0;
		for (uint actor = 1; actor < 4; ++actor)
			ram[kPoseActions + actor] = actor + 1;
		ram[kNpcSpeed] = ram[kNpcSpeed + 1] = 24;
	}
	const bool pathRoom = !(ram[SceneState::kDepthBands] & 0x80);
	memset(ram + kBodyLow, 0, 3);
	ram[kBodyHigh + 1] = ram[kBodyHigh + 2] = kNpcLoadBase >> 8;
	ram[kBodyHigh] = pathRoom ? kNpcLoadBase >> 8 : kAvatarLoadBase >> 8;
	uint16 table = (ram[kBodyHigh] + 2) << 8;
	for (uint part = 0; part < 6; ++part, table += kActionTableSize) {
		residentByte(kActionTableLow + part) = byte(table);
		residentByte(kActionTableHigh + part) = table >> 8;
	}
	memset(ram + SceneState::kActorModes, 0xff, 4);
	memset(ram + SceneState::kVisibleModes, 0xff, 4);
	memset(ram + SceneState::kShapeDirty, 0xff, 4);
	memset(ram + SceneState::kPoseRamp, 0xff, 4);
	memset(ram + SceneState::kDepthMotion, 0xff, 4);
	memset(ram + SceneState::kRiseLock, 0xff, 4);
	memset(ram + kThrowLocks, 0xff, 3);
	enabledSprites = 0xff;
	memset(ram + kFacingLeft, 0, 4);
	ram[SceneState::kActorModes] = 1;
	memset(ram + SceneState::kClipDepth, 0, 36);
	ram[kTrackingThresholds] = ram[kTrackingThresholds + 1] = 5;
	ram[kFrameTicks] = ram[kActorRise] = ram[kActorRiseHigh] = ram[kHeadOffset] = 0;
	if (!(ram[SceneState::kSceneTraits + kGateRiseTrait] & 0x80)) {
		ram[SceneState::kRiseLock] = 0;
		ram[kActorRise] = kGateRiseStart;
		ram[kActorRiseHigh] = 0xff;
	}
	if (!(ram[SceneState::kSceneTraits + kTunnelTrait] & ram[SceneState::kSceneTraits + kKnockerTrait] & 0x80)) {
		residentByte(SceneState::kEntryTiles) = 2;
		ram[kSceneSelections] = ram[kSceneSelections + 1] = 0;
	}
	if (!(ram[SceneState::kSceneTraits + kHandsTrait] & 0x80))
		residentByte(SceneState::kEntryTiles) = 1;
	if (!(ram[SceneState::kSceneTraits + kBogTrait] & 0x80) && player.bogNpcState)
		residentByte(SceneState::kEntryTiles + 2) = kBogNpcEntry;
	if (pathRoom) {
		memset(ram + kScaleModes, 1, 4);
		residentByte(SceneState::kEntryTiles) = kPathEntry;
	}
}

bool ResidentVideo::placeSceneActors(const Common::Functor1<byte, void> *hook) {
	GameState &player = sceneState.player();
	auto &ram = sceneState.workRam;
	for (int actor = 2; actor >= 0; --actor) {
		if (actor == kPlayerActor && player.resuming) {
			const ActorPosition &position = player.actors[actor];
			const SavedMovement &saved = player.movement;
			const bool narrow = ram[SceneState::kActorWidthMode] & 0x80;
			ram[kPreviousX] = narrow ? saved.fraction : position.xFraction;
			ram[kPreviousX + 4] = narrow ? saved.column : position.xLow;
			ram[kPreviousX + 8] = position.xHigh;
			ram[kProjectedX] = position.xFraction;
			ram[kProjectedX + 4] = position.xLow;
			ram[kProjectedX + 8] = position.xHigh;
			ram[SceneState::kActorFacing] = saved.facing;
			if (!(ram[SceneState::kDepthBands] & 0x80)) {
				ram[SceneState::kPathNode] = saved.node;
				ram[SceneState::kPathProgress] = saved.progress;
				ram[SceneState::kPathDirection] = saved.direction;
				ram[SceneState::kPathTurn] = saved.turn;
			}
			continue;
		}
		const byte tile = residentByte(SceneState::kEntryTiles + actor);
		if (tile == kNoEntryTile)
			continue;
		if (!(ram[SceneState::kActorWidthMode] & 0x80)) {
			const uint16 x = uint16(tile) * 64 + 32;
			player.actors[actor].xLow = x;
			player.actors[actor].xHigh = x >> 8;
			player.actors[actor].depth = actor ? 24 : 6;
		} else {
			if (ram[SceneState::kDepthBands] & 0x80) {
				player.actors[actor].xLow = (tile & 15) * 16 + 8;
				const uint row = kDepthLines + (tile >> 4);
				player.actors[actor].depth = (sceneState.sceneMap[row] + sceneState.sceneMap[row + 1]) >> 1;
			} else {
				if (!hook)
					return false;
				ram[SceneState::kPathNode + actor] = tile;
				const byte column = sceneState.blockData[kPathColumns + tile];
				const byte row = sceneState.blockData[kPathRows + tile];
				player.actors[actor].xLow = column * 8 + 6 + ((column >> 5) & 1);
				player.actors[actor].depth = row * 8 + 6 + ((row >> 5) & 1);
				residentByte(kNodeMask) = sceneState.blockData[kPathExits + tile];
				byte direction = 0;
				for (int i = 3; i >= 0; --i) {
					direction = residentByte(kPathMasks + i);
					if (direction & residentByte(kNodeMask))
						break;
				}
				ram[SceneState::kPathDirection + actor] = direction;
				ram[SceneState::kPathProgress + actor] = ram[SceneState::kPathTurn + actor] = 0;
				ram[SceneState::kActorModes + actor] = 1;
				residentByte(kNodeMask) = actor;
				(*hook)(actor);
				actor = residentByte(kNodeMask);
			}
			player.actors[actor].xHigh = 0;
		}
		player.actors[actor].depthFraction = 0;
		player.actors[actor].depthHigh = 0;
		player.actors[actor].xFraction = 0x80;
		ram[kPreviousX + actor] = ram[kProjectedX + actor] = 0x80;
		ram[kPreviousX + 4 + actor] = ram[kProjectedX + 4 + actor] = player.actors[actor].xLow;
		ram[kPreviousX + 8 + actor] = ram[kProjectedX + 8 + actor] = player.actors[actor].xHigh;
		ram[SceneState::kActorModes + actor] = 1;
	}
	player.entryMode = kNoEntryTile;
	return true;
}

void ResidentVideo::finishSceneEntry() {
	GameState &player = sceneState.player();
	auto &ram = sceneState.workRam;
	ram[SceneState::kCameraSectorX] = ram[SceneState::kCameraSectorY] = 0xff;
	resetCamera();
	if (!player.currentScene) {
		ram[SceneState::kActorModes] = ram[SceneState::kVisibleModes] = 0xff;
		ram[kMotionLocks + 1] = 1;
	}
	if (!(ram[SceneState::kSceneTraits + kHandsTrait] & 0x80)) {
		if (!player.resuming)
			player.actors[kPlayerActor].xLow = kHandsStartX;
		ram[kActorRise] = 0x80;
		ram[kHandsStage] = 11;
	}
	player.resuming = false;
	if (!(ram[SceneState::kSceneTraits + kKnockerTrait] & 0x80))
		memset(ram + kOtherIdleParts, 4, 6);
	const uint16 x = (player.actors[kNpcActor].x()) + int8(sceneState.sceneMap[kNpcOffsetX]);
	player.actors[kNpcActor].xLow = x;
	player.actors[kNpcActor].xHigh = x >> 8;
	ram[kPreviousX + 6] = ram[kProjectedX + 6] = byte(x);
	ram[kPreviousX + 10] = ram[kProjectedX + 10] = x >> 8;
	const uint16 depth = (player.actors[kNpcActor].depth | (player.actors[kNpcActor].depthHigh << 8)) + int8(sceneState.sceneMap[kNpcOffsetY]);
	player.actors[kNpcActor].depth = depth;
	player.actors[kNpcActor].depthHigh = depth >> 8;
}

} // namespace Labyrinth
