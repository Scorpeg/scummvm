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

#include "labyrinth/msx/rooms/hedge_map.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kPathFloor = 0xb0,
	kHedgeEdge = 0x6c,
	kLeftFoot = 0x8c,
	kLeftBorder = 0x2c,
	kGapTile = 0x4c,
	kThrough = 0xaf,
	kCutRow = 7
};

const byte kLegend[][2] = {
	{152, 72}, {56, 80}, {32, 88}, {56, 104}, {32, 112}, {24, 120},
	{48, 128}, {32, 136}, {96, 152}, {0, 160}, {200, 168}, {32, 176}
};

const byte kColumn[] = {
	0x52, 0x52, 0x32, 0x12, 0x6d, 0x72, 0x72, 0x92,
	0x92, 0x92, 0xb2, 0xb2, 0xae, 0xaf, 0xb0, 0xb1
};

} // namespace

bool HedgeMap::loadArt(Bytes assets) {
	_room.pages.selectPages(0, kPatternPage);
	if (!_room.pages.unpackTiles(assets, 0))
		return false;
	byte sourceY = 0;
	for (const auto &tile : kLegend)
		_room.pages.copyStripTile(tile[0], tile[1], sourceY);
	return true;
}

void HedgeMap::stamp(uint start, byte width, byte height, byte tile) {
	for (uint x = 0; x < width; ++x)
		for (uint y = 0; y < height; ++y)
			_tiles[start + x * kRows + y] = tile + x + y * kColumns;
}

void HedgeMap::openPassage(uint start) {
	for (uint x = 0; x < 2; ++x) {
		byte *tile = _tiles + (start | kCutRow) + x * kRows;
		memset(tile, kGapTile, 3);
		tile[3] = kThrough;
	}
}

void HedgeMap::buildBase(uint sections) {
	for (uint x = 0; x < _builtColumns; ++x)
		memcpy(_tiles + x * kRows, kColumn, sizeof(kColumn));
	for (uint side = 0; side < 2; ++side) {
		const int edge = side ? sections * kColumns - 1 : 0;
		const int stride = side ? -1 : 1;
		for (int i = 0; i < 2; ++i) {
			byte *tile = _tiles + (edge + i * stride) * kRows + 4;
			const uint height = i ? 8 : 10;
			memset(tile, kHedgeEdge, height);
			tile[height] = kLeftFoot + side;
			tile[height + 1] = kLeftFoot + side + kColumns;
		}
		byte *border = _tiles + (edge + 2 * stride) * kRows + 4;
		border[0] = 0x13;
		memset(border + 1, kLeftBorder + side, 7);
	}
}

void HedgeMap::stampOpening(uint start) {
	for (uint x = 0; x < 4; ++x) {
		byte *tile = _tiles + start + x * kRows;
		if (x == 0 || x == 3) {
			memset(tile, kHedgeEdge, 6);
			tile[6] = kLeftFoot + (x == 3);
			tile[7] = tile[6] + kColumns;
		} else {
			memset(tile, kGapTile, 5);
			tile[5] = kPathFloor;
			tile[6] = tile[7] = kThrough;
		}
	}
}

void HedgeMap::drawPages(byte section) {
	for (uint i = 0; i < 2; ++i)
		_room.pages.drawTileColumns(tiles().subspan(section * kSectionSize, kSectionSize), 4, kRows, 0);
}

void HedgeMap::drawStrip() {
	_room.pages.drawTileColumns(strip(), 21, 1, 0);
}

void HedgeMap::mark(uint16 address, byte color) {
	for (uint page = 0; page < 2; ++page)
		_room.pages.page(page)[address] = color;
	_room.pages.setActive(0);
}

void HedgeMap::shift(int delta) {
	mark(_marker, kDarkPair);
	_marker += delta;
}

uint HedgeMap::column() const {
	return _section * kSectionSize + 2 * _room.motion.x;
}

} // namespace MSX2

} // namespace Labyrinth
