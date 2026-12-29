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

#ifndef LABYRINTH_CLOCK_H
#define LABYRINTH_CLOCK_H

#include "labyrinth/shared/graphics/timing.h"

namespace Labyrinth {

enum {
	kPublisherCycles = 5333883,
	kRetailLogoPhase = 254 * kNtscLineCycles + 11,
	kRetailTitlePhase = 191 * kNtscLineCycles + 26,
	kLogoEntryPhase = 25 * kNtscLineCycles + 10,
	kTitleEntryPhase = 94 * kNtscLineCycles + 59
};

class StartupClock {
public:
	explicit StartupClock(uint phase);
	void read(uint count);
	void write(uint count);
	uint32 store();
	void call();
	void branch(bool taken) { read(taken ? 3 : 2); }

	void jump() { read(3); }

	void returnToCaller() { read(6); }

	void decrementRam() {
		read(4);
		write(2);
	}
	void delay();
	void hold();
	uint32 blank();
	void enableSprites(byte mask) { _enabledSprites = mask; }

private:
	void advance(uint count, bool reading);
	uint32 _busCycle;
	uint32 _entryCycle;
	uint32 _firstMatrixFetch;
	byte _enabledSprites;
	byte _spriteDmaMask;
};

uint32 storeLoopCycles(uint size, uint firstAddressLow = 0);
uint32 titleSetupCycles(uint32 readCycles);
uint32 titleDuration(uint phase);

} // namespace Labyrinth

#endif
