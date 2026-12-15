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

#include "labyrinth/resident_video.h"

#include "common/endian.h"
#include "common/util.h"

#include "labyrinth/state.h"

namespace Labyrinth {

namespace {

enum {
	kMaxScreenX = 0xff00,
	kNegativeSpeed = 0x8000,
	kSpriteHighBit = 0x100
};

enum {
	kSpriteBaseLow = 0x5b33,
	kSpriteBaseHigh = 0x5b39,
	kBufferCount = 6,
	kSpriteBands = 7,
	kBandPageStride = 3,
	kSpriteBlockSize = 64,
	kSpriteScratch = 0xe800,
	kSpriteScratchSize = 512,
	kSpriteTail = 0xff00,
	kSpriteTailSize = 192,
	kTailPatternStart = 0xff8a,
	kSpriteRowBytes = 3,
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
	kClipDepths = 0x0311,
	kActorColumns = 36,
	kWorldMode = 0x0385,
	kItemArcMode = 0x038c,
	kItemVelocity = 0x038d,
	kItemLimit = 0x038f,
	kItemSettled = 0x0390,
	kWideCenter = 0x4890,
	kNarrowCenter = 0x4892,
	kColumnPitch = 0x4894,
	kFirstPointers = 0x49d0,
	kSceneDrawing = 0x5097,
	kBandStride = 12,
	kBlankPointer = 0xfc,
	kHalfUnit = 0x80,
	kNoActor = 0xff,
	kOffscreenX = 0x1d0,
	kItemSpriteBase = 0xa0,
	kPairedItem = 6,
	kItemSpriteData = 0xe83f,
	kFloorY = 192,
	kWideJoin = 0xaa,
	kNarrowJoin = 0x6a,
	kMovementInterval = 10
};

enum {
	kVicScreenX = 24,
	kViewLeft = 7,
	kViewRight = 311,
	kSpritePairs = 12,
	kVicBank = 0xc000,
	kRowHeight = 21,
	kBottomRow = 13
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

static const uint kSpriteRows = 21, kByteColumns = 12, kFirstRow = 13;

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
	const uint stride = kBandPageStride * 256;
	for (uint band = 0; band < kSpriteBands; ++band)
		workRam[kSpritePointers + 2 * band + 1] = (base + band * stride) >> 8;
	for (uint band = 0; band < kSpriteBands; ++band)
		workRam[kSpritePointers + 2 * band] = byte(base);
	const uint count = (workRam[kActorWidthMode] & 0x80 ? 2 : 3) * kSpriteBlockSize;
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
	if (!spriteBufferBase(program, workRam[kBufferIndices + actor], start))
		return false;
	const uint stride = kBandPageStride * 256;
	pixels.width = workRam[kActorWidthMode] & 0x80 ? 24 : 36;
	uint row = kFirstRow, band = kSpriteBands - 1;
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
	byte *indices = workRam + kBufferIndices;
	const bool narrow = workRam[kActorWidthMode] & 0x80;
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
	border = 0;
	verticalControl = 0;
	irqEnabled = false;
	CpuRegisters cpu = {};
	workRam[kBankMirror] = workRam[kCpuPort] = kGameBank;
	clearGameZeroPage(workRam, &cpu);
	initResidentState(workRam, &cpu);
	workRam[kBankMirror] = workRam[kCpuPort] = kRamBank;
	if (!image.prepareBank())
		return false;
	workRam[kBankMirror] = workRam[kCpuPort] = kGameBank;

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
	workRam[kHorizontalShadow] = kPlayfieldScroll;
	workRam[kScreenLayoutShadow] = kPlayfieldLayout;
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
	workRam[kActorWidthMode] = 0;
	for (byte buffer = 0; buffer < kBufferCount; buffer += 2) {
		uint base;
		if (!spriteBufferBase(program, buffer, base))
			return false;
		clearSpriteRows(base);
	}
	memset(workRam + kSpriteWork, 0, kSpriteWorkSize);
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
	return state.actorByte(kPlayerXFraction, actor) | (state.actorByte(kPlayerXLow, actor) << 8) |
		   (uint32(state.actorByte(kPlayerXHigh, actor)) << 16);
}

void storeActorX(GameState &state, byte actor, uint32 x) {
	state.setActorByte(kPlayerXFraction, actor, x);
	state.setActorByte(kPlayerXLow, actor, x >> 8);
	state.setActorByte(kPlayerXHigh, actor, x >> 16);
}

} // namespace

void ResidentVideo::tickSceneClock() {
	if (_state->get(kCurrentScene) == kFinalConfrontation)
		return;
	if (!(--workRam[kSecondTimer] & 0x80))
		return;
	const byte reload = 59;
	workRam[kSecondTimer] = reload;
	byte minutes = workRam[kMinutes];
	byte seconds = workRam[kSeconds] - 1;
	if (seconds & 0x80) {
		seconds = reload;
		if (--minutes & 0x80) {
			minutes = reload;
			if (--workRam[kHours] & 0x80)
				_state->set(kGameOutcome, 0);
		}
	}
	workRam[kSeconds] = seconds;
	workRam[kMinutes] = minutes;
}

void ResidentVideo::drawPublishedActors(Bytes &pixels) const {
	const bool narrow = workRam[kActorWidthMode] & 0x80;
	const uint slots = narrow ? 2 : 3;
	byte positionGroup[] = {0, 1, 2};
	for (uint actor = 0; actor < ARRAYSIZE(_positionOrder); ++actor) {
		const byte group = workRam[kActiveOrder + actor];
		if (group < ARRAYSIZE(positionGroup) && _positionOrder[actor] < ARRAYSIZE(positionGroup))
			positionGroup[group] = _positionOrder[actor];
	}
	for (int slot = 5; slot >= 0; --slot) {
		if (!(enabledSprites & (1 << slot)))
			continue;
		const uint group = narrow ? slot / slots : 2 * (slot / slots);
		if (workRam[kGroupMode + group] & 0x80)
			continue;
		const uint first = narrow ? positionGroup[group] * slots : positionGroup[group] / 2 * slots;
		const uint column = first + slot % slots;
		const int left = (workRam[kSpriteX + column] | (((workRam[kHighBits] >> column) & 1) << 8)) - kVicScreenX;
		const int pairWidth = workRam[kExpansionMask] & (1 << slot) ? 4 : 2;
		if (left >= kViewRight || left + int(kSpritePairs) * pairWidth <= kViewLeft)
			continue;
		const byte inks[] = {0, spriteColors[0], byte(workRam[kSlotInk + slot] & 15), spriteColors[1]};
		uint band = kSpriteBands - 1, row = kBottomRow;
		for (uint y = 0; y < SpritePixels::kHeight; ++y) {
			if (y >= kRowHeight && (y - kRowHeight) % (kRowHeight - 1) == 0)
				--band;
			const byte pointer = workRam[kBandPointers + 4 * band + group] + slot % slots;
			const uint address = kVicBank + pointer * kSpriteBlockSize + row * kSpriteRowBytes;
			if (address >= kVideoRamBase) {
				const byte *bits = videoRam + (address - kVideoRamBase);
				for (uint pair = 0; pair < kSpritePairs; ++pair) {
					const byte ink = (bits[pair / 4] >> (6 - 2 * (pair % 4))) & 3;
					if (ink) {
						const int x = left + pair * pairWidth;
						const uint line = (kPlayfieldTop + SpritePixels::kHeight - 1 - y) * kScreenWidth;
						for (int dot = MAX<int>(x, kViewLeft); dot < MIN<int>(x + pairWidth, kViewRight); ++dot)
							pixels[line + dot] = inks[ink];
					}
				}
			}
			row = row ? row - 1 : kRowHeight - 1;
		}
	}
}

bool ResidentVideo::isActorInView(byte actor) const {
	const uint16 actorX = _state->actorByte(kPlayerXLow, actor) | (_state->actorByte(kPlayerXHigh, actor) << 8);
	const uint16 cameraX = READ_LE_UINT16(workRam + kViewX + 1);
	const uint16 distance = actorX - cameraX;
	return ((distance >> 8) & workRam[kWorldHighMask]) == 0;
}

void ResidentVideo::queueActorMode(byte actor, const GameState &state, const Bytes &program) {
	workRam[kVisibleModes + actor] = workRam[kActorModes + actor];
	if (!(program[kSceneDrawing - kResidentBase] & 0x80) || (state.get(kRequestedScene) & 0x80))
		++workRam[kSpriteRequest];
}

bool ResidentVideo::selectActorRedraw(byte actor) {
	const byte previous = residentByte(kShapeDepth + actor);
	residentByte(kPreviousDepth) = previous;
	const byte depth = _state->actorByte(kPlayerDepth, actor) + workRam[kRiseLow + actor] + workRam[kHeadOffset + actor];
	residentByte(kShapeDepth + actor) = depth;

	const byte mode = workRam[kActorModes + actor];
	if (mode & 0x80) {
		workRam[kVisibleModes + actor] = mode;
		return false;
	}
	const bool inView = isActorInView(actor);
	if (mode && !inView) {
		workRam[kShapeDirty + actor] = 0xff;
		queueActorMode(actor, *_state, _image->program);
		return false;
	}
	if (!mode && depth == previous && !(inView && (workRam[kShapeDirty + actor] & 0x80))) {
		workRam[kVisibleModes + actor] = mode;
		return false;
	}
	residentByte(kDrawingActor) = actor;
	workRam[kShapeDirty + actor] = 0;
	return true;
}

ActorScale ResidentVideo::prepareActorScale(byte actor) {
	const byte mode = workRam[kActorScaleModes + actor];
	workRam[kScaleMode] = mode;
	if (!(mode & 0x80)) {
		byte scale = 255;
		if (!mode) {
			const byte high = _state->actorByte(kDepthHigh, actor);
			if (!high) {
				byte row = _state->actorByte(kPlayerDepth, actor) >> 1;
				if (!(workRam[kWorldMode] & 0x80))
					row = (row + 8) >> 1;
				else if (workRam[kActorWidthMode] & 0x80)
					row >>= 1;
				scale = residentByte(kDepthScales + row);
			} else if (!(high & 0x80)) {
				scale = 1;
			}
			if (workRam[kActorWidthMode] & 0x80)
				scale = MAX<byte>(1, scale >> 1);
		}
		workRam[kScaleX] = workRam[kScaleY] = scale;
	}
	for (uint axis = 0; axis < 2; ++axis) {
		const byte scale = workRam[kScaleX + axis];
		if (residentByte(kPreviousScale + axis) == scale)
			continue;
		residentByte(kPreviousScale + axis) = scale;
		const uint16 step = uint16(scale) + 1;
		WRITE_LE_UINT16(&residentByte(kScaleSteps + 2 * axis), step);
		byte *low = blockData + kScaleTables + 2 * kScaleEntries * axis;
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
	return {READ_LE_UINT16(&residentByte(kScaleSteps)), READ_LE_UINT16(&residentByte(kScaleSteps + 2))};
}

void ResidentVideo::beginActorPose(byte actor) {
	workRam[kActiveBody] = workRam[kBodyBaseLow + actor];
	workRam[kActiveBody + 1] = workRam[kBodyBaseHigh + actor];
	WRITE_LE_UINT16(workRam + kPosePointer, kPoseArray + actor * kPoseStride);
	workRam[kExpandActor + actor] = residentByte(kExpandShape);
	residentByte(kDrawWidth) = workRam[kActorWidthMode] & 0x80 ? 24 : 36;
}

void ResidentVideo::clipBelowHead(byte actor) {
	if (workRam[kDepthClipMode + actor] & workRam[kWorldMode] & 0x80)
		return;
	const int depth = _state->actorByte(kPlayerDepth, actor);
	const byte floor = MAX(0, depth - int(scaleDistance(true, 3) >> 8));
	for (uint i = 0; i < kActorColumns; ++i)
		workRam[kClipDepths + i] = MAX(workRam[kClipDepths + i], floor);
}

uint16 ResidentVideo::scaleDistance(bool vertical, byte index) const {
	auto readStep = [&](uint offset) {
		return offset < kBlockSize ? blockData[offset] : screen[offset - kBlockSize];
	};
	const uint offset = (vertical ? kRowSteps : kColumnSteps) + index;
	return readStep(offset) | (readStep(offset + kHighPlane) << 8);
}

static byte projectHalfWidth(byte position, byte depth, byte *workRam) {
	byte &source = workRam[kSourceBits], &weight = workRam[kDepthBits];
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
	const uint32 speed = workRam[kVelocityFraction + actor] | (workRam[kVelocityLow + actor] << 8) |
						 (uint32(workRam[kVelocityHigh + actor]) << 16);
	const uint32 step = speed << 3;
	WRITE_LE_UINT24(workRam + kScaledSpeed, step);
	uint32 x = workRam[kPositionFrac + actor] | (workRam[kPositionLow + actor] << 8) |
			   (uint32(workRam[kPositionHigh + actor]) << 16);
	x = (x + step) & kPositionMask;
	if (x >> 16)
		x = (x & kPositionSign) ? 0 : kMaxScreenX;
	workRam[kPositionFrac + actor] = x;
	workRam[kPositionHigh + actor] = 0;
	byte column = byte(x >> 8);
	const byte mode = sceneMap[kNarrowActors];
	if (mode == 2)
		column = CLIP<byte>(column, 56, 200);
	workRam[kPositionLow + actor] = column;
	const byte depth = _state->actorByte(kPlayerDepth, actor);
	if (mode < 2) {
		if (column & 0x80)
			column = projectHalfWidth(column & 0x7f, depth, workRam) | 0x80;
		else
			column = projectHalfWidth(column ^ 0x7f, depth, workRam) ^ 0x7f;
	}
	workRam[kProjectedLow + actor] = column;
	workRam[kProjectedHigh + actor] = workRam[kProjectedFrac + actor] = 0;
	if (workRam[kDepthBands] & 0x80) {
		byte band = 5;
		while (band && depth < sceneMap[kBandDepths + band])
			--band;
		workRam[kDepthBand] = band;
		const byte page = kFirstClipPage + band;
		WRITE_LE_UINT16(workRam + kClipPage, page << 8);
		const byte *clip = blockData + ((page - kBlockPageBase) << 8);
		byte pos = column + kNarrowColumns / 2;
		for (int i = kNarrowColumns - 1; i >= 0; --i)
			workRam[kClipDepths + i] = clip[--pos];
	}
}

bool ResidentVideo::takeMovementTick() {
	if (workRam[kMoveTimer] < kMovementInterval)
		return false;
	workRam[kMoveTimer] = 0;
	return true;
}

void ResidentVideo::sortActorSprites(const GameState &state) {
	byte *groups = workRam + kActorOrder;
	if (workRam[kActorWidthMode] & 0x80) {
		memset(groups, 0, 3);
		for (byte first = 0; first < 2; ++first)
			for (byte next = first + 1; next < 3; ++next)
				++groups[state.actorByte(kPlayerDepth, first) > state.actorByte(kPlayerDepth, next) ? first : next];
	} else {
		const uint player = (state.actorByte(kDepthHigh, 0) << 8) | state.get(kPlayerDepth);
		const uint other = (state.actorByte(kDepthHigh, 2) << 8) | state.get(kNpcDepth);
		groups[0] = other < player ? 2 : 0;
		groups[2] = groups[0] ^ 2;
		groups[1] = 1;
	}
	groups[3] = 3;
}

void ResidentVideo::finishActorSprite(byte actor, const GameState &state, const Bytes &program) {
	byte offset = workRam[kActorWidthMode] & 0x80 ? kNarrowJoin : kWideJoin;
	for (uint band = kSpriteBands - 1; band; --band) {
		const uint source = READ_LE_UINT16(workRam + kSpritePointers + 2 * band) - kVideoRamBase;
		const uint dest = READ_LE_UINT16(workRam + kSpritePointers + 2 * (band - 1)) - kVideoRamBase;
		for (uint i = 0; i < kSpriteRowBytes; ++i, ++offset)
			videoRam[dest + offset] = videoRam[source + offset];
	}
	const byte scene = state.get(kCurrentScene);
	if ((scene == kBogOfEternalStench || scene == kBogReturn || !(workRam[kDepthClipMode + actor] & 0x80)) && !(workRam[kActorWidthMode] & 0x80))
		memset(workRam + kClipDepths, 0, kActorColumns);
	queueActorMode(actor, state, program);
}

void ResidentVideo::updateBandPointers(byte actor, byte group) {
	workRam[kPointerActor] = actor;
	const byte buffer = workRam[kBufferIndices + actor];
	workRam[kActiveBuffer + actor] = buffer;
	uint pointer = buffer & 0x80 ? uint(kBlankPointer) : _image->program[kFirstPointers - kResidentBase + buffer];
	for (uint band = 0; band < kSpriteBands; ++band) {
		workRam[kBandPointers + 4 * band + group] = byte(pointer);
		if (!(buffer & 0x80))
			pointer = byte(pointer) + kBandStride + (pointer >> 8);
	}
}

void ResidentVideo::publishPendingActors() {
	if (!workRam[kSpriteRequest])
		return;
	for (int actor = 2; actor >= 0; --actor) {
		const byte group = workRam[kActorOrder + actor];
		workRam[kGroupExpansion + group] = workRam[kExpandActor + actor];
		workRam[kGroupInk + group] = workRam[kActorInks + actor];
		workRam[kGroupMode + group] = workRam[kVisibleModes + actor];
		if (workRam[kBufferIndices + actor] != workRam[kActiveBuffer + actor] || group != workRam[kActiveOrder + actor])
			updateBandPointers(actor, group);
		workRam[kActiveOrder + actor] = group;
	}
	if (workRam[kActorWidthMode] & 0x80) {
		for (int actor = 0; actor < 3; ++actor)
			memset(workRam + kSlotInk + actor * 2, workRam[kGroupInk + actor], 2);
		for (int actor = 2; actor >= 0; --actor) {
			_state->setActorByte(kPlayerXFraction, actor, kHalfUnit);
			_state->setActorByte(kPlayerXLow, actor, workRam[kProjectedLow + actor]);
			_state->setActorByte(kPlayerXHigh, actor, workRam[kProjectedHigh + actor]);
		}
	} else {
		workRam[kExpansionMask] = (workRam[kGroupExpansion] ? 7 : 0) | (workRam[kGroupExpansion + 2] ? 0x38 : 0);
		memset(workRam + kSlotInk, workRam[kGroupInk], 3);
		memset(workRam + kSlotInk + 3, workRam[kGroupInk + 2], 3);
	}
	memset(workRam + kSlotInk + 6, workRam[kGroupInk + 3], 2);
	workRam[kSpriteRequest] = 0;
}

void ResidentVideo::advanceItemDepth(byte gravity) {
	const uint16 speed = READ_LE_UINT16(workRam + kItemVelocity) - gravity;
	WRITE_LE_UINT16(workRam + kItemVelocity, speed);
	const uint16 height = (_state->actorByte(kPlayerDepth, 3) << 8) | _state->actorByte(kDepthFraction, 3);
	const uint16 next = height + speed;
	_state->setActorByte(kDepthFraction, 3, next);
	_state->setActorByte(kPlayerDepth, 3, next >> 8);
	if (gravity == 4) {
		if ((speed & kNegativeSpeed) && (next >> 8) < workRam[kItemLimit])
			workRam[kVisibleModes + 3] = workRam[kActorModes + 3] = kNoActor;
	} else if (--workRam[kItemLimit] & 0x80) {
		workRam[kActorModes + 3] = kNoActor;
		workRam[kVisibleModes + 3] = 7;
		workRam[kItemSettled] = 1;
	}
}

void ResidentVideo::positionExtraSprites() {
	byte &high = workRam[kHighBits];
	if ((workRam[kVisibleModes] & 0x80) || workRam[kVisibleModes + 3] >= 8) {
		memset(workRam + kItemX, 0, 4);
		high >>= 2;
	} else {
		if (!(workRam[kItemArcMode] & 0x80))
			advanceItemDepth(4);
		if (!workRam[kItemSettled])
			advanceItemDepth(42);
		const byte pointer = kItemSpriteBase + workRam[kVisibleModes + 3];
		workRam[kItemPointer] = pointer;
		const byte fraction = workRam[kGroupFraction + 3];
		const byte center = workRam[kGroupHighX + 3] ? 0 : workRam[kGroupX + 3];
		const bool narrow = workRam[kActorWidthMode] & 0x80;
		byte left = center - 40, right = 0;
		if (!narrow && (workRam[kWorldMode] & 0x80) && pointer == kItemSpriteBase + kPairedItem) {
			workRam[kItemPointer + 1] = pointer + 1;
			right = center - 34;
			left = right - 12;
		}
		if (narrow)
			left -= 3;
		workRam[kPixelFraction] = fraction << 1;
		workRam[kItemX] = (left << 1) | (fraction >> 7);
		workRam[kItemX + 1] = (right << 1) | (fraction >> 7);
		high = (high >> 2) | ((left & 0x80) >> 1) | (right & 0x80);
		const byte depth = _state->actorByte(kPlayerDepth, 3);
		workRam[kItemY] = workRam[kItemY + 1] = kFloorY - depth;
		const uint color = (kItemSpriteData - kVideoRamBase) + (pointer & 7) * kSpriteBlockSize;
		workRam[kItemInk] = workRam[kItemInk + 1] = videoRam[color];
	}
	workRam[kItemHighX] = high & 0xc0;
}

void ResidentVideo::positionActors() {
	memcpy(_positionOrder, workRam + kActiveOrder, sizeof(_positionOrder));
	const bool narrow = workRam[kActorWidthMode] & 0x80;
	const byte *program = _image->program.data();
	const uint32 view = READ_LE_UINT24(workRam + kViewX);
	for (byte actor = 0; actor < 4; ++actor) {
		const byte mode = workRam[kVisibleModes + actor];
		const byte group = workRam[kActiveOrder + actor];
		if (mode & 0x80) {
			workRam[byte(kGroupMode + group)] = mode;
			continue;
		}
		uint32 x = actorX(*_state, actor);
		if (actor < 3) {
			if (mode && !narrow) {
				x += workRam[kVelocityFraction + actor] | (workRam[kVelocityLow + actor] << 8) |
					 (uint32(workRam[kVelocityHigh + actor]) << 16);
				storeActorX(*_state, actor, x);
			}
			const uint table = narrow ? kNarrowCenter : kWideCenter;
			x -= uint32(program[table - kResidentBase + workRam[byte(kGroupExpansion + group)]]) << 8;
		}
		x = (x | 0x7f) - view;
		workRam[byte(kGroupFraction + group)] = x;
		workRam[byte(kGroupX + group)] = x >> 8;
		workRam[byte(kGroupHighX + group)] = (x >> 16) & workRam[kWorldHighMask];
	}
	byte &high = workRam[kHighBits];
	high = 0;
	const uint columns = narrow ? 2 : 3;
	for (uint slot = 0; slot < 6; slot += columns) {
		const uint group = narrow ? slot / 2 : 2 * (slot / 3);
		const bool hidden = workRam[kGroupMode + group] & 0x80;
		const byte center = workRam[kGroupHighX + group] ? 0 : workRam[kGroupX + group];
		const byte fraction = workRam[kGroupFraction + group];
		uint x = hidden ? uint(kOffscreenX) : uint(byte(center - 43)) * 2 + (fraction >> 7);
		const uint pitch = hidden ? 0 : program[kColumnPitch - kResidentBase + workRam[kGroupExpansion + group]] * 2;
		if (!hidden)
			workRam[kPixelFraction] = (fraction << 1) | (center >= 43);
		for (uint column = 0; column < columns; ++column, x += pitch) {
			workRam[kSpriteX + slot + column] = byte(x);
			high = (high >> 1) | ((x & kSpriteHighBit) >> 1);
		}
	}
	positionExtraSprites();
}

} // namespace Labyrinth
