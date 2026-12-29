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

#include "labyrinth/msx/game/wheels.h"

namespace Labyrinth {

namespace MSX2 {

enum {
	kBoxTable = 0x1cd0,
	kBoxSize = 4,
	kWordTable = 0x1d90,
	kWordSize = 11,
	kCurrentRow = 196,
	kVerbBoundary = 108,
	kOperandLeft = 112,
	kOperandWidth = 136,
	kCountLeft = 236,
	kGlyphSize = 8,
	kSelected = 4,
	kNeighbor = 5,
	kHidden = 1
};

static void fillBox(byte *page, uint x, uint y, uint width, uint height, byte ink) {
	for (uint row = y; row < y + height; ++row)
		memset(page + row * kRowBytes + x / 2, ink * 17, width / 2);
}

void Wheels::drawBox(uint box, byte color, bool label) {
	const byte *rect = _text.data() + kBoxTable + box * kBoxSize;
	const byte x = rect[2];
	const byte y = rect[3];
	fillBox(_pages.back(), x, y, rect[0] - x + 1, rect[1] - y + 1, color);
	if (!label)
		return;
	const bool verb = x <= kVerbBoundary;
	byte word = verb ? _state.verb : _state.operand();
	if (y != kCurrentRow)
		word = _state.neighbor(word, y < kCurrentRow ? -1 : 1);
	Cursor at = {byte(x + (verb ? 16 : 32)), y};
	const byte *text = _text.data() + kWordTable + word * kWordSize;
	for (uint i = 0; i < kWordSize && text[i]; ++i)
		_messages.drawGlyph(_pages.back(), at, text[i], kWhiteInk, true);
}

void Wheels::drawCount() {
	if (!_state.usesItem())
		return;
	byte &count = _state.inventory[_state.item - kFirstItem];
	if (count > 9)
		count = 9;
	if (!count) {
		fillBox(_pages.back(), kOperandLeft, kCurrentRow, kOperandWidth, kGlyphSize, kSelected);
		return;
	}
	fillBox(_pages.back(), kCountLeft, kCurrentRow, kGlyphSize, kGlyphSize, kSelected);
	Cursor at = {kCountLeft, kCurrentRow};
	_pages.setInk(kWhiteInk);
	_messages.drawGlyph(_pages.back(), at, '0' + count, kWhiteInk, true);
}

void Wheels::publish() {
	_pages.flip();
	_pages.copyBottom();
}

void Wheels::draw(byte mask) {
	for (uint box = 0; box < 2; ++box)
		drawBox(box, kSelected, true);
	for (uint box = 2; box < 6; ++box) {
		const bool visible = mask & 0x80;
		drawBox(box, visible ? kNeighbor : kHidden, visible);
		mask <<= 1;
	}
	drawCount();
	publish();
}

} // namespace MSX2

} // namespace Labyrinth
