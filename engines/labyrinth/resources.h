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
#include "common/path.h"
#include "common/str.h"

#include "labyrinth/resource_layout.h"

namespace Common {
class Archive;
}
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

struct ResidentImage {
	Bytes program;
	Bytes bank;

	bool prepareBank();
};

class Disk {
public:
	Disk() : _archive(nullptr) {}
	~Disk();
	bool open(const Common::Path &path);
	bool readFile(const char *name, Bytes &output) const;

private:
	Common::Archive *_archive;
};

bool decompressResource(const Bytes &prg, Bytes &output);

bool decodeLogoBitmap(const Bytes &prg, Bytes &output, uint32 *readCycles = nullptr);

bool renderPublisher(const Bytes &prg, Bytes &pixels);
bool renderLogoBitmap(const Bytes &bitmap, Bytes &pixels);

bool overlayLogoSprite(const Bytes &prg, byte sprite, Bytes &pixels);

bool decodeTitle(const Bytes &prg, Bytes &screen, Bytes &font, uint32 *readCycles = nullptr);

bool renderTitle(const Bytes &screen, const Bytes &font, Bytes &pixels);

bool renderSceneCard(const ResidentImage &resident, byte scene, Bytes &pixels);
class GameState;
class SlotRoster {
public:
	bool open(const Bytes &resident, const Bytes &slots);
	void setSlot(byte slot, const GameState &state);
	bool render(const Bytes &bank, Bytes &pixels) const;
	const byte *name(byte slot) const { return _names[slot]; }
	byte diskSide(byte slot) const { return _sides[slot]; }

private:
	Bytes _card;
	byte _names[kSlotCount][kSlotNameLimit] = {};
	byte _sides[kSlotCount] = {};
};
void renderWheelRows(const Bytes &bank, const byte *cells, const byte *colors, Bytes &pixels);

bool decodeActivision(const Bytes &prg, byte diskKey, byte loaderKey, byte generatorKey, Bytes &output);

} // namespace Labyrinth

#endif
