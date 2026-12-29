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

#include "labyrinth/shared/graphics/resident_video.h"

#include "common/endian.h"
#include "common/util.h"

#include "labyrinth/shared/game/state.h"

namespace Labyrinth {

namespace {

enum {
	kMaxScreenX = 0xff00,
	kSpriteHighBit = 0x100
};

enum {
	kSpriteBaseLow = 0x5b33,
	kSpriteBaseHigh = 0x5b39,
	kBufferCount = 6,
	kBandPageStride = 3,
	kSpriteScratch = 0xe800,
	kSpriteScratchSize = 512,
	kSpriteTail = 0xff00,
	kSpriteTailSize = 192,
	kTailPatternStart = 0xff8a,
	kTailPattern = 0x28,
	kCpuPort = 1,
	kBankMirror = 0x61,
	kGameBank = 0x25,
	kRamBank = 0x24,
	kNmiVector = 0xfffa,
	kReturnFromNmi = 0x11c1,
	kFirstRasterLine = 250,
	kHorizontalShadow = 0x62,
	kScreenLayoutShadow = 0x030f,
	kWarmEntryFlag = 0x0f1d,
	kTextDisplay = 0x1b,
	kPlayfieldScroll = 0x17,
	kPlayfieldLayout = 0x38,
	kRasterInterrupt = 1,
	kVicBankMask = 3,
	kTimerOneShot = 8,
	kAllSprites = 0xff,
	kSpriteWork = 0x02cc,
	kSpriteWorkSize = 9
};

enum {
	kActorWorkPage = 0x0200,
	kSceneWorkPage = 0x0300,
	kFirstGameByte = 0x10,
	kPageSize = 256,
	kActorSpriteGroup = 0x024c,
	kLastSpriteGroup = 0x0075,
	kSpriteBufferIndex = 0x0254,
	kActorKind = 0x0248,
	kActorRedrawMask = 0x0250,
	kComponentOverride = 0x0264,
	kPoseRampStep = 0x02b7,
	kDepthMotionStep = 0x02bb,
	kSpriteColors = 0x02fb,
	kItemThrowPose = 0x038b,
	kThrownItemFlight = 0x0390,
	kHeadThrowPose = 0x038c,
	kQueuedScene = 0x02c3,
	kRasterPlayfieldMask = 0x02c4,
	kGameplayIrqMask = 0x0310,
	kRoomStripMode = 0x0306,
	kStripRedrawMask = 0x0307,
	kScrollUpdateMask = 0x0304,
	kTerrainHookIndex = 0x0343,
	kHookTerrainClass = 0x0344
};

enum ActorData {
	kViewX = 0x29,
	kWorldHighMask = 0x60,
	kPointerActor = 0x31,
	kPixelFraction = 0x32,
	kGroupX = 0x34,
	kGroupHighX = 0x38,
	kGroupFraction = 0x3c,
	kExpansionMask = 0x64,
	kGroupExpansion = 0x65,
	kGroupInk = 0x69,
	kGroupMode = 0x6d,
	kActiveOrder = 0x75,
	kActiveBuffer = 0x79,
	kBandPointers = 0x7d,
	kItemX = 0xd2,
	kItemY = 0xd4,
	kItemPointer = 0xd8,
	kItemInk = 0xda,
	kItemHighX = 0xe2,
	kVelocityFraction = 0x0200,
	kVelocityLow = 0x0204,
	kVelocityHigh = 0x0208,
	kProjectedLow = 0x0234,
	kProjectedHigh = 0x0238,
	kExpandActor = 0x023c,
	kDepthClipMode = 0x02bb,
	kSpriteX = 0x02cc,
	kHighBits = 0x02d4,
	kSlotInk = 0x02d5,
	kClipDepths = SceneState::kClipDepth,
	kActorColumns = SceneState::kClipColumns,
	kWorldMode = 0x0385,
	kItemArcMode = 0x038c,
	kWideCenter = 0x4890,
	kNarrowCenter = 0x4892,
	kColumnPitch = 0x4894,
	kFirstPointers = 0x49d0,
	kSceneDrawing = 0x5097,
	kBandStride = 12,
	kBlankPointer = 0xfc,
	kHalfUnit = 0x80,
	kOffscreenX = 0x1d0,
	kItemSpriteBase = 0xa0,
	kPairedItem = 6,
	kItemSpriteData = 0xe83f,
	kFloorY = 192,
	kWideJoin = 0xaa,
	kNarrowJoin = 0x6a
};

enum {
	kPreviousDepth = 0x2689,
	kShapeDepth = 0x268a,
	kHeadOffset = 0x220,
	kDrawingActor = 0x2685
};

enum {
	kScaleMode = 0x12,
	kScaleX = 0x13,
	kScaleY = 0x14,
	kActorScaleModes = 0x260,
	kDepthScales = 0x2bc3,
	kPreviousScale = 0x2afb,
	kScaleSteps = 0x2af5,
	kMirroredStep = 0x2af9,
	kExpandShape = 0x2686,
	kScaleTables = 0xf00,
	kScaleEntries = 64
};

enum {
	kBodyBaseLow = 0x258,
	kBodyBaseHigh = 0x25c,
	kActiveBody = 0x268,
	kPosePointer = 0x24,
	kPoseArray = 0x26a,
	kPoseStride = 8,
	kDrawWidth = 0x2687
};

enum {
	kColumnSteps = 0xf00,
	kRowSteps = 0xf80,
	kHighPlane = 64
};

enum {
	kSourceBits = 0x27,
	kDepthBits = 0x28
};

enum {
	kPositionFrac = 0x224,
	kPositionLow = 0x228,
	kPositionHigh = 0x22c,
	kProjectedFrac = 0x230,
	kScaledSpeed = 0xcf,
	kDepthBand = 0x28a,
	kClipPage = 0xcd,
	kBandDepths = 0x110,
	kFirstClipPage = 0xc3,
	kBlockPageBase = 0xbc,
	kNarrowColumns = 24
};

static const uint kRowTable = 0x7700 - kResidentBase;

static const uint kSpriteRows = 21;
static const uint kByteColumns = 12;
static const uint kFirstRow = 13;

static const uint16 kActorIndexTables[] = {kActorSpriteGroup, kLastSpriteGroup, kSpriteBufferIndex};

static const uint16 kInactiveActorTables[] = {
	kActorKind, kActorRedrawMask, kComponentOverride, kPoseRampStep, kDepthMotionStep};

static const uint16 kInitialNegativeBytes[] = {
	kItemThrowPose, kThrownItemFlight, kHeadThrowPose, kQueuedScene, kRasterPlayfieldMask,
	kGameplayIrqMask, kRoomStripMode, kStripRedrawMask, kKeyQueueReady};

} // namespace

static bool spriteBufferBase(const Bytes &program, byte buffer, uint &base) {
	if (buffer >= kBufferCount || program.size() < kSpriteBaseHigh - kResidentBase + kBufferCount)
		return false;
	base = program[kSpriteBaseLow - kResidentBase + buffer] | (program[kSpriteBaseHigh - kResidentBase + buffer] << 8);
	return base >= ResidentVideo::kVideoRamBase && base + (kSpriteBands - 1) * kBandPageStride * kPageSize + kPageSize <= kAddressSpaceSize;
}

void ResidentVideo::clearSpriteRows(uint base) {
	auto &ram = sceneState.workRam;
	const uint stride = kBandPageStride * 256;
	for (uint band = 0; band < kSpriteBands; ++band)
		ram[kSpritePointers + 2 * band + 1] = (base + band * stride) >> 8;
	for (uint band = 0; band < kSpriteBands; ++band)
		ram[kSpritePointers + 2 * band] = byte(base);
	const uint count = (ram[SceneState::kActorWidthMode] & 0x80 ? 2 : 3) * kSpriteBlockSize;
	for (uint offset = count; offset > 0; --offset)
		for (uint band = 0; band < kSpriteBands; ++band)
			videoRam[base - kVideoRamBase + band * stride + offset - 1] = 0;
}

byte SpritePixels::get(uint x, uint y) const {
	const byte packed = rows[y][columns[y][x / 4]];
	return (packed >> (6 - 2 * (x % 4))) & 3;
}

void SpritePixels::set(uint x, uint y, byte ink) {
	byte &packed = rows[y][columns[y][x / 4]];
	const uint shift = 6 - 2 * (x % 4);
	packed = (packed & ~(3 << shift)) | (ink << shift);
}

bool ResidentVideo::getSpritePixels(const Bytes &program, byte actor, SpritePixels &pixels) {
	if (actor >= 4 || program.size() < kRowTable + kSpriteRows * kByteColumns)
		return false;
	uint start;
	if (!spriteBufferBase(program, sceneState.workRam[kBufferIndices + actor], start))
		return false;
	const uint stride = kBandPageStride * 256;
	pixels.width = sceneState.workRam[SceneState::kActorWidthMode] & 0x80 ? 24 : 36;
	uint row = kFirstRow;
	uint band = kSpriteBands - 1;
	for (uint y = 0; y < SpritePixels::kHeight; ++y) {
		if (y >= kSpriteRows && (y - kSpriteRows) % (kSpriteRows - 1) == 0)
			--band;
		pixels.rows[y] = videoRam + (start - kVideoRamBase) + band * stride;
		pixels.columns[y] = program.data() + kRowTable + row * kByteColumns;
		row = row ? row - 1 : kSpriteRows - 1;
	}
	return true;
}

bool ResidentVideo::selectSpriteBuffer(const Bytes &program, byte actor) {
	if (actor >= 4)
		return false;
	byte *indices = sceneState.workRam + kBufferIndices;
	const bool narrow = sceneState.workRam[SceneState::kActorWidthMode] & 0x80;
	byte buffer;
	if (narrow) {
		buffer = 2 * MIN<byte>(actor, 2);
		if (indices[actor] == buffer)
			++buffer;
	} else {
		buffer = 4;
		while (buffer && (buffer == indices[0] || buffer == indices[2]))
			buffer -= 2;
	}
	uint base;
	if (!spriteBufferBase(program, buffer, base))
		return false;
	indices[actor] = buffer;
	if (!narrow)
		indices[actor + 1] = buffer + 1;
	clearSpriteRows(base);
	return true;
}

void clearGameZeroPage(byte *memory, CpuRegisters *cpu) {
	for (uint i = kFirstGameByte; i < kPageSize; ++i)
		memory[i] = 0;
	cpu->a = 0;
	cpu->y = 0;
	cpu->zero = 1;
	cpu->negative = 0;
}

void initResidentState(byte *memory, CpuRegisters *cpu) {
	for (uint offset = 0; offset < kPageSize; ++offset) {
		memory[kActorWorkPage + offset] = 0;
		memory[kSceneWorkPage + offset] = 0;
	}
	for (int slot = 3; slot >= 0; --slot) {
		for (uint16 base : kActorIndexTables)
			memory[base + slot] = slot;
		memory[kSpriteColors + slot] = 1;
		for (uint16 base : kInactiveActorTables)
			memory[base + slot] = 0xff;
	}
	for (uint16 address : kInitialNegativeBytes)
		memory[address] = 0xff;
	memory[kKeyQueueLength] = 1;
	memory[kKeyQueue] = kKeyWheelDown;
	memory[kScrollUpdateMask] = 0;
	memory[kTerrainHookIndex] = 0xff;
	memory[kHookTerrainClass] = 0xff;
	cpu->a = 0xff;
	cpu->y = 0xff;
	cpu->zero = 0;
	cpu->negative = 1;
}

bool ResidentVideo::prepareDisplay(ResidentImage &image) {
	auto &ram = sceneState.workRam;
	border = 0;
	verticalControl = 0;
	irqEnabled = false;
	CpuRegisters cpu = {};
	ram[kBankMirror] = ram[kCpuPort] = kGameBank;
	clearGameZeroPage(ram, &cpu);
	initResidentState(ram, &cpu);
	ram[kBankMirror] = ram[kCpuPort] = kRamBank;
	if (!image.prepareBank())
		return false;
	ram[kBankMirror] = ram[kCpuPort] = kGameBank;

	if (!initSpriteBuffers(image.program))
		return false;
	initScreenColors();
	videoRam[kNmiVector - kVideoRamBase] = byte(kReturnFromNmi);
	videoRam[kNmiVector - kVideoRamBase + 1] = kReturnFromNmi >> 8;
	return true;
}

void ResidentVideo::enableRasterIrq(ResidentImage &image) {
	setIrqVector(kFrameInterrupt);
	verticalControl = kTextDisplay;
	sceneState.workRam[kHorizontalShadow] = kPlayfieldScroll;
	sceneState.workRam[kScreenLayoutShadow] = kPlayfieldLayout;
	screenLayout = kPlayfieldLayout;
	rasterCompare = kFirstRasterLine;
	image.program[kWarmEntryFlag - kResidentBase] = kFirstRasterLine;
	vicIrqFlags &= ~kRasterInterrupt;
	vicIrqMask = kRasterInterrupt;
	ciaIrqFlags = 0;
	ciaVideoPort &= ~kVicBankMask;
	timerControlA = kTimerOneShot;
	timerControlB = kTimerOneShot;
	enabledSprites = kAllSprites;
	irqEnabled = true;
}

bool ResidentVideo::initSpriteBuffers(const Bytes &program) {
	memset(videoRam + (kSpriteTail - kVideoRamBase), 0, kSpriteTailSize);
	memset(videoRam + (kSpriteScratch - kVideoRamBase), 0, kSpriteScratchSize);
	videoRam[kTailPatternStart - kVideoRamBase] = kTailPattern;
	videoRam[kTailPatternStart - kVideoRamBase + kSpriteRowBytes] = kTailPattern;
	sceneState.workRam[SceneState::kActorWidthMode] = 0;
	for (byte buffer = 0; buffer < kBufferCount; buffer += 2) {
		uint base;
		if (!spriteBufferBase(program, buffer, base))
			return false;
		clearSpriteRows(base);
	}
	memset(sceneState.workRam + kSpriteWork, 0, kSpriteWorkSize);
	expandX = expandY = behindText = 0;
	multicolor = 0xff;
	return true;
}

void ResidentVideo::initScreenColors() {
	memset(screen, 0, sizeof(screen));
	memset(videoRam, 0, kSpriteScratch - kVideoRamBase);
	memset(cellColors, 9, sizeof(cellColors));
	border = background = spriteColors[1] = 0;
	spriteColors[0] = 10;
	textColors[0] = 11;
	textColors[1] = 12;
}

namespace {

uint32 actorX(const GameState &state, byte actor) {
	return state.actors[actor].xFraction | (state.actors[actor].xLow << 8) |
		   (uint32(state.actors[actor].xHigh) << 16);
}

void storeActorX(GameState &state, byte actor, uint32 x) {
	state.actors[actor].xFraction = x;
	state.actors[actor].xLow = x >> 8;
	state.actors[actor].xHigh = x >> 16;
}

} // namespace

void ResidentVideo::readSprites(PublishedSprite *sprites) const {
	const auto &ram = sceneState.workRam;
	const bool narrow = ram[SceneState::kActorWidthMode] & 0x80;
	const uint slots = narrow ? 2 : 3;
	byte positionGroup[] = {0, 1, 2};
	for (uint actor = 0; actor < ARRAYSIZE(_positionOrder); ++actor) {
		const byte group = ram[kActiveOrder + actor];
		if (group < ARRAYSIZE(positionGroup) && _positionOrder[actor] < ARRAYSIZE(positionGroup))
			positionGroup[group] = _positionOrder[actor];
	}
	for (uint slot = 0; slot < kActorSpriteCount; ++slot) {
		if (!(enabledSprites & (1 << slot)))
			continue;
		const uint group = narrow ? slot / slots : 2 * (slot / slots);
		if (ram[kGroupMode + group] & 0x80)
			continue;
		const uint first = narrow ? positionGroup[group] * slots : positionGroup[group] / 2 * slots;
		const uint column = first + slot % slots;
		sprites[slot].x = (ram[kSpriteX + column] | (((ram[kHighBits] >> column) & 1) << 8));
		sprites[slot].expanded = (ram[kExpansionMask] & (1 << slot)) != 0;
		sprites[slot].ink = ram[kSlotInk + slot] & 15;
		sprites[slot].visible = true;
		for (uint band = 0; band < kSpriteBands; ++band)
			sprites[slot].pointers[band] = ram[kBandPointers + 4 * band + group] + slot % slots;
	}
}

bool ResidentVideo::isActorInView(byte actor) const {
	const uint16 actorX = sceneState.player().actors[actor].x();
	const uint16 cameraX = READ_LE_UINT16(sceneState.workRam + kViewX + 1);
	const uint16 distance = actorX - cameraX;
	return ((distance >> 8) & sceneState.workRam[kWorldHighMask]) == 0;
}

void ResidentVideo::queueActorMode(byte actor, const GameState &state, const Bytes &program) {
	auto &ram = sceneState.workRam;
	ram[SceneState::kVisibleModes + actor] = ram[SceneState::kActorModes + actor];
	if ((state.requestedScene & 0x80) || (!sceneState.image().appleRules && !(program[kSceneDrawing - kResidentBase] & 0x80)))
		++ram[SceneState::kSpriteRequest];
}

bool ResidentVideo::selectActorRedraw(byte actor) {
	auto &ram = sceneState.workRam;
	const byte previous = residentByte(kShapeDepth + actor);
	residentByte(kPreviousDepth) = previous;
	const byte depth = sceneState.player().actors[actor].depth + ram[SceneState::kRiseLow + actor] + ram[kHeadOffset + actor];
	residentByte(kShapeDepth + actor) = depth;

	const byte mode = ram[SceneState::kActorModes + actor];
	if (mode & 0x80) {
		ram[SceneState::kVisibleModes + actor] = mode;
		return false;
	}
	const bool inView = isActorInView(actor);
	const bool apple = sceneState.image().appleRules;
	if ((apple || mode) && !inView) {
		ram[SceneState::kShapeDirty + actor] = 0xff;
		queueActorMode(actor, sceneState.player(), sceneState.image().program);
		return false;
	}
	if (apple) {
		residentByte(kDrawingActor) = actor;
		return true;
	}
	if (!mode && depth == previous && !(inView && (ram[SceneState::kShapeDirty + actor] & 0x80))) {
		ram[SceneState::kVisibleModes + actor] = mode;
		return false;
	}
	residentByte(kDrawingActor) = actor;
	ram[SceneState::kShapeDirty + actor] = 0;
	return true;
}

ActorScale ResidentVideo::prepareActorScale(byte actor) {
	auto currentScale = [&]() -> ActorScale {
		return {READ_LE_UINT16(&residentByte(kScaleSteps)), READ_LE_UINT16(&residentByte(kScaleSteps + 2))};
	};
	auto &ram = sceneState.workRam;
	const byte mode = sceneState.image().appleRules && actor == kItemActor ? 1 : ram[kActorScaleModes + actor];
	ram[kScaleMode] = mode;
	if (!(mode & 0x80)) {
		byte scale = 255;
		if (!mode) {
			const byte high = sceneState.player().actors[actor].depthHigh;
			if (!high) {
				byte row = sceneState.player().actors[actor].depth >> 1;
				const byte scene = sceneState.player().currentScene;
				const bool inBog = scene == kBogOfEternalStench || scene == kBogReturn;
				if (sceneState.image().appleRules ? inBog : !(ram[kWorldMode] & 0x80))
					row = (row + 8) >> 1;
				else if (ram[SceneState::kActorWidthMode] & 0x80)
					row >>= 1;
				if (sceneState.image().appleRules && row >= kScaleEntries)
					return currentScale();
				scale = residentByte(kDepthScales + row);
			} else if (!(high & 0x80)) {
				scale = 1;
			}
			if (ram[SceneState::kActorWidthMode] & 0x80)
				scale = MAX<byte>(1, scale >> 1);
		}
		ram[kScaleX] = ram[kScaleY] = scale;
	}
	for (uint axis = 0; axis < 2; ++axis) {
		const byte scale = ram[kScaleX + axis];
		if (residentByte(kPreviousScale + axis) == scale)
			continue;
		residentByte(kPreviousScale + axis) = scale;
		const uint16 step = uint16(scale) + 1;
		WRITE_LE_UINT16(&residentByte(kScaleSteps + 2 * axis), step);
		byte *low = sceneState.blockData + kScaleTables + 2 * kScaleEntries * axis;
		byte *high = low + kScaleEntries;
		for (uint i = 0; i < kScaleEntries; ++i) {
			const uint16 offset = (i + 1) * step;
			low[i] = byte(offset);
			high[i] = byte(offset >> 8);
		}
		if (!axis) {
			residentByte(kExpandShape) = 0;
			WRITE_LE_UINT16(&residentByte(kMirroredStep), uint16(0 - step));
		}
	}
	return currentScale();
}

void ResidentVideo::beginActorPose(byte actor) {
	auto &ram = sceneState.workRam;
	ram[kActiveBody] = ram[kBodyBaseLow + actor];
	ram[kActiveBody + 1] = ram[kBodyBaseHigh + actor];
	WRITE_LE_UINT16(ram + kPosePointer, kPoseArray + actor * kPoseStride);
	ram[kExpandActor + actor] = residentByte(kExpandShape);
	residentByte(kDrawWidth) = ram[SceneState::kActorWidthMode] & 0x80 ? 24 : 36;
}

void ResidentVideo::clipBelowHead(byte actor) {
	auto &ram = sceneState.workRam;
	if (ram[kDepthClipMode + actor] & ram[kWorldMode] & 0x80)
		return;
	const int depth = sceneState.player().actors[actor].depth;
	const byte floor = MAX(0, depth - int(scaleDistance(true, 3) >> 8));
	if (sceneState.image().appleRules) {
		for (byte &height : appleClip)
			height = MAX(height, floor);
		return;
	}
	for (uint i = 0; i < kActorColumns; ++i)
		ram[kClipDepths + i] = MAX(ram[kClipDepths + i], floor);
}

uint16 ResidentVideo::scaleDistance(bool vertical, byte index) const {
	auto readStep = [&](uint offset) {
		return offset < kBlockSize ? sceneState.blockData[offset] : screen[offset - kBlockSize];
	};
	const uint offset = (vertical ? kRowSteps : kColumnSteps) + index;
	return readStep(offset) | (readStep(offset + kHighPlane) << 8);
}

static byte projectHalfWidth(byte position, byte depth, byte *workRam) {
	byte &source = workRam[kSourceBits];
	byte &weight = workRam[kDepthBits];
	const byte scaled = depth + (depth >> 1) + (depth & 1);
	weight = ~MAX(0, int(scaled) - 16);
	source = position;
	byte result = 0;
	for (;;) {
		const bool add = source & 0x80;
		source <<= 1;
		const bool round = weight & 1;
		weight >>= 1;
		if (add)
			result += weight + round;
		else if (!weight)
			return result;
	}
}

void ResidentVideo::positionNarrowActor(byte actor) {
	auto &ram = sceneState.workRam;
	const uint32 speed = ram[kVelocityFraction + actor] | (ram[kVelocityLow + actor] << 8) |
						 (uint32(ram[kVelocityHigh + actor]) << 16);
	const uint32 step = sceneState.image().appleRules ? speed : speed << 3;
	WRITE_LE_UINT24(ram + kScaledSpeed, step);
	uint32 x = ram[kPositionFrac + actor] | (ram[kPositionLow + actor] << 8) |
			   (uint32(ram[kPositionHigh + actor]) << 16);
	x = (x + step) & kPositionMask;
	if (x >> 16)
		x = (x & kPositionSign) ? 0 : kMaxScreenX;
	ram[kPositionFrac + actor] = x;
	ram[kPositionHigh + actor] = 0;
	byte column = byte(x >> 8);
	const byte mode = sceneState.sceneMap[kNarrowActors];
	if (mode == 2)
		column = CLIP<byte>(column, 56, 200);
	ram[kPositionLow + actor] = column;
	const byte depth = sceneState.player().actors[actor].depth;
	if (mode < 2) {
		if (column & 0x80)
			column = projectHalfWidth(column & 0x7f, depth, ram) | 0x80;
		else
			column = projectHalfWidth(column ^ 0x7f, depth, ram) ^ 0x7f;
	}
	ram[kProjectedLow + actor] = column;
	ram[kProjectedHigh + actor] = ram[kProjectedFrac + actor] = 0;
	if (sceneState.image().appleRules) {
		auto &pos = sceneState.player().actors[actor];
		pos.xFraction = pos.xHigh = 0;
		pos.xLow = column;
	}
	if (ram[SceneState::kDepthBands] & 0x80) {
		byte band = 5;
		while (band && depth < sceneState.sceneMap[kBandDepths + band])
			--band;
		ram[kDepthBand] = band;
		const byte page = kFirstClipPage + band;
		WRITE_LE_UINT16(ram + kClipPage, page << 8);
		const byte *clip = sceneState.blockData + ((page - kBlockPageBase) << 8);
		if (sceneState.image().appleRules) {
			byte pos = ram[SceneState::kCameraSectorX] * 48;
			for (uint dest = 0; dest < 140; dest += 7) {
				for (uint i = 0; i < 7; ++i) {
					byte height = clip[pos++];
					if (i == 3) {
						height = MAX(height, clip[pos]);
						++pos;
					}
					appleClip[dest + i] = height;
				}
			}
			return;
		}
		byte pos = column + kNarrowColumns / 2;
		for (int i = kNarrowColumns - 1; i >= 0; --i)
			ram[kClipDepths + i] = clip[--pos];
	}
}

void ResidentVideo::sortActorSprites(const GameState &state) {
	byte *groups = sceneState.workRam + SceneState::kActorOrder;
	if (sceneState.workRam[SceneState::kActorWidthMode] & 0x80) {
		memset(groups, 0, 3);
		for (byte first = 0; first < 2; ++first)
			for (byte next = first + 1; next < 3; ++next)
				++groups[state.actors[first].depth > state.actors[next].depth ? first : next];
	} else {
		const uint player = (state.actors[kPlayerActor].depthHigh << 8) | state.actors[kPlayerActor].depth;
		const uint other = (state.actors[kNpcActor].depthHigh << 8) | state.actors[kNpcActor].depth;
		groups[0] = other < player ? 2 : 0;
		groups[2] = groups[0] ^ 2;
		groups[1] = 1;
	}
	groups[3] = 3;
}

void ResidentVideo::finishActorSprite(byte actor, const GameState &state, const Bytes &program) {
	auto &ram = sceneState.workRam;
	byte offset = ram[SceneState::kActorWidthMode] & 0x80 ? kNarrowJoin : kWideJoin;
	for (uint band = kSpriteBands - 1; band; --band) {
		const uint source = READ_LE_UINT16(ram + kSpritePointers + 2 * band) - kVideoRamBase;
		const uint dest = READ_LE_UINT16(ram + kSpritePointers + 2 * (band - 1)) - kVideoRamBase;
		for (uint i = 0; i < kSpriteRowBytes; ++i, ++offset)
			videoRam[dest + offset] = videoRam[source + offset];
	}
	const byte scene = state.currentScene;
	if ((scene == kBogOfEternalStench || scene == kBogReturn || !(ram[kDepthClipMode + actor] & 0x80)) && !(ram[SceneState::kActorWidthMode] & 0x80))
		memset(ram + kClipDepths, 0, kActorColumns);
	queueActorMode(actor, state, program);
}

void ResidentVideo::updateBandPointers(byte actor, byte group) {
	auto &ram = sceneState.workRam;
	ram[kPointerActor] = actor;
	const byte buffer = ram[kBufferIndices + actor];
	ram[kActiveBuffer + actor] = buffer;
	uint pointer = buffer & 0x80 ? uint(kBlankPointer) : sceneState.image().program[kFirstPointers - kResidentBase + buffer];
	for (uint band = 0; band < kSpriteBands; ++band) {
		ram[kBandPointers + 4 * band + group] = byte(pointer);
		if (!(buffer & 0x80))
			pointer = byte(pointer) + kBandStride + (pointer >> 8);
	}
}

void ResidentVideo::publishPendingActors() {
	GameState &player = sceneState.player();
	auto &ram = sceneState.workRam;
	if (!ram[SceneState::kSpriteRequest])
		return;
	for (int actor = 2; actor >= 0; --actor) {
		const byte group = ram[SceneState::kActorOrder + actor];
		ram[kGroupExpansion + group] = ram[kExpandActor + actor];
		ram[kGroupInk + group] = ram[SceneState::kActorInks + actor];
		ram[kGroupMode + group] = ram[SceneState::kVisibleModes + actor];
		if (ram[kBufferIndices + actor] != ram[kActiveBuffer + actor] || group != ram[kActiveOrder + actor])
			updateBandPointers(actor, group);
		ram[kActiveOrder + actor] = group;
	}
	if (ram[SceneState::kActorWidthMode] & 0x80) {
		for (int actor = 0; actor < 3; ++actor)
			memset(ram + kSlotInk + actor * 2, ram[kGroupInk + actor], 2);
		for (int actor = 2; actor >= 0; --actor) {
			if (sceneState.image().appleRules)
				continue;
			player.actors[actor].xFraction = kHalfUnit;
			player.actors[actor].xLow = ram[kProjectedLow + actor];
			player.actors[actor].xHigh = ram[kProjectedHigh + actor];
		}
	} else {
		ram[kExpansionMask] = (ram[kGroupExpansion] ? 7 : 0) | (ram[kGroupExpansion + 2] ? 0x38 : 0);
		memset(ram + kSlotInk, ram[kGroupInk], 3);
		memset(ram + kSlotInk + 3, ram[kGroupInk + 2], 3);
	}
	memset(ram + kSlotInk + 6, ram[kGroupInk + 3], 2);
	ram[SceneState::kSpriteRequest] = 0;
}

void ResidentVideo::positionExtraSprites(bool advanceItem) {
	auto &ram = sceneState.workRam;
	byte &high = ram[kHighBits];
	if ((ram[SceneState::kVisibleModes] & 0x80) || ram[SceneState::kVisibleModes + 3] >= 8) {
		memset(ram + kItemX, 0, 4);
		high >>= 2;
	} else {
		if (advanceItem && !(ram[kItemArcMode] & 0x80))
			sceneState.advanceItemDepth(4);
		if (advanceItem && !ram[SceneState::kItemSettled])
			sceneState.advanceItemDepth(42);
		const byte pointer = kItemSpriteBase + ram[SceneState::kVisibleModes + 3];
		ram[kItemPointer] = pointer;
		const byte fraction = ram[kGroupFraction + 3];
		const byte center = ram[kGroupHighX + 3] ? 0 : ram[kGroupX + 3];
		const bool narrow = ram[SceneState::kActorWidthMode] & 0x80;
		byte left = center - 40;
		byte right = 0;
		if (!narrow && (ram[kWorldMode] & 0x80) && pointer == kItemSpriteBase + kPairedItem) {
			ram[kItemPointer + 1] = pointer + 1;
			right = center - 34;
			left = right - 12;
		}
		if (narrow)
			left -= 3;
		ram[kPixelFraction] = fraction << 1;
		ram[kItemX] = (left << 1) | (fraction >> 7);
		ram[kItemX + 1] = (right << 1) | (fraction >> 7);
		high = (high >> 2) | ((left & 0x80) >> 1) | (right & 0x80);
		const byte depth = sceneState.player().actors[kItemActor].depth;
		ram[kItemY] = ram[kItemY + 1] = kFloorY - depth;
		const uint color = (kItemSpriteData - kVideoRamBase) + (pointer & 7) * kSpriteBlockSize;
		ram[kItemInk] = ram[kItemInk + 1] = videoRam[color];
	}
	ram[kItemHighX] = high & 0xc0;
}

void ResidentVideo::positionAppleActors() {
	enum { kWideOffset = 9, kNarrowOffset = 6, kItemSteps = 12 };
	auto &ram = sceneState.workRam;
	const bool narrow = ram[SceneState::kActorWidthMode] & 0x80;
	const uint32 view = READ_LE_UINT24(ram + kViewX);
	const uint32 offset = (narrow ? kNarrowOffset : kWideOffset) << 8;
	for (byte actor = 0; actor < kItemActor; ++actor) {
		const uint32 x = (actorX(sceneState.player(), actor) | 0x7f) - offset - view;
		ram[kGroupFraction + actor] = byte(x);
		ram[kGroupX + actor] = byte(x >> 8);
		ram[kGroupHighX + actor] = (x >> 16) & ram[kWorldHighMask];
	}
	const ActorPosition &item = sceneState.player().actors[kItemActor];
	ram[kGroupX + kItemActor] = item.xLow;
	ram[kGroupHighX + kItemActor] = item.xHigh;
	appleItemFrames[0] = appleItemFrames[1] = 0xff;
	const byte &frame = ram[SceneState::kVisibleModes + kItemActor];
	if ((ram[SceneState::kVisibleModes] & 0x80) || frame >= 8)
		return;
	for (int step = 0; step < kItemSteps; ++step) {
		if (!(ram[kItemArcMode] & 0x80))
			sceneState.advanceItemDepth(4);
		if (!ram[SceneState::kItemSettled])
			sceneState.advanceItemDepth(42);
	}
	appleItemFrames[0] = frame;
	if (!narrow && (ram[kWorldMode] & 0x80) && frame == kPairedItem)
		appleItemFrames[1] = frame + 1;
}

void ResidentVideo::positionActors(bool advanceItem) {
	if (sceneState.image().appleRules) {
		if (advanceItem)
			positionAppleActors();
		return;
	}
	auto &ram = sceneState.workRam;
	memcpy(_positionOrder, ram + kActiveOrder, sizeof(_positionOrder));
	const bool narrow = ram[SceneState::kActorWidthMode] & 0x80;
	const byte *program = sceneState.image().program.data();
	const uint32 view = READ_LE_UINT24(ram + kViewX);
	for (byte actor = 0; actor < 4; ++actor) {
		const byte mode = ram[SceneState::kVisibleModes + actor];
		const byte group = ram[kActiveOrder + actor];
		if (mode & 0x80) {
			ram[byte(kGroupMode + group)] = mode;
			continue;
		}
		uint32 x = actorX(sceneState.player(), actor);
		if (actor < 3) {
			if (mode && !narrow) {
				x += ram[kVelocityFraction + actor] | (ram[kVelocityLow + actor] << 8) |
					 (uint32(ram[kVelocityHigh + actor]) << 16);
				storeActorX(sceneState.player(), actor, x);
			}
			const uint table = narrow ? kNarrowCenter : kWideCenter;
			x -= uint32(program[table - kResidentBase + ram[byte(kGroupExpansion + group)]]) << 8;
		}
		x = (x | 0x7f) - view;
		ram[byte(kGroupFraction + group)] = x;
		ram[byte(kGroupX + group)] = x >> 8;
		ram[byte(kGroupHighX + group)] = (x >> 16) & ram[kWorldHighMask];
	}
	byte &high = ram[kHighBits];
	high = 0;
	const uint columns = narrow ? 2 : 3;
	for (uint slot = 0; slot < 6; slot += columns) {
		const uint group = narrow ? slot / 2 : 2 * (slot / 3);
		const bool hidden = ram[kGroupMode + group] & 0x80;
		const byte center = ram[kGroupHighX + group] ? 0 : ram[kGroupX + group];
		const byte fraction = ram[kGroupFraction + group];
		uint x = hidden ? uint(kOffscreenX) : uint(byte(center - 43)) * 2 + (fraction >> 7);
		const uint pitch = hidden ? 0 : program[kColumnPitch - kResidentBase + ram[kGroupExpansion + group]] * 2;
		if (!hidden)
			ram[kPixelFraction] = (fraction << 1) | (center >= 43);
		for (uint column = 0; column < columns; ++column, x += pitch) {
			ram[kSpriteX + slot + column] = byte(x);
			high = (high >> 1) | ((x & kSpriteHighBit) >> 1);
		}
	}
	positionExtraSprites(advanceItem);
}

} // namespace Labyrinth
