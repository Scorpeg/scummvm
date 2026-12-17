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
	kGlyphRows = 8,
	kFontPlane = 2048,
	kTileData = 768,
	kTitleSize = kTileData + 256 * kGlyphRows,
	kTitleRows = 16,
	kTitleTop = 24,
	kBlockWidth = 16,
	kCredits = 0,
	kPresents = 0x6a,
	kTrademark = 0x82,
	kTitleInks = 0x85,
	kInkCount = 16,
	kInkBytes = 4,
	kCarriageReturn = 13
};

void packTileRow(const AppleStartup &data, byte tile, uint column, byte &aux, byte &main) {
	byte fields[kInkBytes];
	for (uint i = 0; i < kInkBytes; ++i) {
		const uint selector = (tile >> (6 - 2 * i)) & 3;
		const byte ink = data.titleRecords[kTitleInks + selector];
		const uint offset = data.inkOffsets[ink] + (column & 1) + (i >= 2 ? 2 : 0);
		fields[i] = data.patterns[offset];
	}
	aux = (fields[0] & 0x8f) | (fields[1] & 0xf0);
	main = (fields[2] & 0x9f) | (fields[3] & 0xe0);
}

} // namespace

bool AppleDisplay::drawTitle(const AppleStartup &data, ApplePage &page) {
	if (data.title.size() != kTitleSize || data.titleRecords.size() != kTitleInks + kInkBytes ||
		data.font.size() != 2 * kFontPlane || data.patterns.size() != kInkCount * kInkBytes ||
		data.inkOffsets.size() != kInkCount)
		return false;
	for (uint i = 0; i < kInkBytes; ++i) {
		const byte ink = data.titleRecords[kTitleInks + i];
		if (ink >= kInkCount || data.inkOffsets[ink] > data.patterns.size() - kInkBytes)
			return false;
	}

	ApplePage frame;
	frame.main.resize(kPageSize);
	frame.auxiliary.resize(kPageSize);
	for (uint x = 0; x < kColumns; ++x) {
		const uint column = x + 1;
		const uint block = column / kBlockWidth;
		for (uint y = 0; y < kTitleRows * kGlyphRows; ++y) {
			const uint tileRow = (y / kGlyphRows + 1) % kTitleRows;
			const uint cell = (block * kTitleRows + tileRow) * kBlockWidth + column % kBlockWidth;
			const byte tile = data.title[kTileData + data.title[cell] * kGlyphRows + y % kGlyphRows];
			const uint pos = lineOffset(kTitleTop + y) + x;
			packTileRow(data, tile, x, frame.auxiliary[pos], frame.main[pos]);
		}
	}

	static const struct {
		uint start, end, column, row;
	} records[] = {
		{kCredits, kPresents, 0, 18},
		{kPresents, kTrademark, 0, 9},
		{kTrademark, kTitleInks, 37, 11}
	};
	for (const auto &record : records) {
		uint x = record.column;
		uint y = record.row;
		uint pos = record.start;
		for (; pos < record.end && data.titleRecords[pos]; ++pos) {
			const byte glyph = data.titleRecords[pos];
			if (glyph == kCarriageReturn) {
				x = 0;
			} else {
				for (uint line = 0; line < kGlyphRows; ++line) {
					const uint dest = lineOffset(y * kGlyphRows + line) + x;
					const uint source = glyph * kGlyphRows + line;
					frame.auxiliary[dest] = data.font[source];
					frame.main[dest] = data.font[kFontPlane + source];
				}
				++x;
			}
			if (!x || x == kColumns) {
				x = 0;
				if (y + 1 < kLines / kGlyphRows)
					++y;
			}
		}
		if (pos == record.end)
			return false;
	}
	page.main.swap(frame.main);
	page.auxiliary.swap(frame.auxiliary);
	return true;
}

} // namespace Labyrinth
