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

#include "labyrinth/graphics/apple2/display.h"

#include "labyrinth/loaders/apple2.h"

namespace Labyrinth {

namespace {

enum {
	kSlotRecord = 0x15a,
	kSlotEnd = 0x1fe,
	kFirstSlotName = 0x17e,
	kSlotSpacing = 29,
	kWordOffsets = 0x4134,
	kWordData = 0x4145,
	kCornerRows = 0x43ac,
	kCornerColumns = 0x43b0,
	kCornerStarts = 0x43b4,
	kCornerTiles = 0x43b8,
	kCornerEnd = 0x440c,
	kCardColors = 0x4998,
	kTextColors = 0x49a8,
	kInkCount = 16,
	kInkBytes = 4,
	kGlyphRows = 8,
	kFontPlane = 2048,
	kHorizontalRule = 10,
	kVerticalRule = 9,
	kEndCorner = 0xfe,
	kNewLine = 0xff,
	kMoveUp = 0xdb,
	kSpaceAfter = 0x80,
	kWordLimit = 0xa0,
	kWordMask = 0x0f,
	kWordSpace = 0x10,
	kFirstTextRow = 8,
	kColumnMask = 0x1f
};

} // namespace

bool AppleDisplay::drawSlots(const AppleStartup &data, ApplePage &page) {
	const Bytes &resident = data.resident;
	Bytes slots = data.slots;
	if (slots.size() < kSlotEnd || resident.size() < kTextColors + kInkCount ||
		data.font.size() != 2 * kFontPlane || data.patterns.size() != kInkCount * kInkBytes)
		return false;

	for (uint slot = 0; slot < kSlotCount; ++slot) {
		const uint offset = kFirstSlotName + slot * kSlotSpacing;
		for (uint i = 0; i < kSlotNameLimit; ++i) {
			const byte glyph = data.roster[slot].nameByte(i);
			slots[offset + i] = glyph ? glyph : ' ';
		}
	}

	const uint color = slots[kSlotRecord + 1];
	if (color >= kInkCount || resident[kCardColors + color] >= kInkCount)
		return false;
	const byte paper = resident[kCardColors + color];
	const byte ink = resident[kTextColors + paper];
	if (ink >= kInkCount)
		return false;

	ApplePage frame;
	frame.main.resize(kPageSize);
	frame.auxiliary.resize(kPageSize);
	auto drawGlyph = [&](byte glyph, uint x, uint y, byte background) {
		for (uint line = 0; line < kGlyphRows; ++line) {
			const uint pos = lineOffset(y * kGlyphRows + line) + x;
			const uint source = glyph * kGlyphRows + line;
			auto blend = [&](byte mask, uint phase) {
				return (mask & data.patterns[ink * kInkBytes + phase]) |
					   (~mask & data.patterns[background * kInkBytes + phase]);
			};
			frame.auxiliary[pos] = blend(data.font[source], x & 1);
			frame.main[pos] = blend(data.font[kFontPlane + source], (x & 1) + 2);
		}
	};

	for (uint y = 3; y <= 17; ++y) {
		for (uint x = 1; x <= 38; ++x)
			drawGlyph(' ', x, y, paper);
	}
	for (uint x = 5; x < 35; ++x) {
		drawGlyph(kHorizontalRule, x, 3, paper);
		drawGlyph(kHorizontalRule, x, 17, paper);
	}
	for (uint y = 7; y < 14; ++y) {
		drawGlyph(kVerticalRule, 1, y, paper);
		drawGlyph(kVerticalRule, 38, y, paper);
	}
	for (uint corner = 0; corner < 4; ++corner) {
		const uint left = resident[kCornerColumns + corner];
		uint x = left;
		uint y = resident[kCornerRows + corner];
		uint pos = kCornerTiles + resident[kCornerStarts + corner];
		for (; pos < kCornerEnd && resident[pos] != kEndCorner; ++pos) {
			const byte tile = resident[pos];
			if (tile == kNewLine) {
				++y;
				x = left;
			} else {
				if (x >= kColumns || y >= kLines / kGlyphRows)
					return false;
				drawGlyph(tile ? tile : ' ', x++, y, tile ? paper : 0);
			}
		}
		if (pos >= kCornerEnd)
			return false;
	}

	const uint left = MIN<uint>(slots[kSlotRecord] & kColumnMask, 21);
	uint x = left;
	uint y = kFirstTextRow;
	auto append = [&](byte glyph) {
		if (x >= kColumns || y >= kLines / kGlyphRows)
			return false;
		drawGlyph(glyph, x++, y, paper);
		return true;
	};
	for (uint pos = kSlotRecord + 2; pos < kSlotEnd; ++pos) {
		const byte token = slots[pos];
		if (!token) {
			page.main.swap(frame.main);
			page.auxiliary.swap(frame.auxiliary);
			return true;
		}
		if (token == kMoveUp) {
			if (!y)
				return false;
			--y;
		} else if (token == kNewLine) {
			x = left;
			++y;
		} else if (token >= kSpaceAfter && token < kWordLimit) {
			const uint word = kWordOffsets + (token & kWordMask);
			const uint end = kWordData + resident[word + 1];
			for (uint i = kWordData + resident[word]; i < end; ++i)
				if (!append(resident[i]))
					return false;
			if ((token & kWordSpace) && !append(' '))
				return false;
		} else if (token != '@') {
			if (!append(token & ~kSpaceAfter) || ((token & kSpaceAfter) && !append(' ')))
				return false;
		}
	}
	return false;
}

} // namespace Labyrinth
