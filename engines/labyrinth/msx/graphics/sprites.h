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

#ifndef LABYRINTH_MSX_SPRITES_H
#define LABYRINTH_MSX_SPRITES_H

#include "labyrinth/msx/graphics/pages.h"

namespace Labyrinth {

namespace MSX2 {

enum SpriteLayout : byte {
	kCompact, kVertical, kWide, kHorizontal
};

struct SpritePart {
	byte y;
	byte x;
	byte pattern;
	byte flags;
};

class Sprites {
public:
	enum { kSlots = 32, kParts = 8, kFrameSize = 192 };
	Sprites(Pages &pages, Bytes fixed) : _pages(pages), _fixed(fixed) {}

	void resetState();
	void reset();
	void clearGroup(byte slot);
	void hide(byte slot);
	void place(byte slot, byte x, byte y);
	void sendAttributes();
	void publish();
	bool reversed() const;
	bool uploadFrame(byte slot, byte frame, Bytes colors, Bytes patterns, Bytes tail = Bytes());

	SpriteLayout _layout = kCompact;
	byte _pose = 0;
	bool _down = false;
	SpritePart _parts[kSlots] = {};

private:
	void reverseBlocks(Bytes data, uint blocks);
	void uploadRows(byte slot, Bytes data, bool pattern, Bytes tail);

	Pages &_pages;
	Bytes _fixed;
	byte _scratch[kFrameSize] = {};
};

} // namespace MSX2

} // namespace Labyrinth

#endif
