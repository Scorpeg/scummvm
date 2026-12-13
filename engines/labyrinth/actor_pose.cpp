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

#include "labyrinth/character.h"
#include "labyrinth/resident_video.h"
#include "labyrinth/state.h"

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
	kPlayerActor = 0,
	kOtherActor = 2,
	kMiddleActor = 1,
	kItemActor = 3,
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

static const byte kPoseUpdateOrder[] = {kPlayerActor, kOtherActor, kMiddleActor};

} // namespace

bool ResidentVideo::overrideComponent(byte actor, byte part, byte action, byte &pose) {
	const byte step = workRam[kPoseSteps + part];
	if (workRam[kPartOverride + actor] & 0x80 || (action == 10 && step == 7))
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
	if (workRam[kRoomNpc] != 2)
		return false;
	const bool first = workRam[kPartOverride + action] == 1;
	if ((part & 7) != residentByte((first ? kNpcParts : kOtherParts) + action))
		return false;
	pose = residentByte((first ? kNpcPoses : kOtherPoses) + action);
	return true;
}

bool ResidentVideo::updateComponent(byte actor, byte part, byte action, const CharacterResource &avatar, const CharacterResource &npc) {
	byte &step = workRam[kPoseSteps + part];
	byte &pose = workRam[kComponentPoses + part];
	const bool pathRoom = !(workRam[kDepthBands] & 0x80);
	if (pathRoom) {
		step = workRam[kPathTurn + actor] & 0x80 ? step & 3 : step | 4;
	} else if (overrideComponent(actor, part, action, pose)) {
		return true;
	}
	const byte page = residentByte(kTableHigh + part);
	if (!page)
		return true;
	const uint16 table = (page << 8) | residentByte(kTableLow + part);
	WRITE_LE_UINT16(workRam + kTablePointer, table);
	if (!action) {
		step = 0;
		pose = workRam[kIdlePoses + part];
		return true;
	}
	const uint16 address = table + byte(((action - 1) << 3) | step);
	byte entry;
	if (address < kTownLoadBase) {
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
	if (pose && pathRoom && (part == 4 || part == 6) && _state->get(kAvatarSuffix) == 'F')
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
	if (workRam[kActorModes + actor] & 0x80)
		return true;
	workRam[kPoseChanged] = 0;
	const bool groundRoom = workRam[kDepthBands] & 0x80;
	if (groundRoom) {
		if (!(workRam[kPoseRamp + actor] & 0x80))
			advancePoseRamp(actor);
		if (!(workRam[kDepthMotion + actor] & 0x80))
			advanceDepthMotion(actor);
		if (!actor) {
			if (!(residentByte(kRiseStep) & 0x80)) {
				advancePlayerRise();
			} else {
				if (!(workRam[kItemThrow] & 0x80))
					advanceItemThrow();
				const byte headStep = workRam[kHeadThrow] & 0x80 ? workRam[kHeadPose] : workRam[kHeadThrow];
				if (!(headStep & 0x80))
					advanceHeadThrow(headStep);
				if (!(workRam[kFaceItem] & 0x80))
					faceThrownItem();
			}
		}
		if (workRam[kActorModes + actor] & 0x80)
			return true;
	}
	byte action = workRam[kActorAction + actor];
	if (!actor && groundRoom) {
		const byte last = residentByte(kLastAction);
		residentByte(kLastAction) = action;
		if ((action == 4) != (last == 4)) {
			if (residentByte(kLastHeading) & 0x80)
				workRam[kActorFacing] = 0xff;
			action = 1;
		}
	}
	workRam[kAction] = action;
	byte part = residentByte(kFirstPart + actor);
	residentByte(kStopPart) = residentByte(kPartLimit + actor);
	do {
		if (!updateComponent(actor, part, action, avatar, npc))
			return false;
		const byte pose = workRam[kComponentPoses + part];
		if (residentByte(kDisplayedPose + part) != pose)
			workRam[kPoseChanged] = 1;
		residentByte(kDisplayedPose + part) = pose;
	} while (++part < residentByte(kStopPart));
	workRam[kActorModes + actor] = workRam[kPoseChanged];
	return true;
}

bool ResidentVideo::redrawScene(const CharacterResource &avatar, const CharacterResource &npc) {
	if (!(workRam[kDepthBands] & 0x80)) {
		workRam[kShapeDirty + kPlayerActor] = 0xff;
		workRam[kShapeDirty + kOtherActor] = 0xff;
	}
	if (!drawSceneActors(avatar, npc))
		return false;
	submitTileRedraw();
	publishPendingActors();
	finishTileRedraw();
	return true;
}

bool ResidentVideo::drawSceneActors(const CharacterResource &avatar, const CharacterResource &npc) {
	for (byte actor : kPoseUpdateOrder) {
		if (actor == kMiddleActor && !(workRam[kActorWidthMode] & 0x80))
			break;
		if (actor == kOtherActor) {
			workRam[kVisibleModes + kItemActor] =
				workRam[kSceneSetup] & 0x80 ? workRam[kActorModes + kItemActor] : 0xff;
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
	sortActorSprites(*_state);
	if (!selectSpriteBuffer(_image->program, actor))
		return false;
	beginActorPose(actor);
	SpritePixels pixels;
	if (!getSpritePixels(_image->program, actor, pixels))
		return false;
	const uint32 depth = _state->actorByte(kDepthFraction, actor) | (_state->actorByte(kPlayerDepth, actor) << 8) |
						 (uint32(_state->actorByte(kDepthHigh, actor)) << 16);
	const uint32 rise = workRam[kRiseLow + actor] | (workRam[kRiseHigh + actor] << 8);
	WRITE_LE_UINT24(workRam + kColumnOrigin, (pixels.width / 2 - 1) * 256 - kColumnBias);
	WRITE_LE_UINT24(workRam + kRowOrigin, depth - uint16(scale.vertical + kColumnBias) - READ_LE_UINT24(workRam + kViewDepth) + (rise << 8));
	workRam[kFacing] = workRam[kActorFacing + actor];
	const uint16 step = workRam[kFacing] & 0x80 ? READ_LE_UINT16(&residentByte(kMirrorStep)) : scale.horizontal;
	WRITE_LE_UINT16(workRam + kColumnStep, step);
	const bool narrow = workRam[kActorWidthMode] & 0x80;
	residentByte(kRepeatColumn) = narrow ? 0 : 0xff;
	if (narrow)
		positionNarrowActor(actor);
	if (!drawActorParts(actor, avatar, npc, pixels))
		return false;
	finishActorSprite(actor, *_state, _image->program);
	return true;
}

bool ResidentVideo::drawActorParts(byte actor, const CharacterResource &avatar, const CharacterResource &npc,
								   SpritePixels &pixels) {
	workRam[kRootX] = workRam[kRootY] = workRam[kAnchorX] = workRam[kAnchorY] = 0;
	for (byte part = 0; part < 7; ++part) {
		workRam[kPart] = part;
		const uint16 base = part ? READ_LE_UINT16(workRam + kBodyPtr) : workRam[kBodyLow] | (workRam[kBodyHigh] << 8);
		WRITE_LE_UINT16(workRam + kShapePtr, base);
		if (base != kTownLoadBase && base != kNpcLoadBase)
			return false;
		const CharacterResource &source = base == kTownLoadBase ? avatar : npc;
		const byte pose = workRam[READ_LE_UINT16(workRam + kPosePtr) + part];
		workRam[kFrameIndex] = pose;
		WRITE_LE_UINT16(workRam + kFrameTable, base + kComponentFrames + 32 * part);
		ComponentTransition frame = {};
		if (!source.resolveFrame(part, pose, frame))
			return false;
		workRam[kFrameId] = frame.frameId;
		WRITE_LE_UINT16(workRam + kFramePtr, base + frame.frameOffset);
		const byte *anchor = source.payload().data() + frame.frameOffset;
		workRam[kPartX] = workRam[kAnchorX] + anchor[0];
		workRam[kPartY] = workRam[kAnchorY] + anchor[1];
		if (anchor[2] || anchor[3]) {
			workRam[kAnchorX] += anchor[2];
			workRam[kAnchorY] += anchor[3];
			if (part == 1 || part == 3 || part == 4) {
				workRam[kRootX] = workRam[kAnchorX];
				workRam[kRootY] = workRam[kAnchorY];
			}
		} else {
			workRam[kAnchorX] = workRam[kRootX];
			workRam[kAnchorY] = workRam[kRootY];
		}
		bool visible = frame.visible;
		if (!part) {
			workRam[kRootX] = workRam[kAnchorX];
			workRam[kAnchorY] += workRam[kHeadOffset + actor];
			workRam[kRootY] = workRam[kAnchorY];
			visible = visible && (actor || (workRam[kCameraFollow] & 0x80)) &&
					  (workRam[kEndlessTunnel] & workRam[kHelpingHands] & workRam[kBogScene] & 0x80);
		}
		if (visible && !drawComponentRuns(source.payload(), frame.frameOffset, pixels))
			return false;
		if (!part)
			clipBelowHead(actor);
	}
	return true;
}

bool ResidentVideo::drawComponentRuns(const Bytes &frame, uint offset, SpritePixels &pixels) {
	const int dx = int8(workRam[kFacing] & 0x80 ? -workRam[kPartX] : workRam[kPartX]);
	const int dy = int8(workRam[kPartY]);
	uint32 x = READ_LE_UINT24(workRam + kColumnOrigin);
	if (dx)
		x += (dx < 0 ? -1 : 1) * scaleDistance(false, ABS(dx) - 1);
	WRITE_LE_UINT24(workRam + kColumnPos, x);
	uint32 origin = READ_LE_UINT24(workRam + kRowOrigin);
	if (dy) {
		const byte index = ABS(dy) - 1;
		if (index >= 64) {
			const uint16 extra = scaleDistance(true, 63);
			if (dy < 0)
				origin -= extra;
			else {
				const uint sum = uint16(origin) + extra;
				origin = (origin & kPositionHighMask) + uint16(sum) + (sum < kPositionCarry ? kPositionCarry : 0);
			}
		}
		origin += (dy < 0 ? -1 : 1) * scaleDistance(true, index & 63);
	}
	origin &= kPositionMask;
	WRITE_LE_UINT24(workRam + kRunOrigin, origin);
	WRITE_LE_UINT24(workRam + kRunPos, origin);
	workRam[kLastColumn] = 0xff;
	workRam[kLengthHigh] = 0;
	workRam[kTokenOffset] = 4;
	for (;;) {
		const byte index = workRam[kTokenOffset]++;
		if (!workRam[kTokenOffset])
			return true;
		if (offset + index >= frame.size())
			return false;
		const byte token = workRam[kRunToken] = frame[offset + index];
		if (token == kEndOfRuns)
			return true;
		if (token >= kRunPrefix) {
			workRam[kLengthHigh] = token << 4;
			continue;
		}
		const byte length = workRam[kLengthHigh] | (token & 15);
		workRam[kLengthHigh] = 0;
		uint32 y = READ_LE_UINT24(workRam + kRunPos);
		if (token & kNewColumn) {
			const uint16 next = READ_LE_UINT16(workRam + kColumnPos) + READ_LE_UINT16(workRam + kColumnStep);
			WRITE_LE_UINT16(workRam + kColumnPos, next);
			const byte col = next >> 8;
			if (col == workRam[kLastColumn] && !(residentByte(kRepeatColumn) & 0x80)) {
				workRam[kColumnActive] = 0;
				continue;
			}
			workRam[kLastColumn] = col;
			if (col >= pixels.width) {
				workRam[kColumnActive] = 0;
				continue;
			}
			workRam[kColumnActive] = 0xff;
			workRam[kColumnClip] = workRam[kClipDepth + col];
			workRam[kPackedColumn] = residentByte(kPackedColumns + col);
			workRam[kInkLane] = residentByte(kLaneTable + col);
			workRam[kEdgeInk] = residentByte(kInkTable + workRam[kInkLane] + 3);
			y = origin;
			workRam[kRunStart] = y >> 8;
		} else if (!(workRam[kColumnActive] & 0x80) || workRam[kPackedColumn] == kNoPackedColumn) {
			continue;
		}
		const byte first = y & kPositionSign ? 0 : byte(y >> 8);
		y = (y + scaleDistance(true, length)) & kPositionMask;
		WRITE_LE_UINT24(workRam + kRunPos, y);
		if (!(y >> 16) && !drawActorSpan(pixels, first, byte(y >> 8), token))
			return false;
	}
}

bool ResidentVideo::restoreRowEntry() {
	const uint16 stop = READ_LE_UINT16(workRam + kLastRowPtr) + kRowSize;
	if (stop < kWorkRamSize)
		workRam[stop] = residentByte(kRowOpcode);
	else if (stop >= kResidentBase && uint(stop - kResidentBase) < _image->program.size())
		residentByte(stop) = residentByte(kRowOpcode);
	else
		return false;
	return true;
}

bool ResidentVideo::drawActorSpan(SpritePixels &pixels, byte first, byte end, byte token) {
	const bool edgeOnly = (token & kNewColumn) && !(token & kRunColors);
	const bool accent = token & kAccent;
	if (edgeOnly && !accent)
		return restoreRowEntry();
	const byte clip = workRam[kColumnClip];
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
			workRam[kRunStart] = clip;
	}
	const uint16 start = edgeOnly ? last : rowAddress(first);
	if (!edgeOnly)
		WRITE_LE_UINT16(&residentByte(kFirstRowPtr), start);
	WRITE_LE_UINT16(workRam + kLastRowPtr, last);
	residentByte(stop) = residentByte(kRowReturn);
	if (edgeOnly) {
		workRam[kKeepMask] = 0xff;
		workRam[kRunInk] = workRam[kEdgeInk];
	} else {
		const byte index = workRam[kInkLane] | ((token & kRunColors) >> 4);
		workRam[kKeepMask] = residentByte(kKeepMasks + index);
		workRam[kRunInk] = residentByte(kInkTable + index);
		if (accent)
			residentByte(last + kInkOperand) = kEdgeInk;
	}
	const int firstRow = (int(start) - kFirstRow) / kRowSize;
	const int stopRow = (stop - kFirstRow) / kRowSize;
	for (int row = firstRow; row >= 0 && row < SpritePixels::kHeight && row != stopRow; ++row) {
		byte &dest = pixels.rows[row][pixels.columns[row][workRam[kPackedColumn]]];
		const byte ink = accent && row + 1 == stopRow ? workRam[kEdgeInk] : workRam[kRunInk];
		dest = (dest & workRam[kKeepMask]) | ink;
	}
	if (accent && !edgeOnly)
		residentByte(last + kInkOperand) = kRunInk;
	return restoreRowEntry();
}

} // namespace Labyrinth
