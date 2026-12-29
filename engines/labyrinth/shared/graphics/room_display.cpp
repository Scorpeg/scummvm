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

#include "labyrinth/shared/game/state.h"
#include "labyrinth/shared/graphics/resident_video.h"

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
	kMapBackground = 0x107,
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
	kAppleOriginBias = 48,
	kApplePanStep = 8,
	kAppleViewLeft = 120,
	kAppleViewRight = 136,
	kAppleWestWall = 10,
	kAppleEastWall = 8,
	kFieldStart = 160,
	kFieldRows = 16,
	kFieldCells = 640,
	kScreenBase = 0xcc00,
	kColorBase = 0xd800,
	kFloorStart = 16 * kScreenColumns,
	kFloorCells = 4 * kScreenColumns,
	kHighlightInk = 15,
	kBlockBase = 0xbc00,
	kStripStart = 0x348,
	kLeftStripBase = 0x347,
	kRightStripBase = 0x35a,
	kStripGlyph = 0xd2,
	kWallTerrain = 1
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
	return state.actors[kPlayerActor].xFraction | (state.actors[kPlayerActor].xLow << 8) | (uint32(state.actors[kPlayerActor].xHigh) << 16);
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

void ResidentVideo::paintRoomFloor(byte ink) {
	memset(cellColors + kFloorStart, ink, kFloorCells);
}

void ResidentVideo::highlightCell(uint cell) {
	assert(cell < sizeof(cellColors));
	cellColors[cell] = kHighlightInk;
}

bool ResidentVideo::highlightRow(uint colors, uint width) {
	if (colors < kColorBase || colors + width > kColorBase + sizeof(cellColors))
		return false;
	memset(cellColors + (colors - kColorBase), kHighlightInk, width);
	return true;
}

bool ResidentVideo::drawDoorRow(uint dest, uint colors, const byte *tiles) {
	if (dest < kScreenBase || dest + kDoorWidth > kScreenBase + sizeof(screen) ||
		colors < kColorBase || colors + kDoorWidth > kColorBase + sizeof(cellColors))
		return false;
	for (int col = kDoorWidth - 1; col >= 0; --col) {
		screen[dest - kScreenBase + col] = *tiles++;
		cellColors[colors - kColorBase + col] = kHighlightInk;
	}
	return true;
}

bool ResidentVideo::drawElephantRow(uint dest, const byte *tiles) {
	if (dest < kScreenBase || dest + kElephantWidth > kScreenBase + sizeof(screen))
		return false;
	memcpy(screen + (dest - kScreenBase), tiles, kElephantWidth);
	return true;
}

byte ResidentVideo::playfieldInset() const {
	return sceneState.workRam[kFineScroll] & 7;
}

byte ResidentVideo::playfieldInk() const {
	if (!sceneState.image().appleRules && (sceneState.workRam[SceneState::kVisibleModes] & 0x80))
		return 0;
	return sceneState.workRam[kFieldInk] & 15;
}

void ResidentVideo::clearWheelColors() {
	if (!sceneState.player().requestedScene) {
		if (sceneState.workRam[SceneState::kActorWidthMode] & 0x80)
			return;
		if (!residentByte(kMessageCard) &&
			(sceneState.player().currentScene == kWallOfHands || (residentByte(kWheelMode) & 0x80)))
			return;
	}
	memset(cellColors + kWheelRows, 0, 3 * kScreenColumns);
	residentByte(kSelectedWordSize) = residentByte(kSelectedList) = 0;
	residentByte(kPreviousList) = 0xff;
}

bool ResidentVideo::beginTileRedraw(bool &needsClear, const Common::Functor1<byte, void> *hook) {
	auto &ram = sceneState.workRam;
	const bool narrow = ram[SceneState::kActorWidthMode] & 0x80;
	clearWheelColors();
	residentByte(kSceneDrawing) = 0xff;
	sceneState.captureEntryTiles();
	needsClear = false;
	if (!placeSceneActors(hook))
		return false;
	ram[SceneState::kActorModes] = 1;
	ram[SceneState::kSceneIrqMode] = 0xff;
	const uint16 local = uint16(playerX(sceneState.player()) >> 8) - READ_LE_UINT16(ram + SceneState::kViewOrigin + 1);
	if (!(ram[SceneState::kPlayfieldHidden] & 0x80) && !narrow && !((local >> 8) & ram[SceneState::kWorldMask]) &&
		byte(local) >= 64 && byte(local) < 192 && sceneState.player().actors[kPlayerActor].depthHigh == ram[kViewY + 2]) {
		residentByte(kSceneDrawing) = ram[SceneState::kActorWidthMode];
		return true;
	}
	if (narrow) {
		if (residentByte(SceneState::kEntryTiles) != kNoEntryTile)
			ram[SceneState::kCameraSectorX] = ram[SceneState::kCameraSectorY] = 0xff;
		ram[SceneState::kPlayfieldHidden] = 0;
		resetCamera();
		return true;
	}
	memset(ram + kMarkerX, 0, 3);
	ram[kMarkerMsb] = 0;
	memset(ram + kActorPixels, kHiddenPixel, 8);
	memset(ram + kItemPixels, kHiddenPixel, 2);
	ram[kHighPixels] = 0xff;
	needsClear = true;
	return true;
}

void ResidentVideo::clearPlayfieldRows() {
	memset(screen + kFieldStart, 0, 18 * kScreenColumns);
}

void ResidentVideo::clearTileField() {
	clearPlayfieldRows();
	sceneState.workRam[SceneState::kPlayfieldHidden] = 0;
	resetCamera();
}

void ResidentVideo::submitTileRedraw() {
	auto &ram = sceneState.workRam;
	++ram[SceneState::kSpriteRequest];
	ram[SceneState::kSceneIrqMode] = ram[SceneState::kPlayfieldHidden] = 0;
	drawSceneTiles();
	if (sceneState.image().appleRules && (ram[SceneState::kSceneSetup] & 0x80))
		updateMapStrip();
}

void ResidentVideo::restoreWheelColors() {
	if (sceneState.player().currentScene >= kLabyrinthScene || !(residentByte(kWheelMode) & 0x80)) {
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
	auto &ram = sceneState.workRam;
	if (ram[SceneState::kActorWidthMode] & 0x80)
		positionActors(false);
	restoreWheelColors();
	residentByte(kSceneDrawing) = 0xff;
	ram[kRedrawStrip] = ram[SceneState::kSceneSetup] = ram[SceneState::kSceneSetup + 1] = 0xff;
	sceneState.player().requestedScene = 0xff;
}

void ResidentVideo::resetCamera() {
	GameState &player = sceneState.player();
	auto &ram = sceneState.workRam;
	uint32 x = playerX(player) - SceneState::kWorldCenter;
	uint32 y = uint32(player.actors[kPlayerActor].depthHigh) << 16;
	if (sceneState.image().appleRules && !(ram[SceneState::kActorWidthMode] & 0x80)) {
		x &= ~uint32((kApplePanStep << 8) - 1);
		y = 0;
	}
	if (ram[SceneState::kActorWidthMode] & 0x80) {
		byte &sectorX = ram[SceneState::kCameraSectorX];
		byte &sectorY = ram[SceneState::kCameraSectorY];
		if (sectorX >= 3) {
			sectorX = 1;
			if (sceneState.sceneMap[kNarrowActors] != 2) {
				const byte pos = player.actors[kPlayerActor].xLow;
				sectorX = pos < residentByte(kMinSectorX + 1) ? 0 : (pos >= residentByte(kMaxSectorX + 1) ? 2 : 1);
			}
		}
		if (sectorY >= 3) {
			sectorY = 0;
			if (!(ram[SceneState::kDepthBands] & 0x80)) {
				const byte depth = player.actors[kPlayerActor].depth;
				sectorY = depth < residentByte(kMinSectorY + 1) ? 0 : (depth >= residentByte(kMaxSectorY + 1) ? 2 : 1);
			}
		}
		x = uint32(int32(int8(residentByte(kSectorViewX + sectorX))) * 256);
		y = uint32(residentByte(kSectorViewY + sectorY)) << 8;
	}
	if (!(ram[SceneState::kCameraFollow] & 0x80))
		x = 4 << 8;
	WRITE_LE_UINT24(ram + SceneState::kViewOrigin, x);
	WRITE_LE_UINT24(ram + kViewY, y);
	const uint32 scroll = x + ((sceneState.image().fullTileColors ? kAppleOriginBias : kOriginBias) << 8);
	ram[kScrollFraction] = scroll >> 2;
	ram[kTileX] = (scroll >> 10) & 15;
	ram[kBlockX] = scroll >> 14;
	ram[kFineScroll] = (ram[kScrollFraction] >> 5) ^ kScrollMask;
	ram[kRiseFraction] = y >> 3;
	ram[kTileY] = (y >> 11) & 15;
	ram[kBlockY] = y >> 15;
	ram[kPanX] = ram[kPanY] = ram[kPanLimit] = 0;
}

void ResidentVideo::moveCameraAxis(bool vertical) {
	auto &ram = sceneState.workRam;
	const uint base = vertical ? kRiseFraction : kScrollFraction;
	const int step = int8(ram[vertical ? kPanY : kPanX]);
	const byte old = ram[base + 1];
	const uint sum = ram[base] + byte(step * 2);
	const uint tile = (step < 0 ? 255 : 0) + residentByte(kSignedColumn + old) + (sum >> 8);
	ram[base] = sum;
	ram[base + 1] = tile & 15;
	byte block = ram[base + 2] + (step < 0 ? 255 : 0) + (tile >> 8);
	if (!vertical)
		block &= ram[SceneState::kMapColumnMask];
	ram[base + 2] = block;
	const bool crossed = old != ram[base + 1];
	const uint32 cell = (uint32(block) << 4) + ram[base + 1];
	if (!vertical) {
		ram[kFineScroll] = (byte(sum) >> 5) ^ kScrollMask;
		WRITE_LE_UINT24(ram + SceneState::kViewOrigin,
				((cell << 8) + byte(sum)) * 4 - ((sceneState.image().fullTileColors ? kAppleOriginBias : kOriginBias) << 8));
	} else if (crossed) {
		WRITE_LE_UINT24(ram + kViewY, cell << 11);
	}
	if (crossed)
		ram[vertical ? kShiftY : kShiftX] += step < 0 ? 1 : -1;
}

void ResidentVideo::scrollCamera() {
	auto &ram = sceneState.workRam;
	const uint speed = ram[SceneState::kActorSpeed] | (ram[SceneState::kActorSpeed + 4] << 8) |
					   (uint32(ram[SceneState::kActorSpeed + 8]) << 16);
	uint16 lead = speed >> 2;
	const byte rear = ram[kActiveOrder + 2];
	if (!(ram[SceneState::kVisibleModes + 2] & 0x80) && !ram[byte(kGroupHighX + rear)] && ram[byte(kGroupX + rear)] < kLeadLimit) {
		uint other = ram[byte(kGroupX + rear)];
		const byte middle = ram[kActiveOrder + 1];
		if (!(ram[SceneState::kVisibleModes + 1] & 0x80)) {
			residentByte(kOtherLead) = other;
			if (!ram[byte(kGroupHighX + middle)] && ram[byte(kGroupX + middle)] < kLeadLimit)
				other = (other + ram[byte(kGroupX + middle)]) / 2;
			else
				other = ram[byte(kGroupHighX + middle)] ? ram[byte(kGroupHighX + middle)] : ram[byte(kGroupX + middle)];
		}
		const int delta = int(other / 2) - kLeadCenter;
		const uint sum = lead + uint16(delta);
		lead = uint16(sum >> 1);
	}
	const uint16 aim = (playerX(sceneState.player()) >> 8) + lead - READ_LE_UINT16(ram + SceneState::kViewOrigin + 1);
	const byte high = (aim >> 8) & ram[SceneState::kWorldMask];
	byte look;
	if (high) {
		look = (high ^ ram[SceneState::kWorldMask]) < high ? kPanLeftEdge : kPanRightEdge;
	} else {
		look = CLIP<int>(byte(aim), kPanLeftEdge, kPanRightEdge);
		if (!(residentByte(kPanLatch) & 0x80)) {
			if (look >= kLookLeft && look < kLookRight)
				look = kPanCenter;
			else
				--residentByte(kPanLatch);
		}
	}
	ram[kLookAhead] = look;
	ram[kLookAhead + 1] = high;
	byte pan = ram[kPanX] ^ kPanCenter;
	if (pan > look)
		pan -= pan - look >= kFastPanGap ? 2 : 1;
	else if (pan < look)
		pan += look - pan > kFastPanGap ? 2 : 1;
	if (pan >= kPanRestLeft && pan < kPanRestRight)
		residentByte(kPanLatch) = 0;
	ram[kPanX] = pan ^ kPanCenter;
	const int step = int8(ram[kPanX]);
	if (step && !residentByte(kHoldCamera) && ram[kPanLimit] != byte(step > 0 ? -1 : 1)) {
		const byte old = ram[kTileX];
		moveCameraAxis(false);
		if (old != ram[kTileX])
			return;
	}
	if (ram[kPanY])
		moveCameraAxis(true);
}

void ResidentVideo::advanceAppleView() {
	auto &ram = sceneState.workRam;
	const bool field = !(ram[SceneState::kSceneIrqMode] & 0x80);
	if (!field && (ram[SceneState::kSceneSetup] & 0x80))
		return;
	if (ram[SceneState::kActorWidthMode] & 0x80) {
		if (field) {
			advanceCamera();
			updateMapStrip();
		} else {
			positionActors();
		}
		return;
	}
	auto &actors = sceneState.player().actors;
	if (field && (ram[SceneState::kCameraFollow] & ram[SceneState::kSceneSetup] & 0x80)) {
		byte *origin = ram + SceneState::kViewOrigin + 1;
		const uint16 view = READ_LE_UINT16(origin);
		const uint16 delta = (actors[kPlayerActor].x() & ~(kApplePanStep - 1)) - view;
		const byte mask = ram[SceneState::kWorldMask];
		const byte high = (delta >> 8) & mask;
		const byte low = byte(delta);
		if (high || low < kAppleViewLeft || low >= kAppleViewRight) {
			const bool west = high ? (high ^ mask) < high : low < kAppleViewLeft;
			if (ram[kPanLimit] != (west ? 0xff : 1)) {
				const uint16 next = (view + (west ? -kApplePanStep : kApplePanStep)) & ((mask << 8) | 0xff);
				WRITE_LE_UINT16(origin, next);
				const uint scroll = next + kAppleOriginBias;
				ram[kScrollFraction] = scroll << 6;
				ram[kTileX] = (scroll >> 2) & 15;
				ram[kBlockX] = scroll >> 6;
				for (uint row = 0; row < kFieldRows; ++row) {
					byte *cells = screen + kFieldStart + row * kScreenColumns;
					memmove(cells + (west ? 2 : 0), cells + (west ? 0 : 2), kScreenColumns - 2);
				}
				const byte edge = west ? 0 : kScreenColumns - 2;
				drawTileColumn(edge);
				drawTileColumn(edge + 1);
				const byte afterPair = (ram[kTileColumn] + 1) & 15;
				const bool wall = sceneState.sceneMap[kTerrainTypes + ram[kMapIndex]] == kWallTerrain;
				ram[kPanLimit] = wall && afterPair == (west ? kAppleWestWall : kAppleEastWall) ? (west ? 0xff : 1) : 0;
			}
		}
	}
	for (byte actor = 0; actor < 3; ++actor) {
		const byte mode = ram[SceneState::kVisibleModes + actor];
		if (!mode || (mode & 0x80))
			continue;
		const byte *speed = ram + SceneState::kActorSpeed + actor;
		const uint16 x = actors[actor].x() + speed[4] + (speed[8] << 8);
		actors[actor].xLow = byte(x);
		actors[actor].xHigh = x >> 8;
	}
	positionActors();
	if (field)
		updateMapStrip();
}

void ResidentVideo::advanceCamera() {
	auto &ram = sceneState.workRam;
	if (ram[SceneState::kActorWidthMode] & 0x80) {
		if (sceneState.sceneMap[kNarrowActors] != 2 && (sceneState.player().requestedScene & ram[SceneState::kQueuedScene] & 0x80)) {
			auto changeSector = [&](uint axis, byte pos, uint lower, uint upper) {
				byte &sector = ram[axis];
				while (pos < residentByte(lower + sector) || pos > residentByte(upper + sector)) {
					sector += pos < residentByte(lower + sector) ? -1 : 1;
					if (sceneState.image().appleRules)
						sceneState.player().requestedScene = 0;
					else
						ram[SceneState::kQueuedScene] = 0;
				}
			};
			changeSector(SceneState::kCameraSectorX, ram[kProjectedX], kMinSectorX, kMaxSectorX);
			if (!(ram[SceneState::kDepthBands] & 0x80))
				changeSector(SceneState::kCameraSectorY, sceneState.player().actors[kPlayerActor].depth, kMinSectorY, kMaxSectorY);
		}
	} else if (ram[SceneState::kCameraFollow] & 0x80) {
		scrollCamera();
	}
	positionActors();
}

void ResidentVideo::drawTileRow(byte row) {
	auto &ram = sceneState.workRam;
	if (row >= kFieldRows)
		return;
	const uint dest = residentByte(kRowLow + row) | (residentByte(kRowHigh + row) << 8);
	WRITE_LE_UINT16(&residentByte(kRowAddress), dest);
	const byte tileRow = row + ram[kTileY];
	const uint blockRow = ram[kBlockY] + (tileRow >= 16);
	const byte mapRow = rotateMapRow(byte(blockRow), sceneState.sceneMap[kMapShift], blockRow > 255) & ram[SceneState::kMapRowMask];
	byte index = (ram[kBlockX] & ram[SceneState::kMapColumnMask]) | mapRow;
	ram[kMapIndex] = mapRow;
	ram[kTileSource] = residentByte(kTileOffsets + (tileRow & 15));
	ram[kTileSource + 1] = residentByte(kBlockPages + (sceneState.sceneMap[index] & 15));
	for (uint i = 0; i < 3; ++i)
		ram[kNextBlocks + i] = index + i + 1;
	byte column = ram[kTileX];
	for (uint cell = 0; cell < kScreenColumns; ++cell) {
		const uint address = READ_LE_UINT16(ram + kTileSource) + column;
		screen[dest - kScreenBase + cell] = sceneState.blockData[address - kBlockBase];
		if (++column >= 16) {
			index = (ram[kNextBlocks] & ram[SceneState::kMapColumnMask]) | mapRow;
			ram[kTileSource + 1] = residentByte(kBlockPages + (sceneState.sceneMap[index] & 15));
			ram[kNextBlocks] = ram[kNextBlocks + 1];
			ram[kNextBlocks + 1] = ram[kNextBlocks + 2];
			column = 0;
		}
	}
}

void ResidentVideo::drawTileColumn(byte column) {
	auto &ram = sceneState.workRam;
	ram[kDrawColumn] = column;
	const byte tile = column + ram[kTileX];
	const uint block = (tile >> 4) + ram[kBlockX];
	const byte mapX = block & ram[SceneState::kMapColumnMask];
	const byte mapY = rotateMapRow(ram[kBlockY], sceneState.sceneMap[kMapShift], block > 255) & ram[SceneState::kMapRowMask];
	const byte top = mapY | mapX;
	const byte next = ((top + ram[SceneState::kMapColumnMask] + 1) & ram[SceneState::kMapRowMask]) | mapX;
	ram[kTileColumn] = tile & 15;
	ram[kMapIndex] = sceneState.sceneMap[top] & 15;
	ram[kNextBlocks] = residentByte(kBlockPages + (sceneState.sceneMap[next] & 15));
	ram[kTileSource + 1] = residentByte(kBlockPages + ram[kMapIndex]);
	ram[kTileSource] = residentByte(kTileOffsets + ram[kTileY]);
	for (int row = kFieldRows - 1; row >= 0; --row) {
		const uint address = READ_LE_UINT16(ram + kTileSource) + ram[kTileColumn];
		screen[kFieldStart + row * kScreenColumns + column] = sceneState.blockData[address - kBlockBase];
		if (row) {
			if (ram[kTileSource] < 16)
				ram[kTileSource + 1] = ram[kNextBlocks];
			ram[kTileSource] -= 16;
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
	auto &ram = sceneState.workRam;
	if (!(ram[SceneState::kActorWidthMode] & ram[SceneState::kDepthBands] & 0x80)) {
		memcpy(&residentByte(kSceneInks), &sceneState.sceneMap[kBandColors], 4);
		paintColorBands();
		return;
	}
	byte &page = residentByte(kPageChoice);
	page = ram[SceneState::kCameraSectorX];
	residentByte(kPageRow) = ram[SceneState::kCameraSectorY];
	residentByte(kColorRow) = 0;
	if (ram[SceneState::kCameraSectorY] >= 2)
		page = residentByte(kColorPair + page);
	for (uint half = 0; half < 2; ++half) {
		if (half && (residentByte(kPageRow) & 1))
			page = residentByte(kColorPair + page);
		const uint firstCell = sceneState.image().appleRules ? kFieldStart : kFieldStart - 1;
		const uint lower = firstCell + 320 * half;
		const uint upper = lower + 160;
		WRITE_LE_UINT16(&residentByte(kColorStoreLow), kColorRam + lower);
		WRITE_LE_UINT16(&residentByte(kColorStoreHigh), kColorRam + upper);
		byte &cell = residentByte(kColorCell);
		cell = 0;
		do {
			uint16 source = (residentByte(kColorBaseLow + page) | (residentByte(kColorBaseHigh + page) << 8)) +
							residentByte(kRowOffsets + residentByte(kColorRow)++);
			auto drawSpan = [&](byte first, byte end) {
				WRITE_LE_UINT16(ram + kColorSource, source);
				residentByte(kSpanFirst) = first;
				residentByte(kSpanLast) = end;
				do {
					const byte inks = sceneState.blockData[source + first - kBlockBase];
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

bool ResidentVideo::loadAppleBackdrop(const Bytes &overlay, uint src) {
	uint dest = 0;
	while (src < overlay.size()) {
		const byte count = overlay[src++];
		if (!count)
			return dest == ARRAYSIZE(appleCells);
		if (src >= overlay.size() || dest + count > ARRAYSIZE(appleCells))
			return false;
		const byte glyph = overlay[src++];
		for (uint i = 0; i < count; ++i)
			appleCells[dest++] = {byte(glyph ? glyph : ' '), kAppleStone, 0, true};
	}
	return false;
}

void ResidentVideo::drawAppleBlock(uint col, uint row, uint width, uint height, byte ink, byte paper, const byte *tiles) {
	if (row < kAppleTopRow || row + height > kAppleTopRow + kAppleRows || col + width > kScreenColumns)
		return;
	for (uint y = 0; y < height; ++y) {
		AppleCell *dest = appleCells + (row - kAppleTopRow + y) * kScreenColumns + col;
		for (uint x = 0; x < width; ++x)
			dest[x] = {byte(tiles ? *tiles++ : 0), ink, paper, true};
	}
}

void ResidentVideo::drawAppleElephant(const byte *tiles) {
	drawAppleBlock(8, 7, kElephantWidth, 9, kAppleStone, 0, tiles);
}

void ResidentVideo::drawSceneTiles() {
	if (sceneState.image().appleRules && !(sceneState.workRam[SceneState::kSceneSetup] & 0x80))
		return;
	memset(appleCells, 0, sizeof(appleCells));
	textColors[0] = sceneState.sceneMap[kMulticolorOne] & 15;
	textColors[1] = sceneState.sceneMap[kMulticolorTwo] & 15;
	sceneState.workRam[kFieldInk] = sceneState.sceneMap[kMapBackground];
	paintSceneColors();
	residentByte(kHoldCamera) = 1;
	for (int row = kFieldRows - 1; row >= 0; --row) {
		residentByte(kDrawingRow) = row;
		drawTileRow(row);
	}
	residentByte(kHoldCamera) = 0;
}

void ResidentVideo::refreshPlayfield() {
	auto &ram = sceneState.workRam;
	byte &horizontal = ram[kShiftX];
	byte &vertical = ram[kShiftY];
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
		const bool wall = sceneState.sceneMap[kTerrainTypes + ram[kMapIndex]] == kWallTerrain;
		const byte wallTile = shiftLeft ? kRightWallTile : kLeftWallTile;
		ram[kPanLimit] = wall && ram[kTileColumn] == wallTile ? (shiftLeft ? 0xff : 1) : 0;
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
		if (!skipFirst && sceneState.sceneMap[kTerrainTypes + (sceneState.sceneMap[column] & 15)] == kWallTerrain)
			return true;
		skipFirst = false;
		column += step;
		residentByte(kWallDistance) = --count;
	} while (count);
	return false;
}

void ResidentVideo::placeStripActor(byte actor) {
	auto &ram = sceneState.workRam;
	residentByte(kMarkerActor) = actor;
	byte &low = ram[kMarkerLow + actor];
	byte &high = ram[kMarkerHigh + actor];
	if (!(ram[SceneState::kActorModes + actor] & 0x80)) {
		const uint32 x = sceneState.player().actors[actor].xFraction | (sceneState.player().actors[actor].xLow << 8) |
						 (uint32(sceneState.player().actors[actor].xHigh) << 16);
		const uint32 origin = READ_LE_UINT24(ram + SceneState::kViewOrigin);
		const uint16 local = sceneState.image().appleRules ?
			(x >> 8) - (((origin >> 8) + kAppleOriginBias) & ~63U) + 512 :
			((x - origin) >> 8) + kMarkerOrigin;
		const uint16 marker = (local & ((ram[SceneState::kWorldMask] << 8) | 255)) >> 2;
		low = marker;
		high = marker >> 8;
		if (high < 2) {
			if (!actor)
				return;
			residentByte(kWallDistance) = byte(x >> 8) << 2;
			const byte player = residentByte(kPlayerColumn);
			const byte forward = ((x >> 14) - player) & ram[SceneState::kMapColumnMask];
			if (!forward)
				return;
			const byte backward = (forward ^ ram[SceneState::kMapColumnMask]) + 1;
			const bool right = backward >= forward;
			residentByte(kWallDistance) = right ? forward : backward;
			const bool secondHalf = residentByte(kPlayerHalf) & 0x80;
			if (!stripWallBetween(player, residentByte(kWallDistance), right ? 1 : -1, right == secondHalf))
				return;
		}
	}
	low = high = sceneState.image().appleRules ? 0xff : 0;
}

void ResidentVideo::tickStripColors() {
	auto &ram = sceneState.workRam;
	if (ram[SceneState::kRoomStrip] & 0x80) {
		if (!(ram[kRedrawStrip] & 0x80)) {
			memset(ram + kMarkerX, 0, 4);
			memset(ram + kMarkerLow, 0, 4);
			memset(ram + kMarkerHigh, 0, 4);
			ram[kMarkerMsb] = 0;
			ram[kRedrawStrip] = 0xff;
		}
	} else {
		byte &timer = residentByte(kBlinkTimer);
		if (--timer & 0x80)
			timer = 29;
		ram[kMarkerInk + 1] = 1;
		ram[kMarkerInk] = timer >= 10;
	}
}

void ResidentVideo::placeStripMarkers() {
	auto &ram = sceneState.workRam;
	const uint32 x = playerX(sceneState.player());
	residentByte(kPlayerHalf) = byte(x >> 8) << 2;
	residentByte(kPlayerColumn) = (x >> 14) & ram[SceneState::kMapColumnMask];
	placeStripActor(0);
	placeStripActor(2);
	if (!(ram[SceneState::kRoomStrip] & 0x80)) {
		ram[kMarkerX + 1] = ram[kMarkerLow + 2];
		ram[kMarkerX] = ram[kMarkerLow];
		ram[kMarkerMsb] = ((ram[kMarkerHigh + 2] & 1) << 1) | (ram[kMarkerHigh] & 1);
	}
}

void ResidentVideo::updateMapStrip() {
	auto &ram = sceneState.workRam;
	placeStripMarkers();
	const bool apple = sceneState.image().appleRules;
	if ((ram[kStripHidden] | ram[SceneState::kRoomStrip]) & 0x80) {
		if (apple)
			appleStrip.visible = false;
		else
			memset(screen + kStripStart, 0, kScreenColumns);
		ram[kRedrawStrip] = 0xff;
		return;
	}
	bool changed = ram[kTileX] != residentByte(kPrevTileX);
	if (apple) {
		changed = !appleStrip.visible;
		for (uint i = 0; i < ARRAYSIZE(appleStrip.markers); ++i) {
			const byte actor = i * 2;
			if ((ram[kMarkerLow + actor] >> 1) != byte(appleStrip.markers[i]) >> 1)
				changed = true;
		}
	}
	if (!(ram[kRedrawStrip] & 0x80) && !changed &&
		ram[kBlockX] == residentByte(kPrevBlockX) && ram[kBlockY] == residentByte(kPrevBlockY))
		return;
	if (apple) {
		appleStrip.visible = true;
		for (uint i = 0; i < ARRAYSIZE(appleStrip.markers); ++i) {
			const byte actor = i * 2;
			appleStrip.markers[i] = ram[kMarkerLow + actor] | (ram[kMarkerHigh + actor] << 8);
		}
	}
	residentByte(kPrevBlockY) = ram[kBlockY];
	residentByte(kPrevBlockX) = ram[kBlockX];
	residentByte(kPrevTileX) = ram[kTileX];
	ram[kMapFineScroll] = ~ram[kTileX] & kScrollMask;
	ram[kRedrawStrip] = 0;
	drawMapStrip();
}

void ResidentVideo::drawMapStrip() {
	auto &ram = sceneState.workRam;
	const bool apple = sceneState.image().appleRules;
	byte *cells = apple ? appleStrip.glyphs : screen;
	residentByte(kRightStart) = !apple && !(ram[kTileX] & 8);
	residentByte(kLeftStart) = 19 + residentByte(kRightStart);
	const byte row = rotateMapRow(ram[kBlockY], sceneState.sceneMap[kMapShift], false) & ram[SceneState::kMapRowMask];
	ram[kMapIndex] = row;
	for (uint pass = 0; pass < 2; ++pass) {
		byte col = ram[kBlockX] + 1;
		byte out = residentByte(pass ? kLeftStart : kRightStart);
		byte &blank = residentByte(kStripBlank);
		blank = out;
		do {
			residentByte(kStripCell) = out;
			col = (col & ram[SceneState::kMapColumnMask]) | row;
			const byte tile = sceneState.sceneMap[col];
			if (tile & 0x80)
				blank = tile;
			const uint dest = (pass ? kLeftStripBase : kRightStripBase) + out - (apple ? kStripStart : 0);
			if (++blank & 0x80) {
				cells[dest] = cells[dest + 1] = apple ? ' ' : 0;
			} else {
				byte terrain = sceneState.sceneMap[kTerrainTypes + (tile & 15)];
				if (terrain & 0x80)
					terrain = 9;
				if (terrain == kWallTerrain) {
					blank = kWallBlank;
					if (pass)
						terrain = 12;
				}
				const uint glyph = kStripGlyph + byte(terrain << 1);
				cells[dest] = glyph;
				cells[dest + 1] = glyph + 1 + (apple ? 0 : glyph >> 8);
			}
			col += pass ? -1 : 1;
			out += pass ? -2 : 2;
		} while (pass ? !(out & 0x80) : out < 21);
	}
}

} // namespace Labyrinth
