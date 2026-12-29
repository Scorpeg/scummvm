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

#ifndef LABYRINTH_MSX_PAGES_H
#define LABYRINTH_MSX_PAGES_H

#include "labyrinth/msx/loaders/cartridge.h"

namespace Labyrinth {

namespace MSX2 {

enum {
	kScreenWidth = 256,
	kVisibleRows = 212,
	kWheelTop = 188,
	kRowBytes = kScreenWidth / 2,
	kPageRows = 256,
	kPageSize = kPageRows * kRowBytes,
	kVisibleSize = kVisibleRows * kRowBytes,
	kPatternPage = 2,
	kPageCount = 4,
	kDarkPair = 0x11,
	kPaletteSize = 32,
	kColorBase = 0x7400,
	kAttributeBase = 0x7600,
	kPatternBase = 0x7800,
	kColorBytes = 16,
	kPatternBytes = 32,
	kSpriteEnd = 0xd8,
	kWhiteInk = 15
};

enum CopyMode : byte {
	kPackedCopy = 0,
	kTransparentCopy = 8
};

struct AreaCopy {
	byte from;
	byte to;
	byte sourceX;
	byte sourceY;
	byte destX;
	byte destY;
	uint16 width;
	uint16 height;
	CopyMode mode;
};

class Polling;

class Pages {
public:
	Pages();
	void compose(byte *pixels, uint pitch) const;
	void getPalette(byte *rgb) const;
	byte *page(uint index);
	byte *front() { return page(_display); }

	byte *back() { return page(_display ^ 1); }

	void selectPages(byte display, byte active) {
		_display = display;
		_active = active;
	}

	void setActive(byte page) { _active = page; }

	void flipActive() { _active ^= 1; }

	byte *active() { return page(_active); }

	void resetMode() { selectPages(0, 0); }

	void setInk(byte ink) { _ink = ink; }

	byte ink() const { return _ink; }

	void flip() {
		_display ^= 1;
		_active = _display;
	}
	void copyRows(byte source, byte dest, bool bottom);
	void copyBottom();
	void copyVisible();
	void clearScreens();
	void resetOpening(bool speech);
	void setBorder(byte color) { _border = color; }

	byte border() const { return _border; }

	bool spritesVisible() const { return _spritesVisible; }
	void clearRoom(byte background);
	void copyTitleRows(byte y);
	void copyArea(const AreaCopy &area);
	bool drawTileColumns(Bytes tiles, byte firstRow, byte count, byte flags);
	void copyRectAndFlip(byte sx, byte sy, byte dx, byte dy, byte width, byte height);
	void fillBackRect(byte x, byte y, byte width, byte height, byte pair);
	void copyStripTile(byte sx, byte dx, byte &sourceY);
	void writeRange(uint16 dest, Bytes data);
	bool unpackRuns(Bytes assets);
	bool unpackTiles(Bytes source, uint start, uint minimum = 0);
	void uploadPatterns(Bytes banks);
	void uploadColors(Bytes banks);
	void clearColors();
	void applyOdor();
	void setFinalColor(bool bright);
	void restoreGray(bool &odor);
	void loadPalette(Bytes fixed);
	void blankPalette();
	void setTextInk(bool visible);
	bool dimEntry(uint index);
	bool raiseEntry(uint index, Bytes target);
	void fade(Polling &events, Bytes target = Bytes());
	void rewindColors() { _nextColor = 0; }
	void sendColor(byte value);
	const byte *colors() const { return _palette; }

private:
	Common::Array<byte> _pixels;
	byte _display;
	byte _active;
	byte _palette[kPaletteSize];
	byte _nextColor;
	byte _redBlue;
	byte _border = 0;
	byte _ink = 0;
	bool _spritesVisible = true;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
