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

#include "labyrinth/apple2/graphics/display.h"

#include "labyrinth/apple2/loaders/apple2.h"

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
	kBackspace = 8,
	kInverse = 9,
	kCarriageReturn = 13,
	kNormal = 14,
	kTitleInk = 15,
	kTitlePaper = 0
};

} // namespace

void AppleDisplay::printGlyph(const AppleStartup &data, ApplePage &page, TextCursor &cursor, byte glyph, byte ink, byte paper) {
	switch (glyph) {
	case kInverse:
		cursor.inverse = true;
		return;
	case kNormal:
		cursor.inverse = false;
		return;
	case kBackspace:
		if (cursor.column)
			--cursor.column;
		drawGlyph(data, page, ' ', cursor.column, cursor.row, ink, paper, cursor.inverse);
		return;
	case kCarriageReturn:
		break;
	default:
		drawGlyph(data, page, glyph, cursor.column, cursor.row, ink, paper, cursor.inverse);
		if (++cursor.column < kColumns)
			return;
	}
	cursor.column = 0;
	if (cursor.row + 1 < kLines / kGlyphRows)
		++cursor.row;
}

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
			byte inks[kInkBytes];
			for (uint i = 0; i < kInkBytes; ++i)
				inks[i] = data.titleRecords[kTitleInks + ((tile >> (6 - 2 * i)) & 3)];
			if (!packTileRow(data, inks, x, frame.auxiliary[pos], frame.main[pos]))
				return false;
		}
	}

	static const struct {
		uint start;
		uint end;
		uint column;
		uint row;
	} records[] = {
		{kCredits, kPresents, 0, 18},
		{kPresents, kTrademark, 0, 9},
		{kTrademark, kTitleInks, 37, 11}
	};
	TextCursor cursor = {0, 0, false};
	for (const auto &record : records) {
		cursor.column = record.column;
		cursor.row = record.row;
		uint pos = record.start;
		for (; pos < record.end && data.titleRecords[pos]; ++pos)
			printGlyph(data, frame, cursor, data.titleRecords[pos], kTitleInk, kTitlePaper);
		if (pos == record.end)
			return false;
	}
	page.main.swap(frame.main);
	page.auxiliary.swap(frame.auxiliary);
	return true;
}

} // namespace Labyrinth
