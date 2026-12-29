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

#ifndef LABYRINTH_MSX_MESSAGES_H
#define LABYRINTH_MSX_MESSAGES_H

#include "labyrinth/msx/game/scene.h"
#include "labyrinth/msx/graphics/pages.h"

namespace Labyrinth {

namespace MSX2 {

struct Countdown;

struct Cursor {
	byte x;
	byte y;
};

class Messages {
public:
	Messages(Pages &pages, Bytes text, Bytes font, bool english = false);

	void show(Scene scene, uint16 address);
	void clear(Scene scene);
	void tick(Scene scene);
	void resetTimer() { _ticks = 0; }

	byte ticks() const { return _ticks; }
	void printDefeat();
	void showClock(Scene scene, const Countdown &clock);
	void print(byte *page, Cursor &at, Bytes text, bool alternate, byte spacing, byte ink) const;
	void drawGlyph(byte *page, Cursor &at, byte glyph, byte ink, bool transparent = false) const;

private:
	Pages &_pages;
	Bytes _text;
	Bytes _font;
	bool _english;
	byte _ticks;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
