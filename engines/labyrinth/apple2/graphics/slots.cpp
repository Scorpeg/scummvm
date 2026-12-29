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
#include "labyrinth/shared/town/text.h"

namespace Labyrinth {

namespace {

enum {
	kCardBase = 0xd700,
	kPointerStride = 61,
	kDictionaryBase = 0xd200,
	kDictionaryStride = 256,
	kSlotRecord = 0x15a,
	kSlotEnd = 0x1fe,
	kFirstSlotName = 0x17e,
	kSlotSpacing = 29,
	kRoomRecord = 0x3f0a,
	kRoomEnd = 0x3fa5,
	kRoomAction = 0x3f20,
	kRoomMarker = 0x3f3f,
	kRoomName = 0x3f46,
	kRoomSpacing = 18,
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
	kSpeechStart = 0xdc,
	kBracketStart = 0xdf,
	kDoubleAdvance = 5,
	kLastBorder = 8,
	kSpaceAfter = 0x80,
	kWordLimit = 0xa0,
	kWordMask = 0x0f,
	kWordSpace = 0x10,
	kFirstTextRow = 8,
	kColumnMask = 0x1f
};

} // namespace

bool AppleDisplay::drawSpeech(const AppleStartup &data, ApplePage &page, const byte *cells, const byte *colors) {
	enum { kSpeechCells = kFieldTop / kGlyphRows * kColumns };
	if (data.font.size() != 2 * kFontPlane || data.patterns.size() != kInkCount * kInkBytes ||
	    data.resident.size() < kTextColors + kInkCount)
		return false;
	page.main.resize(kPageSize);
	page.auxiliary.resize(kPageSize);
	for (uint i = 0; i < kSpeechCells; ++i) {
		const byte glyph = cells[i];
		const byte paper = glyph ? data.resident[kCardColors + (colors[i] & (kInkCount - 1))] : 0;
		if (paper >= kInkCount)
			return false;
		const byte ink = glyph <= kLastBorder ? 0 : data.resident[kTextColors + paper];
		if (ink >= kInkCount)
			return false;
		drawGlyph(data, page, glyph, i % kColumns, i / kColumns, ink, paper);
	}
	return true;
}

bool AppleDisplay::drawSlots(const AppleStartup &data, ApplePage &page, int active, bool writing) {
	const bool inRoom = active >= 0;
	const uint start = inRoom ? kRoomRecord : kSlotRecord;
	const uint end = inRoom ? kRoomEnd : kSlotEnd;
	Bytes slots = inRoom ? data.resident : data.slots;
	if (slots.size() < end || active >= int(kSlotCount))
		return false;
	if (inRoom) {
		memcpy(&slots[kRoomAction], writing ? "save" : "load", 4);
		slots[kRoomMarker + active * kRoomSpacing] = '>';
	}

	for (uint slot = 0; slot < kSlotCount; ++slot) {
		const uint offset = inRoom ? kRoomName + slot * kRoomSpacing : kFirstSlotName + slot * kSlotSpacing;
		for (uint i = 0; i < kSlotNameLimit; ++i) {
			const byte glyph = data.roster[slot].nameByte(i);
			slots[offset + i] = glyph ? glyph : ' ';
		}
	}

	return drawCard(data, slots, start, end, page);
}

bool AppleDisplay::drawSceneCard(const AppleStartup &data, byte scene, ApplePage &page) {
	if (!data.mapSuffix(scene) || data.cards.size() <= uint(kPointerStride + scene))
		return false;
	const uint address = data.cards[scene] * 256 + data.cards[kPointerStride + scene];
	return address >= kCardBase && drawCard(data, data.cards, address - kCardBase, data.cards.size(), page);
}

bool AppleDisplay::drawMessage(const AppleStartup &data, const Bytes &record, ApplePage &page) {
	return drawCard(data, record, 0, record.size(), page, true);
}

bool AppleDisplay::drawCard(const AppleStartup &data, const Bytes &source, uint start, uint end, ApplePage &page, bool decoded) {
	const Bytes &resident = data.resident;
	const uint textStart = start + (decoded ? 3 : 2);
	if (textStart >= end || end > source.size() || resident.size() < kTextColors + kInkCount ||
		data.font.size() != 2 * kFontPlane || data.patterns.size() != kInkCount * kInkBytes)
		return false;

	const uint color = source[start + 1];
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
		AppleDisplay::drawGlyph(data, frame, glyph, x, y, ink, background);
	};

	enum { kCardLeft = 2, kCardTop = 24, kCardWidth = 76, kCardHeight = 120 };
	fillRectangle(data, frame, kCardLeft, kCardTop, kCardWidth, kCardHeight, paper);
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

	const uint left = MIN<uint>(source[start] & kColumnMask, 21);
	uint x = left;
	uint y = kFirstTextRow;
	const byte textColor = decoded ? source[start + 2] : color;
	if (textColor >= kInkCount)
		return false;
	const byte textPaper = resident[kCardColors + textColor];
	if (textPaper >= kInkCount || resident[kTextColors + textPaper] >= kInkCount)
		return false;
	const byte textInk = resident[kTextColors + textPaper];
	byte closingGlyph = 0;
	auto writeGlyph = [&](byte glyph, bool plain) {
		if (x >= kColumns || y >= kLines / kGlyphRows)
			return false;
		AppleDisplay::drawGlyph(data, frame, glyph, x++, y, plain ? 0 : textInk, textPaper);
		return true;
	};
	auto append = [&](byte glyph) {
		return writeGlyph(glyph, false);
	};
	for (uint pos = textStart; pos < end; ++pos) {
		const byte token = source[pos];
		if (!token || token == kNewLine || (!decoded && token == kSpeechStart)) {
			if (closingGlyph && !writeGlyph(closingGlyph, true))
				return false;
			closingGlyph = 0;
		}
		if (!token) {
			page.main.swap(frame.main);
			page.auxiliary.swap(frame.auxiliary);
			return true;
		}
		if (decoded ? token == kTextRowUp : token == kMoveUp) {
			if (!y)
				return false;
			--y;
		} else if (token == kNewLine) {
			x = left;
			++y;
		} else if (decoded) {
			if (!writeGlyph(token, token <= kLastBorder))
				return false;
		} else if (token >= kSpeechStart && token <= kBracketStart) {
			static const byte opening[] = {7, 2, 5, 1};
			static const byte closing[] = {8, 4, 6, 3};
			if (token == kSpeechStart) {
				x = left;
				y += textColor >= kDoubleAdvance ? 2 : 1;
			}
			if (!writeGlyph(opening[token - kSpeechStart], true))
				return false;
			closingGlyph = closing[token - kSpeechStart];
		} else if (token >= kWord && token <= kSpacedTitle) {
			if (++pos >= end || data.dictionary.size() < 2 * kDictionaryStride)
				return false;
			const byte index = source[pos];
			uint address = data.dictionary[index] * kDictionaryStride + data.dictionary[kDictionaryStride + index];
			if (address < kDictionaryBase)
				return false;
			uint word = address - kDictionaryBase;
			bool upper = token == kTitleWord || token == kSpacedTitle;
			while (word < data.dictionary.size() && data.dictionary[word]) {
				if (!append(data.dictionary[word++] - (upper ? 'a' - 'A' : 0)))
					return false;
				upper = false;
			}
			if (word == data.dictionary.size() || ((token == kSpacedWord || token == kSpacedTitle) && !append(' ')))
				return false;
		} else if (token >= kSpaceAfter && token < kWordLimit) {
			const uint word = kWordOffsets + (token & kWordMask);
			const uint stop = kWordData + resident[word + 1];
			if (stop > resident.size())
				return false;
			for (uint i = kWordData + resident[word]; i < stop; ++i)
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
