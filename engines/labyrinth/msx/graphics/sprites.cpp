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

#include "labyrinth/msx/graphics/sprites.h"

namespace Labyrinth {

namespace MSX2 {

enum {
	kLayoutTable = 0xfd5,
	kFixedBase = 0x4000,
	kHiddenOffset = 0x80,
	kHiddenPart = 0xd4,
	kClearPart = 0xef,
	kPatternBlocks = 12,
	kColorBlocks = 6,
	kWidePose = 2,
	kFlippedPose = 4,
	kOffsetPose = 6
};

bool Sprites::reversed() const {
	return _pose == kFlippedPose || ((_pose == kWidePose || _pose == kOffsetPose) && _down);
}

void Sprites::resetState() {
	_layout = kCompact;
	_pose = 0;
	_down = false;
	memset(_scratch, 0, sizeof(_scratch));
	memset(_parts, 0, sizeof(_parts));
}

void Sprites::reset() {
	memset(_pages.active() + kPatternBase, 0, kPageSize - kPatternBase);
	memset(_pages.active() + kColorBase, _pages.ink(), kAttributeBase - kColorBase);
	for (uint slot = 0; slot < kSlots; slot += kParts)
		clearGroup(slot);
	publish();
}

void Sprites::clearGroup(byte slot) {
	assert(slot + kParts <= kSlots);
	memset(_parts + slot, kClearPart, sizeof(SpritePart) * kParts);
}

void Sprites::hide(byte slot) {
	assert(slot < kSlots);
	_parts[slot].y = kHiddenPart;
}

void Sprites::place(byte slot, byte x, byte y) {
	assert(slot + kParts <= kSlots);
	const uint index = _layout + (_layout == kHorizontal && reversed());
	const uint offset = _fixed.getUint16LEAt(kLayoutTable + 2 * index) - kFixedBase;
	if (_pose == kOffsetPose)
		x -= 16;
	for (uint i = 0; i < kParts; ++i) {
		const byte dx = _fixed[offset + i * 2];
		const byte dy = _fixed[offset + i * 2 + 1];
		SpritePart &part = _parts[slot + i];
		if (dy == kHiddenOffset) {
			part.x = part.y = kHiddenPart;
		} else {
			part.x = x + dx;
			part.y = y + dy;
		}
		part.pattern = 4 * (slot + i);
		part.flags = 0;
	}
}

void Sprites::sendAttributes() {
	static_assert(sizeof(SpritePart) == 4, "Sprite attribute size");
	memcpy(_pages.active() + kAttributeBase, _parts, sizeof(_parts));
}

void Sprites::publish() {
	for (uint page = 0; page < 2; ++page) {
		sendAttributes();
		_pages.flipActive();
	}
}

void Sprites::reverseBlocks(Bytes data, uint blocks) {
	for (uint block = 0; block < blocks; ++block) {
		const uint target = (block + blocks / 2) % blocks;
		for (uint row = 0; row < kColorBytes; ++row)
			_scratch[(target + 1) * kColorBytes - row - 1] = data[block * kColorBytes + row];
	}
}

void Sprites::uploadRows(byte slot, Bytes data, bool pattern, Bytes tail) {
	const uint stride = pattern ? kPatternBytes : kColorBytes;
	const uint start = (pattern ? kPatternBase : kColorBase) + stride * slot;
	const uint extra = _layout == kWide ? 2 * stride : 0;
	const uint blocks = pattern ? kPatternBlocks : kColorBlocks;
	byte *dest = _pages.active() + start;
	if (reversed()) {
		reverseBlocks(data, blocks);
		memcpy(dest, _scratch, kFrameSize);
		if (extra)
			memcpy(dest + kFrameSize, tail.data(), extra);
	} else {
		memcpy(dest, data.data(), blocks * kColorBytes + extra);
	}
}

bool Sprites::uploadFrame(byte slot, byte frame, Bytes colors, Bytes patterns, Bytes tail) {
	const uint source = frame * (_layout == kCompact ? kColorBytes : kPatternBytes);
	const uint size = (_layout == kWide && !reversed() ? uint(kParts) : uint(kColorBlocks)) * kColorBytes;
	if (slot + kParts > kSlots || source + size > colors.size() || 2 * (source + size) > patterns.size())
		return false;
	if (_layout == kWide && reversed() && tail.size() < 2 * kPatternBytes)
		return false;
	for (uint page = 0; page < 2; ++page) {
		_pages.flipActive();
		uploadRows(slot, colors.subspan(source), false, tail);
		uploadRows(slot, patterns.subspan(2 * source), true, tail);
	}
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
