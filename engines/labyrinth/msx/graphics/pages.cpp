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

#include "labyrinth/msx/graphics/pages.h"
#include "labyrinth/msx/graphics/sprites.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kSpriteLimit = 8,
	kEarlyClock = 0x80,
	kCombine = 0x40,
	kEarlyShift = 32,
	kColorMask = 15,
	kColorMax = 7,
	kComponentMax = 255,
	kPatternGroup = 4
};

byte expandChannel(byte value) {
	return (value * kComponentMax + kColorMax / 2) / kColorMax;
}

void overlaySprites(const byte *page, uint y, byte *line) {
	byte owner[kScreenWidth] = {};
	uint count = 0;
	byte group = 0;
	for (uint slot = 0; slot < Sprites::kSlots && count < kSpriteLimit; ++slot) {
		const byte *part = page + kAttributeBase + slot * sizeof(SpritePart);
		if (part[0] == kSpriteEnd)
			break;
		const byte row = y - part[0] - 1;
		if (row >= kColorBytes)
			continue;
		++count;
		const byte flags = page[kColorBase + slot * kColorBytes + row];
		if (!(flags & kCombine))
			group = count;
		const byte ink = flags & kColorMask;
		if (!group || !ink)
			continue;
		const int left = int(part[1]) - ((flags & kEarlyClock) ? kEarlyShift : 0);
		const byte *pattern = page + kPatternBase + (part[2] / kPatternGroup) * kPatternBytes + row;
		const uint16 bits = (uint16(pattern[0]) << 8) | pattern[kColorBytes];
		for (int dx = 0; dx < 16; ++dx) {
			const int x = left + dx;
			if (x < 0 || x >= kScreenWidth || !(bits & (0x8000 >> dx)))
				continue;
			if (!owner[x]) {
				owner[x] = group;
				line[x] = ink;
			} else if (owner[x] == group) {
				line[x] |= ink;
			}
		}
	}
}

} // namespace

void Pages::getPalette(byte *rgb) const {
	for (uint i = 0; i < kPaletteSize; i += 2) {
		*rgb++ = expandChannel(_palette[i] >> 4);
		*rgb++ = expandChannel(_palette[i + 1]);
		*rgb++ = expandChannel(_palette[i] & kColorMax);
	}
}

void Pages::compose(byte *pixels, uint pitch) const {
	assert(pitch >= kScreenWidth);
	const byte *source = _pixels.data() + kPageSize * _display;
	for (uint y = 0; y < kVisibleRows; ++y) {
		byte *line = pixels + y * pitch;
		for (uint i = 0; i < kRowBytes; ++i) {
			const byte pair = source[y * kRowBytes + i];
			const byte left = pair >> 4;
			const byte right = pair & kColorMask;
			line[i * 2] = left ? left : _border;
			line[i * 2 + 1] = right ? right : _border;
		}
		if (_spritesVisible)
			overlaySprites(source, y, line);
	}
}

Pages::Pages() : _display(0), _active(0), _nextColor(0), _redBlue(0) {
	_pixels.resize(kPageSize * kPageCount, 0);
	clearColors();
}

byte *Pages::page(uint index) {
	assert(index < kPageCount);
	return _pixels.data() + kPageSize * index;
}

void Pages::copyRows(byte source, byte dest, bool bottom) {
	const uint start = bottom ? kWheelTop * kRowBytes : 0;
	if (source != dest)
		memcpy(page(dest) + start, page(source) + start, kVisibleSize - start);
}

void Pages::copyBottom() {
	copyRows(_display, _display ^ 1, true);
}

void Pages::copyVisible() {
	copyRows(_display, _display ^ 1, false);
}

void Pages::resetOpening(bool speech) {
	setInk(0);
	clearScreens();
	if (speech)
		_spritesVisible = true;
	setBorder(1);
}

void Pages::clearScreens() {
	memset(page(0), 0, kVisibleSize);
	memset(page(1), 0, kVisibleSize);
	flip();
}

void Pages::sendColor(byte value) {
	if (_nextColor & 1) {
		_palette[_nextColor - 1] = _redBlue;
		_palette[_nextColor] = value & 7;
	} else {
		_redBlue = value & 0x77;
	}
	_nextColor = (_nextColor + 1) % kPaletteSize;
}

void Pages::clearColors() {
	rewindColors();
	for (uint i = 0; i < kPaletteSize; ++i)
		sendColor(0);
}

} // namespace MSX2

} // namespace Labyrinth
