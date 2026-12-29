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

#ifndef LABYRINTH_SCENE_DATA_H
#define LABYRINTH_SCENE_DATA_H

#include "common/archive.h"
#include "common/array.h"
#include "common/platform.h"

namespace Labyrinth {

namespace Scripts {

typedef Common::Array<byte> Data;

struct Frame {
	byte width;
	byte height;
	Data cells;
};

struct Shape {
	Common::Array<Common::Array<Frame> > poses;
	bool read(const Data &data, uint &pos);
};

struct Placement {
	byte slot;
	byte shape;
	byte code;
	byte layer;
	uint16 x;
	byte line;
	byte status;
	byte kind;
	byte behavior;
	byte direction;
	byte speed;
	byte patrol;
	byte depth;
	byte lineHeight;
	byte poseClock;
};

struct Contact {
	byte layer;
	byte column;
	byte scene;
	byte nextLayer;
	byte nextColumn;
	byte flags;
};

struct SceneData {
	bool load(const Common::Archive &files, Common::Platform platform, byte scene);
	bool loadRecord(const Common::Archive &files, const Common::String &name, Data &data) const;
	const byte *word(bool left, uint index) const;

	Data program;
	Data script;
	Data init;
	Data font;
	Data map;
	Data sound;
	Data panel;
	Data picture;
	Data owl;
	Data spawnPoints;
	Data contactTiles;
	Shape characters[2];
	Shape marker;
	Shape summoned;
	Common::Array<Shape> monsters;
	Common::Array<Shape> items;
	Common::Array<Placement> placements;
	Common::Array<Contact> contacts;
	uint wordCount[2] = {};

private:
	uint _words[2] = {};
	bool readMonsters(const Common::Archive &files, uint index);
	bool readItems(const Common::Archive &files, uint index);
	bool readContacts(const Common::Archive &files, uint index);
	bool readSound(const Common::Archive &files, uint index, bool sharp);
};

} // namespace Scripts

} // namespace Labyrinth

#endif
