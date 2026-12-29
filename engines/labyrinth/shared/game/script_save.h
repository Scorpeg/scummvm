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

#ifndef LABYRINTH_SCRIPT_SAVE_H
#define LABYRINTH_SCRIPT_SAVE_H

#include "common/stream.h"
#include "labyrinth/shared/game/interpreter.h"

namespace Labyrinth {

class D88Archive;

namespace Scripts {

class ScriptSave {
public:
	enum { kSlotCount = 4, kRecordSize = 524 };

	explicit ScriptSave(Common::Platform platform) : _platform(platform) {}
	bool loadRecord(const D88Archive &disk, uint slot, ScriptState &state) const;
	bool read(Common::SeekableReadStream &stream, ScriptState &state) const;
	bool write(Common::WriteStream &stream, const ScriptState &state) const;

private:
	Common::Platform _platform;
	bool decode(const byte *record, ScriptState &state) const;
};

} // namespace Scripts

} // namespace Labyrinth

#endif
