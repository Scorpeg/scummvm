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

#ifndef LABYRINTH_MSX_H
#define LABYRINTH_MSX_H

#include "common/span.h"
#include "labyrinth/msx/loaders/media.h"

namespace Labyrinth {

namespace MSX2 {

enum {
	kCartBankSize = 8192,
	kCartBankCount = 32
};

typedef Common::Span<const byte> Bytes;

class SystemFont {
public:
	bool load(const Common::FSNode &directory);
	Bytes glyphs() const { return Bytes(_glyphs, sizeof(_glyphs)); }

private:
	byte _glyphs[256 * 8];
};

class Cartridge {
public:
	bool load(const Common::FSNode &directory, const ADGameDescription &desc);
	Bytes banks(uint first, uint count = 1) const;

private:
	Common::Array<byte> _data;
};

enum BankWindow : byte {
	kFixedWindow, kRoomWindow, kMiddleWindow, kUpperWindow, kWindowCount
};

class BankMap {
public:
	explicit BankMap(const Cartridge &cart) : _cart(cart) {}
	void select(BankWindow window, byte bank);
	void clearShadows();
	void selectStartup();
	void mapStartup();
	void mapService();
	void restore();
	Bytes view(uint16 address) const;
	byte shadow(BankWindow window) const { return _saved[window]; }

private:
	const Cartridge &_cart;
	byte _saved[kWindowCount] = {};
	byte _current[kWindowCount] = {};
};

} // namespace MSX2

} // namespace Labyrinth

#endif
