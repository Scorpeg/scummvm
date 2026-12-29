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

#include "common/endian.h"
#include "common/util.h"

#include "labyrinth/shared/game/character.h"
#include "labyrinth/shared/game/state.h"
#include "labyrinth/shared/graphics/resident_video.h"
#include "labyrinth/shared/sound.h"

namespace Labyrinth {

namespace {

enum {
	kPositionHighMask = 0xff0000,
	kPositionCarry = 0x10000
};

enum {
	kEndOfRuns = 0xff,
	kNoPackedColumn = 0xff
};

enum AnimationData {
	kComponentPoses = 0x26a,
	kPartOverride = 0x264,
	kAction = 0xad,
	kTablePointer = 0xab,
	kRoomNpc = 0x2c5,
	kPathTurn = 0x39e,
	kDisplayedPose = 0x33f6,
	kActiveActor = 0x40b3,
	kPartLimit = 0x40b8,
	kStopPart = 0x40bc,
	kPlayerParts = 0x40bd,
	kPlayerPoses = 0x40c8,
	kNpcParts = 0x40d3,
	kNpcPoses = 0x40de,
	kOtherParts = 0x40e9,
	kOtherPoses = 0x40f4,
	kTableLow = 0x78d0,
	kTableHigh = 0x78e8
};

enum ShapeData {
	kRootX = 0x15,
	kRootY,
	kPartX,
	kPartY,
	kFacing = 0x1a,
	kColumnStep,
	kAnchorX = 0x1d,
	kAnchorY,
	kPart,
	kFramePtr,
	kShapePtr = 0x22,
	kPosePtr = 0x24,
	kFrameIndex = 0xab,
	kFrameTable,
	kColumnPos = 0xb0,
	kRunPos = 0xb3,
	kColumnOrigin = 0xb6,
	kRowOrigin = 0xb9,
	kRunOrigin = 0xbc,
	kLastColumn = 0xbf,
	kRunStart,
	kColumnClip,
	kRunToken,
	kTokenOffset,
	kInkLane,
	kLengthHigh,
	kColumnActive,
	kKeepMask,
	kRunInk,
	kEdgeInk,
	kPackedColumn,
	kLastRowPtr,
	kFrameId = 0xdf,
	kViewDepth = 0x2c,
	kHeadOffset = 0x220,
	kBodyLow = 0x258,
	kBodyHigh = 0x25c,
	kBodyPtr = 0x268,
	kRepeatColumn = 0x2688,
	kMirrorStep = 0x2af9,
	kColumnBias = 64,
	kEndlessTunnel = 0x37f,
	kHelpingHands = 0x380,
	kBogScene = 0x385,
	kLaneTable = 0x7800,
	kPackedColumns = 0x7830,
	kKeepMasks = 0x7860,
	kInkTable = 0x7870,
	kRowHigh = 0x7500,
	kRowLow = 0x7600,
	kFirstRowPtr = 0x2e53,
	kFirstRow = 0x2e63,
	kRowSize = 11,
	kInkOperand = 8,
	kRowOpcode = 0x33ee,
	kRowReturn = 0x33f5,
	kNewColumn = 0x80,
	kAccent = 0x40,
	kRunColors = 0x30,
	kRunPrefix = 0xf0
};

enum {
	kRiseStep = 0x3420,
	kItemThrow = 0x38b,
	kHeadThrow = 0x38c,
	kHeadPose = 0x3a7,
	kFaceItem = 0x3a8
};

static const byte kPoseUpdateOrder[] = {kPlayerActor, kNpcActor, kMiddleActor};

} // namespace

bool ResidentVideo::overrideComponent(byte actor, byte part, byte action, byte &pose) {
	auto &ram = sceneState.workRam;
	const byte step = ram[SceneState::kPoseSteps + part];
	if (ram[kPartOverride + actor] & 0x80 || (action == 10 && step == 7))
		return false;
	if (!actor) {
		if ((action == 6 && step >= 1 && step < 4) || (action == 7 && step)) {
			if (part != 6)
				return false;
			pose = 7;
			return true;
		}
		if (part != residentByte(kPlayerParts + action))
			return false;
		pose = residentByte(kPlayerPoses + action);
		return true;
	}
	if (ram[kRoomNpc] != 2)
		return false;
	const bool first = ram[kPartOverride + (sceneState.image().appleRules ? ram[kRoomNpc] : action)] == 1;
	if ((part & 7) != residentByte((first ? kNpcParts : kOtherParts) + action))
		return false;
	pose = residentByte((first ? kNpcPoses : kOtherPoses) + action);
	return true;
}

bool ResidentVideo::updateComponent(byte actor, byte part, byte action, const CharacterResource &avatar, const CharacterResource &npc) {
	auto &ram = sceneState.workRam;
	byte &step = ram[SceneState::kPoseSteps + part];
	byte &pose = ram[kComponentPoses + part];
	const bool pathRoom = !(ram[SceneState::kDepthBands] & 0x80);
	if (pathRoom) {
		step = ram[kPathTurn + actor] & 0x80 ? step & 3 : step | 4;
	} else if (overrideComponent(actor, part, action, pose)) {
		return true;
	}
	const byte page = residentByte(kTableHigh + part);
	const bool basePose = sceneState.image().appleRules && !(part & 7);
	if (!page && !basePose)
		return true;
	const uint16 table = (page << 8) | residentByte(kTableLow + part);
	WRITE_LE_UINT16(ram + kTablePointer, table);
	if (!action) {
		step = 0;
		pose = ram[SceneState::kIdlePoses + part];
		return true;
	}
	const uint16 address = table + byte(((action - 1) << 3) | step);
	byte entry;
	if (basePose) {
		const Bytes &poses = sceneState.image().basePoses;
		const byte index = byte(address - table);
		if (index >= poses.size())
			return false;
		entry = poses[index];
	} else if (address < kTownLoadBase) {
		if (address < kResidentBase)
			return false;
		entry = residentByte(address);
	} else {
		const bool avatarTable = address < kNpcLoadBase;
		const Bytes &data = avatarTable ? avatar.payload() : npc.payload();
		const uint offset = address - (avatarTable ? uint(kTownLoadBase) : uint(kNpcLoadBase));
		if (offset >= data.size())
			return false;
		entry = data[offset];
	}
	step = entry & 7;
	pose = entry >> 3;
	if (pose && pathRoom && (part == 4 || part == 6) && sceneState.player().avatarMember[1] == 'F')
		pose += 2;
	return true;
}

bool ResidentVideo::animateSceneActors(const CharacterResource &avatar, const CharacterResource &npc) {
	byte actor = 2;
	do {
		residentByte(kActiveActor) = actor;
		if (!animateSceneActor(actor, avatar, npc))
			return false;
		actor = residentByte(kActiveActor) - 1;
	} while (!(actor & 0x80));
	return true;
}

bool ResidentVideo::animateSceneActor(byte actor, const CharacterResource &avatar, const CharacterResource &npc) {
	auto &ram = sceneState.workRam;
	if (ram[SceneState::kActorModes + actor] & 0x80)
		return true;
	ram[SceneState::kPoseChanged] = 0;
	const bool groundRoom = ram[SceneState::kDepthBands] & 0x80;
	if (groundRoom) {
		if (!(ram[SceneState::kPoseRamp + actor] & 0x80))
			sceneState.advancePoseRamp(actor);
		if (!(ram[SceneState::kDepthMotion + actor] & 0x80))
			sceneState.advanceDepthMotion(actor);
		if (!actor) {
			if (!(residentByte(kRiseStep) & 0x80)) {
				sceneState.advancePlayerRise();
			} else {
				if (!(ram[kItemThrow] & 0x80))
					sceneState.advanceItemThrow();
				const byte headStep = ram[kHeadThrow] & 0x80 ? ram[kHeadPose] : ram[kHeadThrow];
				if (!(headStep & 0x80))
					sceneState.advanceHeadThrow(headStep);
				if (!(ram[kFaceItem] & 0x80))
					sceneState.faceThrownItem();
			}
		}
		if (ram[SceneState::kActorModes + actor] & 0x80)
			return true;
	}
	byte action = ram[SceneState::kActorAction + actor];
	if (!actor && groundRoom) {
		const byte last = residentByte(SceneState::kLastAction);
		residentByte(SceneState::kLastAction) = action;
		if ((action == 4) != (last == 4)) {
			if (residentByte(SceneState::kLastHeading) & 0x80)
				ram[SceneState::kActorFacing] = 0xff;
			action = 1;
		}
	}
	ram[kAction] = action;
	byte part = residentByte(SceneState::kFirstPart + actor);
	residentByte(kStopPart) = residentByte(kPartLimit + actor);
	do {
		if (!updateComponent(actor, part, action, avatar, npc))
			return false;
		const byte pose = ram[kComponentPoses + part];
		if (residentByte(kDisplayedPose + part) != pose)
			ram[SceneState::kPoseChanged] = 1;
		residentByte(kDisplayedPose + part) = pose;
	} while (++part < residentByte(kStopPart));
	ram[SceneState::kActorModes + actor] = ram[SceneState::kPoseChanged];
	return true;
}

bool ResidentVideo::redrawScene(const CharacterResource &avatar, const CharacterResource &npc) {
	auto &ram = sceneState.workRam;
	if (!(ram[SceneState::kDepthBands] & 0x80)) {
		ram[SceneState::kShapeDirty + kPlayerActor] = 0xff;
		ram[SceneState::kShapeDirty + kNpcActor] = 0xff;
	}
	if (sceneState.image().appleRules) {
		submitTileRedraw();
		finishTileRedraw();
		if (!drawAppleActors(avatar, npc))
			return false;
		publishPendingActors();
		return true;
	}
	if (!drawSceneActors(avatar, npc))
		return false;
	submitTileRedraw();
	publishPendingActors();
	finishTileRedraw();
	return true;
}

bool ResidentVideo::appleOrigin(byte actor, uint32 &origin) const {
	const auto &ram = sceneState.workRam;
	const ActorPosition &pos = sceneState.player().actors[actor];
	uint32 x = (uint32(pos.x()) << 8) | pos.xFraction;
	x -= READ_LE_UINT24(ram + SceneState::kViewOrigin);
	if ((x >> 16) & ram[SceneState::kWorldMask])
		return false;
	const int column = int(byte(x >> 8)) - 48;
	const int correction = column < 0 ? 0 : (column + 4) >> 3;
	origin = (column - correction) * 256 + byte(x);
	return true;
}

bool ResidentVideo::drawAppleItem(byte index) {
	enum { kFrames = 8, kItemColors = 16 };
	uint32 origin;
	if (index >= kFrames || appleObjects.empty() || !appleOrigin(kItemActor, origin))
		return true;
	auto &ram = sceneState.workRam;
	const uint start = appleObjects[index] | (appleObjects[index + kFrames] << 8);
	const auto &item = sceneState.player().actors[kItemActor];
	const uint32 depth = (uint32(item.depthHigh) << 16) | (item.depth << 8) | item.depthFraction;
	appleKind = AppleSpan::kItem;
	appleInk = appleObjects[kItemColors + index];
	memset(appleClip, 0, 140);
	ram[kFacing] = 0;
	ram[kPartX] = appleObjects[start];
	ram[kPartY] = appleObjects[start + 1];
	WRITE_LE_UINT24(ram + kColumnOrigin, origin);
	WRITE_LE_UINT24(ram + kRowOrigin, depth - 256 - kColumnBias);
	WRITE_LE_UINT16(ram + kColumnStep, 256);
	residentByte(kRepeatColumn) = ram[SceneState::kActorWidthMode] & 0x80 ? 0 : 0xff;
	SpritePixels pixels = {};
	pixels.width = 140;
	return drawComponentRuns(appleObjects, start, pixels);
}

void SceneState::pollAppleKey() {
	if (input.pollAppleKey(workRam) == kAppleMuteKey && sound)
		sound->toggleMute();
}

bool ResidentVideo::drawAppleActors(const CharacterResource &avatar, const CharacterResource &npc) {
	auto &ram = sceneState.workRam;
	auto &player = sceneState.player();
	appleSpans.clear();
	const byte item = ram[SceneState::kVisibleModes + kItemActor] = ram[SceneState::kActorModes + kItemActor];
	if (!(item & 0x80) && (ram[SceneState::kSceneSetup] & 0x80)) {
		prepareActorScale(kItemActor);
		for (byte index : appleItemFrames)
			if (!(index & 0x80) && !drawAppleItem(index))
				return false;
	}
	byte order[] = {0, 1, 2};
	for (int pass = 2; pass > 0; --pass) {
		for (int i = 0; i < pass; ++i) {
			const auto &left = player.actors[order[i]];
			const auto &right = player.actors[order[i + 1]];
			if (left.depthHigh > right.depthHigh || (left.depthHigh == right.depthHigh && left.depth > right.depth))
				SWAP(order[i], order[i + 1]);
		}
	}
	for (int i = 2; i >= 0; --i) {
		const byte actor = order[i];
		sceneState.pollAppleKey();
		if (!selectActorRedraw(actor))
			continue;
		if (!drawScaledActor(actor, prepareActorScale(actor), avatar, npc))
			return false;
	}
	if (sceneState.sound)
		sceneState.sound->finishRefresh();
	return true;
}

bool ResidentVideo::drawSceneActors(const CharacterResource &avatar, const CharacterResource &npc) {
	auto &ram = sceneState.workRam;
	if (sceneState.image().appleRules)
		return drawAppleActors(avatar, npc);
	for (byte actor : kPoseUpdateOrder) {
		if (actor == kMiddleActor && !(ram[SceneState::kActorWidthMode] & 0x80))
			break;
		if (actor == kNpcActor) {
			ram[SceneState::kVisibleModes + kItemActor] =
				ram[SceneState::kSceneSetup] & 0x80 ? ram[SceneState::kActorModes + kItemActor] : 0xff;
		}
		if (selectActorRedraw(actor)) {
			const ActorScale scale = prepareActorScale(actor);
			publishPendingActors();
			if (!drawScaledActor(actor, scale, avatar, npc))
				return false;
		}
	}
	publishPendingActors();
	return true;
}

bool ResidentVideo::drawScaledActor(byte actor, const ActorScale &scale, const CharacterResource &avatar,
									const CharacterResource &npc) {
	GameState &player = sceneState.player();
	auto &ram = sceneState.workRam;
	if (!sceneState.image().appleRules) {
		sortActorSprites(player);
		if (!selectSpriteBuffer(sceneState.image().program, actor))
			return false;
	}
	beginActorPose(actor);
	SpritePixels pixels = {};
	uint32 origin;
	if (sceneState.image().appleRules) {
		if (ram[SceneState::kActorWidthMode] & 0x80)
			positionNarrowActor(actor);
		if (!appleOrigin(actor, origin))
			return true;
		pixels.width = 140;
		appleKind = actor ? ram[kRoomNpc] : 0;
		appleInk = ram[SceneState::kActorInks + actor];
	} else {
		if (!getSpritePixels(sceneState.image().program, actor, pixels))
			return false;
		origin = (pixels.width / 2 - 1) * 256 - kColumnBias;
	}
	const uint32 depth = player.actors[actor].depthFraction | (player.actors[actor].depth << 8) |
						 (uint32(player.actors[actor].depthHigh) << 16);
	const uint32 rise = ram[SceneState::kRiseLow + actor] | (ram[SceneState::kRiseHigh + actor] << 8);
	WRITE_LE_UINT24(ram + kColumnOrigin, origin);
	WRITE_LE_UINT24(ram + kRowOrigin, depth - uint16(scale.vertical + kColumnBias) - READ_LE_UINT24(ram + kViewDepth) + (rise << 8));
	ram[kFacing] = ram[SceneState::kActorFacing + actor];
	const uint16 step = ram[kFacing] & 0x80 ? READ_LE_UINT16(&residentByte(kMirrorStep)) : scale.horizontal;
	WRITE_LE_UINT16(ram + kColumnStep, step);
	const bool narrow = ram[SceneState::kActorWidthMode] & 0x80;
	residentByte(kRepeatColumn) = narrow ? 0 : 0xff;
	if (narrow && !sceneState.image().appleRules)
		positionNarrowActor(actor);
	if (!drawActorParts(actor, avatar, npc, pixels))
		return false;
	if (sceneState.image().appleRules) {
		resetAppleClips(actor);
		queueActorMode(actor, player, sceneState.image().program);
	} else {
		finishActorSprite(actor, player, sceneState.image().program);
	}
	return true;
}

bool ResidentVideo::drawActorParts(byte actor, const CharacterResource &avatar, const CharacterResource &npc,
								   SpritePixels &pixels) {
	auto &ram = sceneState.workRam;
	ram[kRootX] = ram[kRootY] = ram[kAnchorX] = ram[kAnchorY] = 0;
	for (byte part = 0; part < 7; ++part) {
		ram[kPart] = part;
		const uint16 base = part ? READ_LE_UINT16(ram + kBodyPtr) : ram[kBodyLow] | (ram[kBodyHigh] << 8);
		WRITE_LE_UINT16(ram + kShapePtr, base);
		if (base != kTownLoadBase && base != kNpcLoadBase)
			return false;
		const CharacterResource &source = base == kTownLoadBase ? avatar : npc;
		const byte pose = ram[READ_LE_UINT16(ram + kPosePtr) + part];
		ram[kFrameIndex] = pose;
		WRITE_LE_UINT16(ram + kFrameTable, base + kComponentFrames + 32 * part);
		ComponentTransition frame = {};
		if (!source.resolveFrame(part, pose, frame))
			return false;
		ram[kFrameId] = frame.frameId;
		WRITE_LE_UINT16(ram + kFramePtr, base + frame.frameOffset);
		const byte *anchor = source.payload().data() + frame.frameOffset;
		ram[kPartX] = ram[kAnchorX] + anchor[0];
		ram[kPartY] = ram[kAnchorY] + anchor[1];
		if (anchor[2] || anchor[3]) {
			ram[kAnchorX] += anchor[2];
			ram[kAnchorY] += anchor[3];
			if (part == 1 || (part == 3 && !sceneState.image().appleRules) || part == 4) {
				ram[kRootX] = ram[kAnchorX];
				ram[kRootY] = ram[kAnchorY];
			}
		} else {
			ram[kAnchorX] = ram[kRootX];
			ram[kAnchorY] = ram[kRootY];
		}
		bool visible = frame.visible;
		if (!part) {
			ram[kRootX] = ram[kAnchorX];
			ram[kAnchorY] += ram[kHeadOffset + actor];
			ram[kRootY] = ram[kAnchorY];
			visible = visible && (actor || (ram[SceneState::kCameraFollow] & 0x80)) &&
					  (ram[kEndlessTunnel] & ram[kHelpingHands] & ram[kBogScene] & 0x80);
		}
		if (visible && !drawComponentRuns(source.payload(), frame.frameOffset, pixels))
			return false;
		if (!part)
			clipBelowHead(actor);
	}
	return true;
}

bool ResidentVideo::drawComponentRuns(const Bytes &frame, uint offset, SpritePixels &pixels) {
	auto &ram = sceneState.workRam;
	const int dx = int8(ram[kFacing] & 0x80 ? -ram[kPartX] : ram[kPartX]);
	const int dy = int8(ram[kPartY]);
	uint32 x = READ_LE_UINT24(ram + kColumnOrigin);
	if (dx) {
		const byte distance = ABS(dx) - 1;
		x += (dx < 0 ? -1 : 1) * scaleDistance(false, sceneState.image().appleRules && dx < 0 ? distance & 63 : distance);
	}
	WRITE_LE_UINT24(ram + kColumnPos, x);
	uint32 origin = READ_LE_UINT24(ram + kRowOrigin);
	if (dy) {
		const byte index = ABS(dy) - 1;
		if (index >= 64) {
			const uint16 extra = scaleDistance(true, 63);
			if (dy < 0) {
				origin -= extra;
			} else {
				const uint sum = uint16(origin) + extra;
				origin = (origin & kPositionHighMask) + uint16(sum) + (sum < kPositionCarry ? kPositionCarry : 0);
			}
		}
		origin += (dy < 0 ? -1 : 1) * scaleDistance(true, index & 63);
	}
	origin &= kPositionMask;
	WRITE_LE_UINT24(ram + kRunOrigin, origin);
	WRITE_LE_UINT24(ram + kRunPos, origin);
	ram[kLastColumn] = 0xff;
	ram[kLengthHigh] = 0;
	ram[kTokenOffset] = 4;
	for (;;) {
		const byte index = ram[kTokenOffset]++;
		if (!ram[kTokenOffset])
			return true;
		if (offset + index >= frame.size())
			return false;
		const byte token = ram[kRunToken] = frame[offset + index];
		if (token == kEndOfRuns)
			return true;
		if (token >= kRunPrefix) {
			ram[kLengthHigh] = token << 4;
			continue;
		}
		const byte length = ram[kLengthHigh] | (token & 15);
		ram[kLengthHigh] = 0;
		uint32 y = READ_LE_UINT24(ram + kRunPos);
		if (token & kNewColumn) {
			const uint16 next = READ_LE_UINT16(ram + kColumnPos) + READ_LE_UINT16(ram + kColumnStep);
			WRITE_LE_UINT16(ram + kColumnPos, next);
			const byte col = next >> 8;
			if (col == ram[kLastColumn] && !(residentByte(kRepeatColumn) & 0x80)) {
				ram[kColumnActive] = 0;
				continue;
			}
			ram[kLastColumn] = col;
			if (col >= pixels.width) {
				ram[kColumnActive] = 0;
				continue;
			}
			ram[kColumnActive] = 0xff;
			if (sceneState.image().appleRules) {
				ram[kColumnClip] = appleClip[col];
				ram[kPackedColumn] = col;
			} else {
				ram[kColumnClip] = ram[SceneState::kClipDepth + col];
				ram[kPackedColumn] = residentByte(kPackedColumns + col);
				ram[kInkLane] = residentByte(kLaneTable + col);
				ram[kEdgeInk] = residentByte(kInkTable + ram[kInkLane] + 3);
			}
			y = origin;
			ram[kRunStart] = y >> 8;
		} else if (!(ram[kColumnActive] & 0x80) || ram[kPackedColumn] == kNoPackedColumn) {
			continue;
		}
		const byte first = y & kPositionSign ? 0 : byte(y >> 8);
		y = (y + scaleDistance(true, length)) & kPositionMask;
		WRITE_LE_UINT24(ram + kRunPos, y);
		if (!(y >> 16) && !drawActorSpan(pixels, first, byte(y >> 8), token))
			return false;
	}
}

bool ResidentVideo::restoreRowEntry() {
	const uint16 stop = READ_LE_UINT16(sceneState.workRam + kLastRowPtr) + kRowSize;
	if (stop < SceneState::kWorkRamSize)
		sceneState.workRam[stop] = residentByte(kRowOpcode);
	else if (stop >= kResidentBase && uint(stop - kResidentBase) < sceneState.image().program.size())
		residentByte(stop) = residentByte(kRowOpcode);
	else
		return false;
	return true;
}

void ResidentVideo::resetAppleClips(byte actor) {
	const byte scene = sceneState.player().currentScene;
	const auto &ram = sceneState.workRam;
	if (ram[SceneState::kActorWidthMode] & 0x80)
		return;
	if (scene == kBogOfEternalStench || scene == kBogReturn || !(ram[SceneState::kDepthMotion + actor] & 0x80))
		memset(appleClip, 0, sizeof(appleClip));
}

void ResidentVideo::addAppleSpan(byte column, byte first, byte end, byte token, byte floor) {
	const byte color = (token & kRunColors) >> 4;
	const bool accent = (token & kAccent) && end < SpritePixels::kHeight;
	if ((!color && !accent) || end <= floor || first >= SpritePixels::kHeight)
		return;
	first = MAX(first, floor);
	if (!first && end >= SpritePixels::kHeight)
		return;
	if (!color || (accent && first == end))
		first = end - 1;
	if (first < end) {
		const byte ink = appleKind == AppleSpan::kGuard ? sceneState.workRam[SceneState::kActorInks + kNpcActor] : appleInk;
		appleSpans.push_back({column, first, end, color, appleKind, ink, accent});
	}
}

bool ResidentVideo::drawActorSpan(SpritePixels &pixels, byte first, byte end, byte token) {
	auto &ram = sceneState.workRam;
	if (sceneState.image().appleRules) {
		addAppleSpan(ram[kPackedColumn], first, end, token, ram[kColumnClip]);
		return true;
	}
	const bool edgeOnly = (token & kNewColumn) && !(token & kRunColors);
	const bool accent = token & kAccent;
	if (edgeOnly && !accent)
		return restoreRowEntry();
	const byte clip = ram[kColumnClip];
	if (end < clip || (edgeOnly && end == clip))
		return true;
	auto rowAddress = [&](byte index) -> uint16 {
		return residentByte(kRowLow + index) | (residentByte(kRowHigh + index) << 8);
	};
	const uint16 stop = rowAddress(end);
	const uint16 last = stop - kRowSize;
	if (!edgeOnly && first < clip) {
		first = clip;
		if (token & kNewColumn)
			ram[kRunStart] = clip;
	}
	const uint16 start = edgeOnly ? last : rowAddress(first);
	if (!edgeOnly)
		WRITE_LE_UINT16(&residentByte(kFirstRowPtr), start);
	WRITE_LE_UINT16(ram + kLastRowPtr, last);
	residentByte(stop) = residentByte(kRowReturn);
	if (edgeOnly) {
		ram[kKeepMask] = 0xff;
		ram[kRunInk] = ram[kEdgeInk];
	} else {
		const byte index = ram[kInkLane] | ((token & kRunColors) >> 4);
		ram[kKeepMask] = residentByte(kKeepMasks + index);
		ram[kRunInk] = residentByte(kInkTable + index);
		if (accent)
			residentByte(last + kInkOperand) = kEdgeInk;
	}
	const int firstRow = (int(start) - kFirstRow) / kRowSize;
	const int stopRow = (stop - kFirstRow) / kRowSize;
	for (int row = firstRow; row >= 0 && row < SpritePixels::kHeight && row != stopRow; ++row) {
		byte &dest = pixels.rows[row][pixels.columns[row][ram[kPackedColumn]]];
		const byte ink = accent && row + 1 == stopRow ? ram[kEdgeInk] : ram[kRunInk];
		dest = (dest & ram[kKeepMask]) | ink;
	}
	if (accent && !edgeOnly)
		residentByte(last + kInkOperand) = kRunInk;
	return restoreRowEntry();
}

} // namespace Labyrinth
