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

#ifndef LABY_MSX_ENGINE_H
#define LABY_MSX_ENGINE_H

#include "common/language.h"
#include "engines/engine.h"

namespace Labyrinth {

namespace MSX2 {

struct RoomServices;

class MsxEngine : public Engine {
public:
	MsxEngine(OSystem *system, Common::Language language) : Engine(system), _language(language) {}
	Common::Error run() override;
	void chooseSlot(RoomServices &room, bool saving);
	bool hasFeature(EngineFeature feature) const override;
	int getAutosaveSlot() const override { return -1; }
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override { return _room != nullptr; }
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override { return _room != nullptr; }
	Common::Error loadGameState(int slot) override;
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;
	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave) override;

private:
	Common::Language _language;
	RoomServices *_room = nullptr;
};

}

}

#endif
