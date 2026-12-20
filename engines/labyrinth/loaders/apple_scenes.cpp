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

#include "labyrinth/loaders/apple2.h"

#include "common/util.h"
#include "labyrinth/graphics/c64/resident_video.h"

namespace Labyrinth {

namespace {

enum {
	kRoomWheel = 0x301d,
	kWheelBytes = 225,
	kMarkPatterns = 0x39c7,
	kMarkColumns = 0x39d2,
	kMarkRows = 0x39d9,
	kSectorLimits = 0x446a,
	kSectorViews = 0x497e,
	kPathMasks = 0x5517,
	kColorPair = 0x5b3f,
	kSpanStart = 0x5b47,
	kSpanEnd = 0x5b4f,
	kRowOffsets = 0x5b5e,
	kColorLow = 0x5b66,
	kColorHigh = 0x5b6e,
	kSceneNames = 0x592a,
	kActorColors = 0x5985,
	kActorScales = 0x5993,
	kGapDirections = 0x3c38,
	kDepthLimits = 0x41f0,
	kRiseStep = 0x3420,
	kDepthOverride = 0x341b,
	kTextMode = 0x6995,
	kDepthScales = 0x2bc3,
	kWideCenter = 0x4890,
	kNarrowCenter = 0x4892,
	kColumnPitch = 0x4894,
	kFirstPointers = 0x49d0,
	kSignedColumn = 0x49da,
	kScreenRowLow = 0x4dde,
	kScreenRowHigh = 0x4dee,
	kTileOffsets = 0x4dfe,
	kBlockPages = 0x4e0e,
	kSpriteBaseLow = 0x5b33,
	kSpriteBaseHigh = 0x5b39,
	kFirstRow = 0x2e63,
	kRowSize = 11,
	kRowHigh = 0x7500,
	kRowLow = 0x7600,
	kSpriteRows = 0x7700,
	kLaneTable = 0x7800,
	kPackedColumns = 0x7830,
	kKeepMasks = 0x7860,
	kInkTable = 0x7870,
	kTableLow = 0x78d0,
	kTableHigh = 0x78e8,
	kSpriteBase = 0xea00,
	kBlockBase = 0xbc00,
	kScreenBase = 0xcc00,
	kCellCount = 16,
	kSpriteHeight = 21,
	kSpriteWidth = 12,
	kPartsPerActor = 8,
	kBufferCount = 6
};

void buildDisplayTables(ResidentImage &image) {
	static const byte markPatterns[] = {2, 4, 6, 7};
	static const byte sectorLimits[] = {0, 96, 144, 111, 159, 255, 0, 88, 152, 103, 167, 255};
	static const byte sectorViews[] = {208, 0, 48, 0, 64, 128};
	static const byte spanStarts[] = {0, 12, 8, 12};
	static const byte spanEnds[] = {8, 4, 16, 4};
	memcpy(&image.at(kMarkPatterns), markPatterns, sizeof(markPatterns));
	memcpy(&image.at(kSectorLimits), sectorLimits, sizeof(sectorLimits));
	memcpy(&image.at(kSectorViews), sectorViews, sizeof(sectorViews));
	for (uint band = 0; band < 7; ++band) {
		image.at(kMarkColumns + band) = band * 16;
		image.at(kMarkRows + band) = (7 - band) * 32;
	}
	for (uint page = 0; page < 8; ++page) {
		image.at(kColorPair + page) = page ^ 4;
		image.at(kSpanStart + page) = spanStarts[page % 4];
		image.at(kSpanEnd + page) = spanEnds[page % 4];
		image.at(kRowOffsets + page) = page * 16;
		image.at(kColorLow + page) = page % 4 == 2 ? 128 : 0;
		image.at(kColorHigh + page) = 0xc0 + (page / 4) * 2 + (page % 4 == 3);
	}
	for (int row = 0; row < 64; ++row)
		image.at(kDepthScales + row) = CLIP(255 - (row - 12) * 8, 1, 255);
	for (uint i = 0; i < 2; ++i) {
		image.at(kWideCenter + i) = 9 << i;
		image.at(kNarrowCenter + i) = 6 << i;
		image.at(kColumnPitch + i) = kSpriteWidth << i;
	}
	for (uint i = 0; i < kBufferCount; ++i) {
		const uint base = kSpriteBase + i * 2 * kSpriteBlockSize;
		image.at(kSpriteBaseLow + i) = byte(base);
		image.at(kSpriteBaseHigh + i) = base >> 8;
		image.at(kFirstPointers + i) = byte(base / kSpriteBlockSize);
	}
	for (uint i = 0; i < kCellCount; ++i) {
		const uint dest = kScreenBase + (kPlayfieldTop / kGlyphHeight + kCellCount - i - 1) * kScreenColumns;
		image.at(kScreenRowLow + i) = byte(dest);
		image.at(kScreenRowHigh + i) = dest >> 8;
		image.at(kSignedColumn + i) = i < 8 ? i : byte(i - kCellCount);
		image.at(kTileOffsets + i) = (kCellCount - i - 1) * kCellCount;
		image.at(kBlockPages + i) = (kBlockBase >> 8) + i;
		const uint shift = 6 - 2 * (i / 4);
		const byte color = i & 3;
		image.at(kInkTable + i) = color << shift;
		image.at(kKeepMasks + i) = color ? byte(~((3 - color) << shift)) : 0xff;
	}
	for (uint row = 0; row < 256; ++row) {
		const uint address = kFirstRow + (row < SpritePixels::kHeight ? row : 0) * kRowSize;
		image.at(kRowHigh + row) = address >> 8;
		image.at(kRowLow + row) = byte(address);
	}
	for (uint row = 0; row < kSpriteHeight; ++row) {
		for (uint col = 0; col < kSpriteWidth; ++col)
			image.at(kSpriteRows + row * kSpriteWidth + col) = col / kSpriteRowBytes * kSpriteBlockSize + row * kSpriteRowBytes + col % kSpriteRowBytes;
	}
	for (uint col = 0; col < kSpriteWidth * 4; ++col) {
		image.at(kLaneTable + col) = (col % 4) * 4;
		image.at(kPackedColumns + col) = col / 4;
	}
	for (uint actor = 0; actor < 3; ++actor) {
		for (uint part = 1; part <= 6; ++part) {
			const uint entry = actor * kPartsPerActor + part;
			const uint address = (actor ? kNpcLoadBase : kAvatarLoadBase) + kActionStates + (part - 1) * kActionTableSize;
			image.at(kTableLow + entry) = byte(address);
			image.at(kTableHigh + entry) = address >> 8;
		}
	}
}

} // namespace

bool AppleStartup::prepareScenes(ResidentImage &image) const {
	static const struct {
		uint source, target, size;
	} tables[] = {
		{0x1f40, kGapDirections, 16},
		{0x23d4, SceneState::kFirstPart, 93},
		{0x251f, kDepthLimits, 32},
		{0x2f7a, kPathMasks, 4},
		{0x3340, kSceneNames, kActorColors - kSceneNames},
		{0x33aa, kActorColors, kActorCount},
		{0x33d7, kActorScales, kActorCount + 2 * (kRowMasks - kColumnMasks)}
	};
	if (image.bank.size() != kRelocatedSize)
		return false;
	for (const auto &table : tables)
		if (resident.size() < table.source + table.size)
			return false;
	image.program = Bytes(kRelocatedSource - kResidentBase, 0);
	for (const auto &table : tables)
		memcpy(&image.at(table.target), resident.data() + table.source, table.size);
	image.separateCards = image.fullTileColors = true;
	image.appleRules = true;
	image.hasWallOfHands = false;
	image.at(kRoomSuffix - 1) = 'U';
	image.at(kObjectSuffix - 1) = 'O';
	image.at(kAvatarFileSuffix - 1) = 'A';
	image.clearSceneMembers();
	image.at(kDepthOverride) = image.at(kRiseStep) = image.at(kTextMode) = 0xff;
	buildDisplayTables(image);
	if (shuffle.size() < kRoomWheel + kWheelBytes)
		return false;
	memcpy(&image.at(kWheelBase), shuffle.data() + kRoomWheel, kWheelBytes);
	return prepareRoomText(image);
}

bool AppleLoader::loadObjects(const char *name, Bytes &objects) const {
	enum {
		kFrames = 8,
		kHeader = 4,
		kObjectColors = 2 * kFrames,
		kNewColumn = 0x80,
		kAccent = 0x40,
		kEnd = 0xff
	};
	Bytes source;
	if (!readMember(name, source) || source.size() < 3 * kFrames)
		return false;
	Bytes sprites(kFrames * kSpriteBlockSize, 0);
	for (uint frame = 0; frame < kFrames; ++frame) {
		const uint offset = source[frame] | (source[kFrames + frame] << 8);
		if (offset < 3 * kFrames || offset + kHeader >= source.size())
			return false;
		const int anchor = int8(source[offset]);
		int x = (anchor == -kSpriteWidth || !anchor ? 0 : kSpriteWidth / 2 + anchor) - 1;
		int y = 0;
		byte *sprite = sprites.data() + frame * kSpriteBlockSize;
		sprite[kSpriteBlockSize - 1] = source[kObjectColors + frame];
		uint pos = offset + kHeader;
		for (; pos < source.size() && source[pos] != kEnd; ++pos) {
			const byte token = source[pos];
			if (token & kNewColumn) {
				++x;
				y = kSpriteHeight - 1;
			}
			const int length = (token & 15) + 1;
			if (x < 0 || x >= kSpriteWidth || y < length - 1)
				return false;
			for (int i = 0; i < length; ++i, --y) {
				const byte color = (token & kAccent) && i == length - 1 ? 3 : (token >> 4) & 3;
				sprite[y * kSpriteRowBytes + x / 4] |= color << (6 - 2 * (x % 4));
			}
		}
		if (pos == source.size())
			return false;
	}
	objects.swap(sprites);
	return true;
}

} // namespace Labyrinth
