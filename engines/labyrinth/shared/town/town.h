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

#ifndef LABYRINTH_TOWN_H
#define LABYRINTH_TOWN_H

#include "labyrinth/shared/game/state.h"
#include "labyrinth/shared/game/wheel.h"
#include "labyrinth/shared/town/town_data.h"

namespace Labyrinth {

enum TownResult {
	kTownReady,
	kTownError,
	kTownCurtain
};

class Town {
public:
	Town(Bytes &text, Bytes &wheel, GameState &state) : _townOverlay(text), _wheelRecord(wheel), _state(state) {}
	TownResult start();
	bool startMovie(WordWheels &menu, const ResidentImage &resident);
	TownResult submit(WordWheels &menu);
	const Common::Array<uint16> &messages() const { return _queuedText; }

private:
	Bytes &_townOverlay;
	Bytes &_wheelRecord;
	GameState &_state;
	Common::Array<uint16> _queuedText;

	byte &townByte(uint16 address) { return _townOverlay[TownData::fileOffset(address)]; }

	byte &itemCount(byte item) { return _wheelRecord[kInventoryOffset + item]; }
	TownResult queueText(uint16 address);
	TownResult enterLocation(byte location);
	TownResult look();
	TownResult travel(const TownData::PointerTable &exits);
	TownResult goEast();
	TownResult take();
	TownResult watchTelevision();
	TownResult give(WordWheels &menu);
	TownResult complain();
	TownResult complainAtStand();
	TownResult advanceTheater();
	TownResult dimLights();
	TownResult runCommand(uint16 target, WordWheels &menu);
	bool echoCommand(const byte *row);
};

} // namespace Labyrinth

#endif
