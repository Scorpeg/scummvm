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

#include "labyrinth/msx/graphics/messages.h"

#include "labyrinth/msx/game/clock.h"

namespace Labyrinth {

namespace MSX2 {

enum {
	kTextBase = 0xa000,
	kMessageTicks = 64,
	kClockTicks = 32,
	kClockX = 80,
	kClockY = 8,
	kCellSize = 8,
	kQuote = 0x22,
	kEndText = 0x23,
	kNormalKana = 0x24,
	kNewLine = 0x25,
	kAlternateKana = 0x5c,
	kKatakanaWo = 0xa6,
	kHiraganaWo = 0x86,
	kDakuten = 0xde,
	kHandakuten = 0xdf
};

static const byte kClockLabel[] = {0x91, 0xe4, ' '};

static bool shortBox(Scene scene) {
	return scene == kWiseMansGarden || scene == kPersecutionOfLudo ||
		   scene == kGoblinCastle || scene == kUpsideDownRoom;
}

static byte mapKana(byte code) {
	if (code == kKatakanaWo)
		return kHiraganaWo;
	if (code & 0x40)
		return code == kDakuten || code == kHandakuten ? code : code | 0x20;
	return code & 0x18 ? code & ~0x20 : code;
}

Messages::Messages(Pages &pages, Bytes text, Bytes font, bool english)
	: _pages(pages), _text(text), _font(font), _english(english), _ticks(0) {
}

void Messages::drawGlyph(byte *page, Cursor &at, byte glyph, byte ink, bool transparent) const {
	const byte pair = ink | (ink << 4) | (ink >> 4);
	byte *output = page + at.y * kRowBytes + at.x / 2;
	for (uint row = 0; row < kCellSize; ++row) {
		byte bits = _font[glyph * kCellSize + row];
		for (uint col = 0; col < kCellSize / 2; ++col) {
			const byte left = bits & 0x80 ? 0xf0 : 0;
			const byte right = bits & 0x40 ? 0x0f : 0;
			byte &pixels = output[row * kRowBytes + col];
			const byte mask = left | right;
			pixels = (transparent ? pixels & ~mask : 0) | (mask & pair);
			bits <<= 2;
		}
	}
	if (at.x >= kScreenWidth - kCellSize) {
		at.x = 0;
		at.y += kCellSize;
	} else {
		at.x += kCellSize;
	}
}

void Messages::print(byte *page, Cursor &at, Bytes text, bool alternate, byte spacing, byte ink) const {
	for (uint i = 0; i < text.size(); ++i) {
		byte code = text[i];
		switch (code) {
		case kEndText:
			return;
		case kQuote:
			if (!_english)
				code = text[++i];
			break;
		case kNormalKana:
		case kAlternateKana:
			alternate = code == kAlternateKana;
			continue;
		case kNewLine:
			at.x = spacing;
			at.y += spacing;
			continue;
		default:
			if (_english && code >= ' ')
				break;
			code |= 0x80;
			if (alternate)
				code = mapKana(code);
			break;
		}
		drawGlyph(page, at, code, ink);
	}
}

void Messages::show(Scene scene, uint16 address) {
	_pages.setInk(kWhiteInk);
	const Bytes text = _text.subspan(address - kTextBase);
	for (uint page = 0; page < 2; ++page) {
		Cursor at = {kCellSize, byte(shortBox(scene) ? 0 : kCellSize)};
		print(_pages.page(page), at, text, true, kCellSize, kWhiteInk);
	}
	_ticks = kMessageTicks;
}

void Messages::clear(Scene scene) {
	const uint rows = shortBox(scene) ? 15 : (scene == kOpening || scene == kFinalConfrontation ? 23 : 31);
	memset(_pages.back(), kDarkPair, rows * kRowBytes);
	_pages.flip();
	memset(_pages.back(), kDarkPair, rows * kRowBytes);
}

void Messages::showClock(Scene scene, const Countdown &clock) {
	_pages.setInk(kWhiteInk);
	clear(scene);
	for (uint page = 0; page < 2; ++page) {
		Cursor at = {kClockX, kClockY};
		for (byte glyph : kClockLabel)
			drawGlyph(_pages.active(), at, glyph, kWhiteInk);
		for (uint i = 0; i < Countdown::kDigits; ++i) {
			if (i == Countdown::kMinuteTens || i == Countdown::kSecondTens)
				drawGlyph(_pages.active(), at, ':', kWhiteInk);
			drawGlyph(_pages.active(), at, '0' + clock.digits[i], kWhiteInk);
		}
		_pages.flip();
	}
	_ticks = kClockTicks;
}

void Messages::printDefeat() {
	_pages.setInk(kWhiteInk);
	static const uint16 lines[] = {0xa827, 0xa845, 0xa862};
	byte row = 56;
	for (uint16 address : lines) {
		Cursor at = {24, row};
		print(_pages.active(), at, _text.subspan(address - kTextBase), false, row, kWhiteInk);
		row += 16;
	}
}

void Messages::tick(Scene scene) {
	if (_ticks && !--_ticks)
		clear(scene);
}

} // namespace MSX2

} // namespace Labyrinth
