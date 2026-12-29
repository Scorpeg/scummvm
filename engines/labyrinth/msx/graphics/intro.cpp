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

#include "labyrinth/msx/graphics/intro.h"

namespace Labyrinth {

namespace MSX2 {

enum {
	kFontOffset = 0x10dc,
	kBackdropOffset = kCartBankSize,
	kPosesOffset = 0x3100,
	kLetterRow = 192,
	kLetterEnd = 0x6820,
	kSpeechRows = 232,
	kGlyphSize = 8,
	kMarkWidth = 40,
	kMarkX = 208,
	kLineSpacing = 12,
	kMargin = 8,
	kGlyphCount = 64,
	kLettersPerRow = 32
};

void IntroArt::loadLettering(Pages &pages) const {
	uint source = kFontOffset;
	uint dest = kLetterRow * kRowBytes;
	byte *patterns = pages.page(kPatternPage);
	while (dest < kLetterEnd) {
		const byte pair = _opening[source++];
		const uint count = (pair >> 4) == (pair & 15) ? _opening[source++] : 1;
		assert(dest + count <= kPageSize);
		memset(patterns + dest, pair, count);
		dest += count;
	}
}

void IntroArt::drawBackdrop(Pages &pages) const {
	pages.resetMode();
	uint source = kBackdropOffset;
	uint dest = 0;
	while (_opening[source]) {
		const byte pair = _opening[source++];
		uint count = 1;
		if (pair == kDarkPair) {
			count = _opening.getUint16LEAt(source);
			source += 2;
		}
		assert(count && dest + count <= kPageSize);
		memset(pages.front() + dest, pair, count);
		dest += count;
	}
}

void IntroArt::startSpeech(Pages &pages) const {
	pages.resetMode();
	pages.blankPalette();
	memset(pages.front(), kDarkPair, kSpeechRows * kRowBytes);
	drawPose(pages);
	pages.copyVisible();
	pages.flip();
}

uint IntroArt::drawPose(Pages &pages, uint offset) const {
	const Bytes poses = _opening.subspan(kPosesOffset);
	byte *output = pages.front();
	uint dest = 0;
	while (!poses[offset])
		++offset;
	while (poses[offset]) {
		const byte pair = poses[offset++];
		if (pair == kDarkPair) {
			dest += poses.getUint16LEAt(offset);
			offset += 2;
			continue;
		}

		assert(dest < kPageSize);
		if ((pair >> 4) == 1)
			output[dest] = (output[dest] & 0xf0) | (pair & 15);
		else if ((pair & 15) == 1)
			output[dest] = (output[dest] & 15) | (pair & 0xf0);
		else
			output[dest] = pair;
		++dest;
	}
	return offset;
}

void IntroArt::scrollTitle(Pages &pages) {
	for (int y = kVisibleRows; y >= 2; y -= 2)
		pages.copyTitleRows(y);
	pages.fillBackRect(0, kVisibleRows, 0, 1, kDarkPair);
	pages.flip();
}

void IntroArt::printCharacter(Pages &pages, byte code, uint16 &x, uint16 &y) {
	if (code == 0) {
		x = kMargin;
		y += kLineSpacing;
		return;
	}
	if (code == ' ') {
		x += kGlyphSize;
		return;
	}

	uint sx;
	uint sy;
	uint width;
	if (code == 1 || code == 2) {
		sx = kMarkX;
		sy = kLetterRow + (code - 1) * kGlyphSize;
		width = kMarkWidth;
	} else {
		switch (code) {
		case ',':
			code = 33;
			break;
		case '.':
			code = 35;
			break;
		case '-':
			code = 34;
			break;
		case '&':
			code = 32;
			break;
		default:
			if (code >= 'A' && code <= 'Z')
				code -= 'A';
			break;
		}
		if (code >= kGlyphCount)
			return;
		sx = code % kLettersPerRow * kGlyphSize;
		sy = kLetterRow + code / kLettersPerRow * kGlyphSize;
		width = kGlyphSize;
	}

	for (uint page = 0; page < 2; ++page)
		pages.copyRectAndFlip(sx, sy, x, y, width, kGlyphSize);
	x = (x & 0xff00) | byte(x + width);
}

} // namespace MSX2

} // namespace Labyrinth
