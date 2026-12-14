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

#include "labyrinth/resident_video.h"
#include "labyrinth/state.h"

namespace Labyrinth {

namespace {

enum {
	kWallBlank = 0x82,
	kSpanBaseMask = 0xfe00,
	kSpanStep = 128,
	kSpanOffsetMask = 511
};

enum {
	kHiddenPixel = 0xd0,
	kScrollMask = 0x17
};

enum RoomDisplayData {
	kProjectedX = 0x0234,
	kMarkerOrigin = 0x23c,
	kViewY = 0x2c,
	kLookAhead = 0x2f,
	kGroupX = 0x34,
	kGroupHighX = 0x38,
	kScrollFraction = 0x4e,
	kTileX = 0x4f,
	kBlockX = 0x50,
	kRiseFraction = 0x51,
	kTileY = 0x52,
	kBlockY = 0x53,
	kPanX = 0x54,
	kPanY = 0x55,
	kTileSource = 0x56,
	kNextBlocks = 0x58,
	kDrawColumn = 0x5b,
	kTileColumn = 0x5c,
	kMapIndex = 0x5d,
	kFineScroll = 0x62,
	kActiveOrder = 0x75,
	kMapShift = 0x105,
	kMapSpan = 0x106,
	kMapBackground = 0x107,
	kMapSizeX = 0x02c6,
	kMapSizeY = 0x02c9,
	kFieldInk = 0x02dd,
	kMarkerLow = 0x02f3,
	kMarkerHigh = 0x02f7,
	kMarkerInk = 0x02fb,
	kMarkerX = 0x02ff,
	kMarkerMsb = 0x0303,
	kStripHidden = 0x0304,
	kMapFineScroll = 0x0305,
	kShiftX = 0x037b,
	kShiftY = 0x037c,
	kPanLimit = 0x037d,
	kPanLatch = 0x425f,
	kOtherLead = 0x4260,
	kHoldCamera = 0x4261,
	kMinSectorX = 0x446a,
	kMaxSectorX = 0x446d,
	kMinSectorY = 0x4470,
	kMaxSectorY = 0x4473,
	kSectorViewX = 0x497e,
	kSectorViewY = 0x4981,
	kSignedColumn = 0x49da,
	kRowAddress = 0x4c51,
	kRowLow = 0x4dde,
	kRowHigh = 0x4dee,
	kTileOffsets = 0x4dfe,
	kBlockPages = 0x4e0e,
	kBlinkTimer = 0x5073,
	kMarkerActor = 0x5074,
	kPlayerHalf = 0x5075,
	kPlayerColumn = 0x5076,
	kWallDistance = 0x5077,
	kStripCell = 0x5079,
	kStripBlank = 0x507a,
	kRightStart = 0x507b,
	kLeftStart = 0x507c,
	kPrevBlockY = 0x507d,
	kPrevTileX = 0x507e,
	kPrevBlockX = 0x507f,
	kSceneTraitsTable = 0x594e,
	kColumnMasks = 0x59a1,
	kRowMasks = 0x59a8,
	kInventory = kWheelBase + kInventoryOffset,
	kItemCount = 23,
	kLeadLimit = 232,
	kLeadCenter = 58,
	kPanLeftEdge = 16,
	kPanRightEdge = 240,
	kPanCenter = 128,
	kLookLeft = 89,
	kLookRight = 168,
	kFastPanGap = 32,
	kPanRestLeft = 121,
	kPanRestRight = 136,
	kRightWallTile = 8,
	kLeftWallTile = 7,
	kOriginBias = 52,
	kFieldStart = 160,
	kFieldRows = 16,
	kFieldCells = 640,
	kScreenBase = 0xcc00,
	kBlockBase = 0xbc00,
	kStripStart = 0x348,
	kLeftStripBase = 0x347,
	kRightStripBase = 0x35a,
	kStripGlyph = 0xd2,
	kWallTerrain = 1,
	kWorldCenter = 0x8000
};

enum {
	kEditedTile = 0x5928,
	kEditedCell = 0x5929,
	kFirstSavedMap = 2,
	kTransientMap = 4
};

enum {
	kMessageCard = 0x6994,
	kWheelMode = 0x6995,
	kWheelRows = 0x370,
	kSelectedWordSize = 0x6682,
	kSelectedList = 0x6667,
	kPreviousList = 0x6666
};

enum {
	kSceneDrawing = 0x5097,
	kActorPixels = 0x2cc,
	kHighPixels = 0x2d4,
	kItemPixels = 0xd2
};

enum {
	kWordOffset = 0x6671,
	kActiveWheel = 0x6667,
	kWordLength = 0x6682,
	kRemaining = 0x61d9
};

enum {
	kSceneInks = 0x6998
};

enum {
	kColorPair = 0x5b3f,
	kSpanStart = 0x5b47,
	kSpanEnd = 0x5b4f,
	kSpanFirst = 0x5b57,
	kColorRow = 0x5b58,
	kSpanLast = 0x5b59,
	kColorCell = 0x5b5a,
	kPageChoice = 0x5b5c,
	kPageRow = 0x5b5d,
	kRowOffsets = 0x5b5e,
	kColorBaseLow = 0x5b66,
	kColorBaseHigh = 0x5b6e,
	kColorSource = 0x99,
	kColorStoreLow = 0x5c3b,
	kColorStoreHigh = 0x5c44,
	kColorRam = 0xd800
};

enum {
	kDrawingRow = 0x5a33
};

static const byte kBandRows[] = {2, 10, 2, 2};

uint32 playerX(const GameState &state) {
	return state.get(kPlayerXFraction) | (state.get(kPlayerXLow) << 8) | (uint32(state.get(kPlayerXHigh)) << 16);
}

byte rotateMapRow(byte value, byte shift, bool carry) {
	do {
		const byte next = (value >> 1) | (carry ? 0x80 : 0);
		carry = value & 1;
		value = next;
	} while (!(--shift & 0x80));
	return value;
}

} // namespace

byte ResidentVideo::playfieldInset() const {
	return workRam[kFineScroll] & 7;
}

byte ResidentVideo::playfieldInk() const {
	return (workRam[kVisibleModes] & 0x80) ? 0 : (workRam[kFieldInk] & 15);
}

void ResidentVideo::loadSceneItems(const GameState &state) {
	for (uint item = kItemCount; item; --item)
		residentByte(kInventory + item) = state.page()[kItemCounts - kStateBase + item];
	workRam[kSeconds] = state.get(kClockSeconds);
	workRam[kMinutes] = state.get(kClockMinutes);
	workRam[kHours] = state.get(kClockHours);
}

void ResidentVideo::saveSceneItems(GameState &state) {
	for (uint item = kItemCount; item; --item)
		state.setItemCount(item, residentByte(kInventory + item));
	state.set(kClockSeconds, workRam[kSeconds]);
	state.set(kClockMinutes, workRam[kMinutes]);
	state.set(kClockHours, workRam[kHours]);
}

void ResidentVideo::changeSceneTile(byte cell, byte tile) {
	tile &= 15;
	residentByte(kEditedTile) = tile;
	residentByte(kEditedCell) = cell;
	sceneMap[cell] = tile;
	const byte scene = _state->get(kCurrentScene);
	if (scene >= kFirstSavedMap && scene != kTransientMap)
		_state->rememberSceneTile(cell, tile);
	if (scene == kDoorKnockers || scene == kDoorKnockersReturn) {
		_state->set(kCurrentScene, scene == kDoorKnockers ? kDoorKnockersReturn : kDoorKnockers);
		_state->rememberSceneTile(cell, tile);
		_state->set(kCurrentScene, scene);
	}
	_state->set(kRequestedScene, 0);
}

void ResidentVideo::clearWheelColors() {
	if (!_state->get(kRequestedScene)) {
		if (workRam[kActorWidthMode] & 0x80)
			return;
		if (!residentByte(kMessageCard) &&
			(_state->get(kCurrentScene) == kWallOfHands || (residentByte(kWheelMode) & 0x80)))
			return;
	}
	memset(cellColors + kWheelRows, 0, 3 * kScreenColumns);
	residentByte(kSelectedWordSize) = residentByte(kSelectedList) = 0;
	residentByte(kPreviousList) = 0xff;
}

bool ResidentVideo::beginTileRedraw(bool &needsClear, const Common::Functor1<byte, void> *hook) {
	const bool narrow = workRam[kActorWidthMode] & 0x80;
	clearWheelColors();
	residentByte(kSceneDrawing) = 0xff;
	captureEntryTiles();
	needsClear = false;
	if (!placeSceneActors(hook))
		return false;
	workRam[kActorModes] = 1;
	workRam[kSceneIrqMode] = 0xff;
	const uint16 local = uint16(playerX(*_state) >> 8) - READ_LE_UINT16(workRam + kViewOrigin + 1);
	if (!(workRam[kPlayfieldHidden] & 0x80) && !narrow && !((local >> 8) & workRam[kWorldMask]) &&
		byte(local) >= 64 && byte(local) < 192 && _state->get(kDepthHigh) == workRam[kViewY + 2]) {
		residentByte(kSceneDrawing) = workRam[kActorWidthMode];
		return true;
	}
	if (narrow) {
		workRam[kPlayfieldHidden] = 0;
		resetCamera();
		return true;
	}
	memset(workRam + kMarkerX, 0, 3);
	workRam[kMarkerMsb] = 0;
	memset(workRam + kActorPixels, kHiddenPixel, 8);
	memset(workRam + kItemPixels, kHiddenPixel, 2);
	workRam[kHighPixels] = 0xff;
	needsClear = true;
	return true;
}

void ResidentVideo::clearPlayfieldRows() {
	memset(screen + kFieldStart, 0, 18 * kScreenColumns);
}

void ResidentVideo::clearTileField() {
	clearPlayfieldRows();
	workRam[kPlayfieldHidden] = 0;
	resetCamera();
}

void ResidentVideo::submitTileRedraw() {
	++workRam[kSpriteRequest];
	workRam[kSceneIrqMode] = workRam[kPlayfieldHidden] = 0;
	drawSceneTiles();
}

void ResidentVideo::restoreWheelColors() {
	if (_state->get(kCurrentScene) >= kLabyrinthScene || !(residentByte(kWheelMode) & 0x80)) {
		memset(cellColors + kWheelRows, 6, kScreenColumns);
		memset(cellColors + kWheelRows + kScreenColumns, 3, kScreenColumns);
		memset(cellColors + kWheelRows + 2 * kScreenColumns, 6, kScreenColumns);
		const byte offset = residentByte(kWordOffset + residentByte(kActiveWheel));
		for (byte count = residentByte(kWordLength); count; --count) {
			residentByte(kRemaining) = count;
			const uint cell = kWheelRows + kScreenColumns + byte(offset + count);
			if (cell < kScreenPageSize)
				cellColors[cell] = 1;
		}
	}
}

void ResidentVideo::finishTileRedraw() {
	restoreWheelColors();
	residentByte(kSceneDrawing) = 0xff;
	workRam[kRedrawStrip] = workRam[kSceneSetup] = workRam[kSceneSetup + 1] = 0xff;
	_state->set(kRequestedScene, 0xff);
}

void ResidentVideo::setSceneGeometry(byte scene) {
	memset(workRam + kSceneTraits, 0xff, 13);
	const byte trait = residentByte(kSceneTraitsTable + scene);
	if (!(trait & 0x80))
		workRam[kSceneTraits + trait] = 0;
	workRam[kActorWidthMode] = sceneMap[kNarrowActors] ? 0xff : 0;
	workRam[kMapColumnMask] = residentByte(kColumnMasks + sceneMap[kMapShift]);
	workRam[kMapRowMask] = residentByte(kRowMasks + sceneMap[kMapShift]);
	workRam[kWorldMask] = workRam[kMapColumnMask] >> 2;
	WRITE_LE_UINT24(workRam + kMapSizeX, uint32(sceneMap[kMapSpan]) << 14);
	WRITE_LE_UINT24(workRam + kMapSizeY, kWorldCenter);
}

void ResidentVideo::resetCamera() {
	uint32 x = playerX(*_state) - kWorldCenter;
	uint32 y = uint32(_state->get(kDepthHigh)) << 16;
	if (workRam[kActorWidthMode] & 0x80) {
		byte &sectorX = workRam[kCameraSectorX], &sectorY = workRam[kCameraSectorY];
		if (sectorX >= 3) {
			sectorX = 1;
			if (sceneMap[kNarrowActors] != 2) {
				const byte pos = _state->get(kPlayerXLow);
				sectorX = pos < residentByte(kMinSectorX + 1) ? 0 : (pos >= residentByte(kMaxSectorX + 1) ? 2 : 1);
			}
		}
		if (sectorY >= 3) {
			sectorY = 0;
			if (!(workRam[kDepthBands] & 0x80)) {
				const byte depth = _state->get(kPlayerDepth);
				sectorY = depth < residentByte(kMinSectorY + 1) ? 0 : (depth >= residentByte(kMaxSectorY + 1) ? 2 : 1);
			}
		}
		x = uint32(int32(int8(residentByte(kSectorViewX + sectorX))) * 256);
		y = uint32(residentByte(kSectorViewY + sectorY)) << 8;
	}
	if (!(workRam[kCameraFollow] & 0x80))
		x = 4 << 8;
	WRITE_LE_UINT24(workRam + kViewOrigin, x);
	WRITE_LE_UINT24(workRam + kViewY, y);
	const uint32 scroll = x + (kOriginBias << 8);
	workRam[kScrollFraction] = scroll >> 2;
	workRam[kTileX] = (scroll >> 10) & 15;
	workRam[kBlockX] = scroll >> 14;
	workRam[kFineScroll] = (workRam[kScrollFraction] >> 5) ^ kScrollMask;
	workRam[kRiseFraction] = y >> 3;
	workRam[kTileY] = (y >> 11) & 15;
	workRam[kBlockY] = y >> 15;
	workRam[kPanX] = workRam[kPanY] = workRam[kPanLimit] = 0;
}

void ResidentVideo::moveCameraAxis(bool vertical) {
	const uint base = vertical ? kRiseFraction : kScrollFraction;
	const int step = int8(workRam[vertical ? kPanY : kPanX]);
	const byte old = workRam[base + 1];
	const uint sum = workRam[base] + byte(step * 2);
	const uint tile = (step < 0 ? 255 : 0) + residentByte(kSignedColumn + old) + (sum >> 8);
	workRam[base] = sum;
	workRam[base + 1] = tile & 15;
	byte block = workRam[base + 2] + (step < 0 ? 255 : 0) + (tile >> 8);
	if (!vertical)
		block &= workRam[kMapColumnMask];
	workRam[base + 2] = block;
	const bool crossed = old != workRam[base + 1];
	const uint32 cell = (uint32(block) << 4) + workRam[base + 1];
	if (!vertical) {
		workRam[kFineScroll] = (byte(sum) >> 5) ^ kScrollMask;
		WRITE_LE_UINT24(workRam + kViewOrigin, ((cell << 8) + byte(sum)) * 4 - (kOriginBias << 8));
	} else if (crossed) {
		WRITE_LE_UINT24(workRam + kViewY, cell << 11);
	}
	if (crossed)
		workRam[vertical ? kShiftY : kShiftX] += step < 0 ? 1 : -1;
}

void ResidentVideo::scrollCamera() {
	const uint speed = workRam[kActorSpeed] | (workRam[kActorSpeed + 4] << 8) |
					   (uint32(workRam[kActorSpeed + 8]) << 16);
	uint16 lead = speed >> 2;
	const byte rear = workRam[kActiveOrder + 2];
	if (!(workRam[kVisibleModes + 2] & 0x80) && !workRam[byte(kGroupHighX + rear)] && workRam[byte(kGroupX + rear)] < kLeadLimit) {
		uint other = workRam[byte(kGroupX + rear)];
		const byte middle = workRam[kActiveOrder + 1];
		if (!(workRam[kVisibleModes + 1] & 0x80)) {
			residentByte(kOtherLead) = other;
			if (!workRam[byte(kGroupHighX + middle)] && workRam[byte(kGroupX + middle)] < kLeadLimit)
				other = (other + workRam[byte(kGroupX + middle)]) / 2;
			else
				other = workRam[byte(kGroupHighX + middle)] ? workRam[byte(kGroupHighX + middle)] : workRam[byte(kGroupX + middle)];
		}
		const int delta = int(other / 2) - kLeadCenter;
		const uint sum = lead + uint16(delta);
		lead = uint16(sum >> 1);
	}
	const uint16 aim = (playerX(*_state) >> 8) + lead - READ_LE_UINT16(workRam + kViewOrigin + 1);
	const byte high = (aim >> 8) & workRam[kWorldMask];
	byte look;
	if (high)
		look = (high ^ workRam[kWorldMask]) < high ? kPanLeftEdge : kPanRightEdge;
	else {
		look = CLIP<int>(byte(aim), kPanLeftEdge, kPanRightEdge);
		if (!(residentByte(kPanLatch) & 0x80)) {
			if (look >= kLookLeft && look < kLookRight)
				look = kPanCenter;
			else
				--residentByte(kPanLatch);
		}
	}
	workRam[kLookAhead] = look;
	workRam[kLookAhead + 1] = high;
	byte pan = workRam[kPanX] ^ kPanCenter;
	if (pan > look)
		pan -= pan - look >= kFastPanGap ? 2 : 1;
	else if (pan < look)
		pan += look - pan > kFastPanGap ? 2 : 1;
	if (pan >= kPanRestLeft && pan < kPanRestRight)
		residentByte(kPanLatch) = 0;
	workRam[kPanX] = pan ^ kPanCenter;
	const int step = int8(workRam[kPanX]);
	if (step && !residentByte(kHoldCamera) && workRam[kPanLimit] != byte(step > 0 ? -1 : 1)) {
		const byte old = workRam[kTileX];
		moveCameraAxis(false);
		if (old != workRam[kTileX])
			return;
	}
	if (workRam[kPanY])
		moveCameraAxis(true);
}

void ResidentVideo::advanceCamera() {
	if (workRam[kActorWidthMode] & 0x80) {
		if (sceneMap[kNarrowActors] != 2 && (_state->get(kRequestedScene) & workRam[kQueuedScene] & 0x80)) {
			auto changeSector = [&](uint axis, byte pos, uint lower, uint upper) {
				byte &sector = workRam[axis];
				while (pos < residentByte(lower + sector) || pos > residentByte(upper + sector)) {
					sector += pos < residentByte(lower + sector) ? -1 : 1;
					workRam[kQueuedScene] = 0;
				}
			};
			changeSector(kCameraSectorX, workRam[kProjectedX], kMinSectorX, kMaxSectorX);
			if (!(workRam[kDepthBands] & 0x80))
				changeSector(kCameraSectorY, _state->get(kPlayerDepth), kMinSectorY, kMaxSectorY);
		}
	} else if (workRam[kCameraFollow] & 0x80) {
		scrollCamera();
	}
	positionActors();
}

void ResidentVideo::drawTileRow(byte row) {
	if (row >= kFieldRows)
		return;
	const uint dest = residentByte(kRowLow + row) | (residentByte(kRowHigh + row) << 8);
	WRITE_LE_UINT16(&residentByte(kRowAddress), dest);
	const byte tileRow = row + workRam[kTileY];
	const uint blockRow = workRam[kBlockY] + (tileRow >= 16);
	const byte mapRow = rotateMapRow(byte(blockRow), sceneMap[kMapShift], blockRow > 255) & workRam[kMapRowMask];
	byte index = (workRam[kBlockX] & workRam[kMapColumnMask]) | mapRow;
	workRam[kMapIndex] = mapRow;
	workRam[kTileSource] = residentByte(kTileOffsets + (tileRow & 15));
	workRam[kTileSource + 1] = residentByte(kBlockPages + (sceneMap[index] & 15));
	for (uint i = 0; i < 3; ++i)
		workRam[kNextBlocks + i] = index + i + 1;
	byte column = workRam[kTileX];
	for (uint cell = 0; cell < kScreenColumns; ++cell) {
		const uint address = READ_LE_UINT16(workRam + kTileSource) + column;
		screen[dest - kScreenBase + cell] = blockData[address - kBlockBase];
		if (++column >= 16) {
			index = (workRam[kNextBlocks] & workRam[kMapColumnMask]) | mapRow;
			workRam[kTileSource + 1] = residentByte(kBlockPages + (sceneMap[index] & 15));
			workRam[kNextBlocks] = workRam[kNextBlocks + 1];
			workRam[kNextBlocks + 1] = workRam[kNextBlocks + 2];
			column = 0;
		}
	}
}

void ResidentVideo::drawTileColumn(byte column) {
	workRam[kDrawColumn] = column;
	const byte tile = column + workRam[kTileX];
	const uint block = (tile >> 4) + workRam[kBlockX];
	const byte mapX = block & workRam[kMapColumnMask];
	const byte mapY = rotateMapRow(workRam[kBlockY], sceneMap[kMapShift], block > 255) & workRam[kMapRowMask];
	const byte top = mapY | mapX;
	const byte next = ((top + workRam[kMapColumnMask] + 1) & workRam[kMapRowMask]) | mapX;
	workRam[kTileColumn] = tile & 15;
	workRam[kMapIndex] = sceneMap[top] & 15;
	workRam[kNextBlocks] = residentByte(kBlockPages + (sceneMap[next] & 15));
	workRam[kTileSource + 1] = residentByte(kBlockPages + workRam[kMapIndex]);
	workRam[kTileSource] = residentByte(kTileOffsets + workRam[kTileY]);
	for (int row = kFieldRows - 1; row >= 0; --row) {
		const uint address = READ_LE_UINT16(workRam + kTileSource) + workRam[kTileColumn];
		screen[kFieldStart + row * kScreenColumns + column] = blockData[address - kBlockBase];
		if (row) {
			if (workRam[kTileSource] < 16)
				workRam[kTileSource + 1] = workRam[kNextBlocks];
			workRam[kTileSource] -= 16;
		}
	}
}

void ResidentVideo::paintColorBands() {
	uint start = kFieldStart;
	for (uint band = 0; band < ARRAYSIZE(kBandRows); ++band) {
		const uint size = kBandRows[band] * kScreenColumns;
		memset(cellColors + start, residentByte(kSceneInks + band) & 15, size);
		start += size;
	}
}

void ResidentVideo::paintSceneColors() {
	if (!(workRam[kActorWidthMode] & workRam[kDepthBands] & 0x80)) {
		memcpy(&residentByte(kSceneInks), &sceneMap[kBandColors], 4);
		paintColorBands();
		return;
	}
	byte &page = residentByte(kPageChoice);
	page = workRam[kCameraSectorX];
	residentByte(kPageRow) = workRam[kCameraSectorY];
	residentByte(kColorRow) = 0;
	if (workRam[kCameraSectorY] >= 2)
		page = residentByte(kColorPair + page);
	for (uint half = 0; half < 2; ++half) {
		if (half && (residentByte(kPageRow) & 1))
			page = residentByte(kColorPair + page);
		const uint lower = kFieldStart - 1 + 320 * half, upper = lower + 160;
		WRITE_LE_UINT16(&residentByte(kColorStoreLow), kColorRam + lower);
		WRITE_LE_UINT16(&residentByte(kColorStoreHigh), kColorRam + upper);
		byte &cell = residentByte(kColorCell);
		cell = 0;
		do {
			uint16 source = (residentByte(kColorBaseLow + page) | (residentByte(kColorBaseHigh + page) << 8)) +
							residentByte(kRowOffsets + residentByte(kColorRow)++);
			auto drawSpan = [&](byte first, byte end) {
				WRITE_LE_UINT16(workRam + kColorSource, source);
				residentByte(kSpanFirst) = first;
				residentByte(kSpanLast) = end;
				do {
					const byte inks = blockData[source + first - kBlockBase];
					cellColors[lower + cell] = inks & 15;
					cellColors[upper + cell] = inks >> 4;
					++cell;
				} while (++first != end);
			};
			auto nextSpan = [&]() {
				source = (source & kSpanBaseMask) | ((source + kSpanStep) & kSpanOffsetMask);
			};
			const byte first = residentByte(kSpanStart + page);
			drawSpan(first, 16);
			nextSpan();
			if (first == 12) {
				drawSpan(0, 16);
				nextSpan();
			}
			drawSpan(0, 16);
			nextSpan();
			drawSpan(0, residentByte(kSpanEnd + page));
		} while (cell < 160);
	}
}

void ResidentVideo::drawSceneTiles() {
	textColors[0] = sceneMap[kMulticolorOne] & 15;
	textColors[1] = sceneMap[kMulticolorTwo] & 15;
	workRam[kFieldInk] = sceneMap[kMapBackground];
	paintSceneColors();
	residentByte(kHoldCamera) = 1;
	for (int row = kFieldRows - 1; row >= 0; --row) {
		residentByte(kDrawingRow) = row;
		drawTileRow(row);
	}
	residentByte(kHoldCamera) = 0;
}

void ResidentVideo::refreshPlayfield() {
	byte &horizontal = workRam[kShiftX];
	byte &vertical = workRam[kShiftY];
	if (horizontal) {
		const bool shiftLeft = horizontal & 0x80;
		horizontal += shiftLeft ? 1 : -1;
		for (uint row = 0; row < kFieldRows; ++row) {
			byte *cells = screen + kFieldStart + row * kScreenColumns;
			if (shiftLeft)
				memmove(cells, cells + 1, kScreenColumns - 1);
			else
				memmove(cells + 1, cells, kScreenColumns - 1);
		}
		drawTileColumn(shiftLeft ? kScreenColumns - 1 : 0);
		const bool wall = sceneMap[kTerrainTypes + workRam[kMapIndex]] == kWallTerrain;
		const byte wallTile = shiftLeft ? kRightWallTile : kLeftWallTile;
		workRam[kPanLimit] = wall && workRam[kTileColumn] == wallTile ? (shiftLeft ? 0xff : 1) : 0;
		return;
	}
	if (vertical) {
		const bool shiftDown = vertical & 0x80;
		vertical += shiftDown ? 1 : -1;
		byte *top = screen + kFieldStart;
		byte *second = top + kScreenColumns;
		if (shiftDown)
			memmove(second, top, kFieldCells - kScreenColumns);
		else
			memmove(top, second, kFieldCells - kScreenColumns);
		drawTileRow(shiftDown ? kFieldRows - 1 : 0);
		return;
	}
	updateMapStrip();
}

bool ResidentVideo::stripWallBetween(byte column, byte count, int step, bool skipFirst) {
	do {
		if (!skipFirst && sceneMap[kTerrainTypes + (sceneMap[column] & 15)] == kWallTerrain)
			return true;
		skipFirst = false;
		column += step;
		residentByte(kWallDistance) = --count;
	} while (count);
	return false;
}

void ResidentVideo::placeStripActor(byte actor) {
	residentByte(kMarkerActor) = actor;
	byte &low = workRam[kMarkerLow + actor], &high = workRam[kMarkerHigh + actor];
	if (!(workRam[kActorModes + actor] & 0x80)) {
		const uint32 x = _state->actorByte(kPlayerXFraction, actor) | (_state->actorByte(kPlayerXLow, actor) << 8) |
						 (uint32(_state->actorByte(kPlayerXHigh, actor)) << 16);
		const uint16 local = ((x - READ_LE_UINT24(workRam + kViewOrigin)) >> 8) + kMarkerOrigin;
		const uint16 marker = (local & ((workRam[kWorldMask] << 8) | 255)) >> 2;
		low = marker;
		high = marker >> 8;
		if (high < 2) {
			if (!actor)
				return;
			residentByte(kWallDistance) = byte(x >> 8) << 2;
			const byte player = residentByte(kPlayerColumn);
			const byte forward = ((x >> 14) - player) & workRam[kMapColumnMask];
			if (!forward)
				return;
			const byte backward = (forward ^ workRam[kMapColumnMask]) + 1;
			const bool right = backward >= forward;
			residentByte(kWallDistance) = right ? forward : backward;
			const bool secondHalf = residentByte(kPlayerHalf) & 0x80;
			if (!stripWallBetween(player, residentByte(kWallDistance), right ? 1 : -1, right == secondHalf))
				return;
		}
	}
	low = high = 0;
}

void ResidentVideo::tickStripColors() {
	if (workRam[kRoomStrip] & 0x80) {
		if (!(workRam[kRedrawStrip] & 0x80)) {
			memset(workRam + kMarkerX, 0, 4);
			memset(workRam + kMarkerLow, 0, 4);
			memset(workRam + kMarkerHigh, 0, 4);
			workRam[kMarkerMsb] = 0;
			workRam[kRedrawStrip] = 0xff;
		}
	} else {
		byte &timer = residentByte(kBlinkTimer);
		if (--timer & 0x80)
			timer = 29;
		workRam[kMarkerInk + 1] = 1;
		workRam[kMarkerInk] = timer >= 10;
	}
}

void ResidentVideo::updateMapStrip() {
	const uint32 x = playerX(*_state);
	residentByte(kPlayerHalf) = byte(x >> 8) << 2;
	residentByte(kPlayerColumn) = (x >> 14) & workRam[kMapColumnMask];
	placeStripActor(0);
	placeStripActor(2);
	if (!(workRam[kRoomStrip] & 0x80)) {
		workRam[kMarkerX + 1] = workRam[kMarkerLow + 2];
		workRam[kMarkerX] = workRam[kMarkerLow];
		workRam[kMarkerMsb] = ((workRam[kMarkerHigh + 2] & 1) << 1) | (workRam[kMarkerHigh] & 1);
	}
	if ((workRam[kStripHidden] | workRam[kRoomStrip]) & 0x80) {
		memset(screen + kStripStart, 0, kScreenColumns);
		workRam[kRedrawStrip] = 0xff;
		return;
	}
	if (!(workRam[kRedrawStrip] & 0x80) && workRam[kTileX] == residentByte(kPrevTileX) &&
		workRam[kBlockX] == residentByte(kPrevBlockX) && workRam[kBlockY] == residentByte(kPrevBlockY))
		return;
	residentByte(kPrevBlockY) = workRam[kBlockY];
	residentByte(kPrevBlockX) = workRam[kBlockX];
	residentByte(kPrevTileX) = workRam[kTileX];
	workRam[kMapFineScroll] = ~workRam[kTileX] & kScrollMask;
	workRam[kRedrawStrip] = 0;
	drawMapStrip();
}

void ResidentVideo::drawMapStrip() {
	residentByte(kRightStart) = !(workRam[kTileX] & 8);
	residentByte(kLeftStart) = 19 + residentByte(kRightStart);
	const byte row = rotateMapRow(workRam[kBlockY], sceneMap[kMapShift], false) & workRam[kMapRowMask];
	workRam[kMapIndex] = row;
	for (uint pass = 0; pass < 2; ++pass) {
		byte col = workRam[kBlockX] + 1;
		byte out = residentByte(pass ? kLeftStart : kRightStart);
		byte &blank = residentByte(kStripBlank);
		blank = out;
		do {
			residentByte(kStripCell) = out;
			col = (col & workRam[kMapColumnMask]) | row;
			const byte tile = sceneMap[col];
			if (tile & 0x80)
				blank = tile;
			const uint dest = (pass ? kLeftStripBase : kRightStripBase) + out;
			if (++blank & 0x80) {
				screen[dest] = screen[dest + 1] = 0;
			} else {
				byte terrain = sceneMap[kTerrainTypes + (tile & 15)];
				if (terrain & 0x80)
					terrain = 9;
				if (terrain == kWallTerrain) {
					blank = kWallBlank;
					if (pass)
						terrain = 12;
				}
				const uint glyph = kStripGlyph + byte(terrain << 1);
				screen[dest] = glyph;
				screen[dest + 1] = glyph + 1 + (glyph >> 8);
			}
			col += pass ? -1 : 1;
			out += pass ? -2 : 2;
		} while (pass ? !(out & 0x80) : out < 21);
	}
}

} // namespace Labyrinth
