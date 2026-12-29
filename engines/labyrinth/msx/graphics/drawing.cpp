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

#include "common/util.h"
#include "labyrinth/msx/graphics/pages.h"

namespace Labyrinth {

namespace MSX2 {

enum {
	kTileSize = 8,
	kTileColumns = kScreenWidth / kTileSize,
	kTileRows = 256,
	kSourcePageBit = 0x80,
	kBandMask = 0x60,
	kTileModeMask = 15,
	kLowerStrip = 192,
	kUpperStrip = 200,
	kStripDest = 176,
	kVramSize = kPageSize * kPageCount,
	kPatternStart = 0x7800,
	kColorStart = 0x7400,
	kPatternLength = 0x1a40,
	kColorLength = 0x23e0
};

static byte readPixel(const byte *row, uint x) {
	return x & 1 ? row[x / 2] & 15 : row[x / 2] >> 4;
}

static void writePixel(byte *row, uint x, byte value) {
	byte &pair = row[x / 2];
	if (x & 1)
		pair = (pair & 0xf0) | value;
	else
		pair = (pair & 15) | (value << 4);
}

void Pages::copyArea(const AreaCopy &area) {
	const uint sx = area.sourceX;
	const uint dx = area.destX;
	const uint limit = kScreenWidth - MAX(sx, dx);
	const uint width = area.width ? MIN<uint>(area.width, limit) : limit;
	assert(area.from < kPageCount && area.to < kPageCount);
	assert(area.height);
	assert(area.mode != kPackedCopy || !((sx | dx | width) & 1));
	for (uint row = 0; row < area.height; ++row) {
		const uint sy = area.from * kPageRows + area.sourceY + row;
		const uint dy = area.to * kPageRows + area.destY + row;
		const byte *src = _pixels.data() + sy * kRowBytes % kVramSize;
		byte *dest = _pixels.data() + dy * kRowBytes % kVramSize;
		if (area.mode == kPackedCopy) {
			for (uint i = 0; i < width / 2; ++i)
				dest[dx / 2 + i] = src[sx / 2 + i];
		} else {
			for (uint i = 0; i < width; ++i) {
				const byte value = readPixel(src, sx + i);
				if (value || area.mode != kTransparentCopy)
					writePixel(dest, dx + i, value);
			}
		}
	}
}

void Pages::copyTitleRows(byte y) {
	copyArea({_display, byte(_display ^ 1), 0, byte(y + 1), 0, y, kScreenWidth, 2, kPackedCopy});
}

bool Pages::drawTileColumns(Bytes tiles, byte firstRow, byte count, byte flags) {
	const uint rows = count ? uint(count) : uint(kTileRows);
	if (tiles.size() < rows * kTileColumns)
		return false;
	const byte mode = flags & kTileModeMask;
	if (mode && mode != kTransparentCopy)
		return false;
	const byte band = (flags & kBandMask) << 1;
	const byte source = kPatternPage + !!(flags & kSourcePageBit);
	const byte top = (firstRow << 3) | (firstRow >> 5);
	uint index = 0;
	for (uint column = 0; column < kTileColumns; ++column) {
		for (uint row = 0; row < rows; ++row) {
			const byte tile = tiles[index++];
			const byte sx = tile % kTileColumns * kTileSize;
			const byte sy = band + tile / kTileColumns * kTileSize;
			const byte dx = column * kTileSize;
			const byte dy = top + row * kTileSize;
			copyArea({source, byte(_display ^ 1), sx, sy, dx, dy, kTileSize, kTileSize,
					  mode ? kTransparentCopy : kPackedCopy});
		}
	}
	flip();
	return true;
}

void Pages::copyRectAndFlip(byte sx, byte sy, byte dx, byte dy, byte width, byte height) {
	copyArea({kPatternPage, byte(_display ^ 1), sx, sy, dx, dy, width, height, kPackedCopy});
	flip();
}

void Pages::fillBackRect(byte x, byte y, byte width, byte height, byte pair) {
	const uint limit = kScreenWidth - x;
	const uint span = width ? MIN<uint>(width, limit) : limit;
	assert(!((span | x) & 1) && height);
	for (uint row = 0; row < height; ++row) {
		const uint offset = (_display ^ 1) * kPageSize + (y + row) * kRowBytes + x / 2;
		memset(_pixels.data() + offset % kVramSize, pair, span / 2);
	}
}

void Pages::copyStripTile(byte sx, byte dx, byte &sourceY) {
	const byte sy = sourceY == kUpperStrip ? kUpperStrip : kLowerStrip;
	for (byte dest = 0; dest < 2; ++dest)
		copyArea({kPatternPage, dest, sx, sy, dx, kStripDest, kTileSize, kTileSize, kTransparentCopy});
	sourceY = 0;
}

void Pages::writeRange(uint16 dest, Bytes data) {
	assert(data.size() <= kVramSize);
	const uint start = (_active * kPageSize + dest) % kVramSize;
	const uint length = MIN<uint>(kVramSize - start, data.size());
	if (length)
		memcpy(_pixels.data() + start, data.data(), length);
	if (length < data.size())
		memcpy(_pixels.data(), data.data() + length, data.size() - length);
}

bool Pages::unpackRuns(Bytes assets) {
	enum { kRepeat = 0x11 };
	byte *output = active();
	uint pos = 0;
	for (uint i = 0; i < assets.size();) {
		const byte color = assets[i++];
		if (!color)
			return true;
		uint count = 1;
		if (color == kRepeat) {
			if (i + 2 > assets.size())
				return false;
			count = assets.getUint16LEAt(i);
			i += 2;
		}
		if (!count || count > kPageSize - pos)
			return false;
		memset(output + pos, color, count);
		pos += count;
	}
	return false;
}

bool Pages::unpackTiles(Bytes source, uint start, uint minimum) {
	if (start >= kPageSize || minimum > kPageSize - start)
		return false;
	uint dest = start;
	uint pos = 0;
	while (pos < source.size()) {
		const byte color = source[pos++];
		uint count = 1;
		if ((color >> 4) == (color & 15)) {
			if (pos == source.size())
				return false;
			count = source[pos++];
		}
		if (!count || count > kPageSize - dest)
			return false;
		memset(active() + dest, color, count);
		dest += count;
		if (minimum) {
			if (dest - start >= minimum)
				return true;
		} else if (pos + 3 <= source.size() && !source[pos] && !source[pos + 1] && !source[pos + 2]) {
			return true;
		}
	}
	return false;
}

void Pages::uploadPatterns(Bytes banks) {
	writeRange(kPatternStart, banks.subspan(0, kPatternLength));
}

void Pages::uploadColors(Bytes banks) {
	writeRange(kColorStart, banks.subspan(kPatternLength, kColorLength));
}

void Pages::clearRoom(byte background) {
	for (byte index = 0; index < 2; ++index) {
		memset(page(index), background, kVisibleSize);
		page(index)[kAttributeBase] = kSpriteEnd;
	}
	selectPages(1, 0);
}

} // namespace MSX2

} // namespace Labyrinth
