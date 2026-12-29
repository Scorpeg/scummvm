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

#ifndef LABYRINTH_RESOURCES_H
#define LABYRINTH_RESOURCES_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/str.h"

#include "labyrinth/shared/loaders/resource_layout.h"

namespace Labyrinth {

typedef Common::Array<byte> Bytes;

enum {
	kScreenWidth = 320,
	kScreenHeight = 200,
	kScreenColumns = 40,
	kScreenRows = 25,
	kGlyphHeight = 8,
	kCharsetSize = 256 * kGlyphHeight,
	kScreenCells = kScreenColumns * kScreenRows,
	kPlayfieldTop = 4 * kGlyphHeight
};

typedef Common::HashMap<uint16, uint16> RoomTextMap;

struct ResidentImage {
	RoomTextMap roomText;
	Bytes basePoses;
	Bytes program;
	Bytes bank;
	bool appleRules = false;
	bool hasWallOfHands = true;
	bool separateCards = false;
	bool fullTileColors = false;

	byte &at(uint address) { return program[address - kResidentBase]; }
	void clearSceneMembers();
	bool prepareBank();
};

bool decompressResource(const Bytes &prg, Bytes &output);

bool decodeLogoBitmap(const Bytes &prg, Bytes &output, uint32 *readCycles = nullptr);

bool decodeTitle(const Bytes &prg, Bytes &screen, Bytes &font, uint32 *readCycles = nullptr);

struct GameState;
class SlotRoster {
public:
	bool open(const Bytes &resident, const Bytes &slots);
	bool isOpen() const { return !_card.empty(); }
	void prepareSlot(byte slot, const GameState &state);
	void setSlot(byte slot, const GameState &state);
	bool compose(const Bytes &bank, byte *cells, byte &color) const;
	const byte *name(byte slot) const { return _names[slot]; }

	byte diskSide(byte slot) const { return _sides[slot]; }

private:
	Bytes _card;
	byte _names[kSlotCount][kSlotNameLimit] = {};
	byte _sides[kSlotCount] = {};
};
bool decodeActivision(const Bytes &prg, byte diskKey, byte loaderKey, byte generatorKey, Bytes &output);

} // namespace Labyrinth

#endif
