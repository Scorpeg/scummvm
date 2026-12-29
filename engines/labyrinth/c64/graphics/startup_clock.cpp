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

#include "labyrinth/c64/graphics/startup_clock.h"

#include "common/util.h"

#include "labyrinth/shared/graphics/timing.h"
#include "labyrinth/shared/resources.h"

namespace Labyrinth {

namespace {

enum {
	kFirstFetchLine = 48,
	kLastFetchLine = 240,
	kFetchStart = 11,
	kFetchEnd = 54,
	kSpriteY = 85,
	kSpriteRows = 21,
	kSpriteCheck = 55,
	kSpriteRelease = 15,
	kDelayCycles = 64209,
	kHoldRepeats = 20
};

static const byte kSpriteFetchMasks[] = {
	1, 1, 3, 3, 7, 6, 14, 12, 28, 24, 56, 48, 112, 96, 224, 192, 192, 128, 128};

} // namespace

StartupClock::StartupClock(uint phase) : _busCycle(phase), _entryCycle(phase),
										 _firstMatrixFetch(kFirstFetchLine * kNtscLineCycles), _enabledSprites(0), _spriteDmaMask(0) {
	if (phase / kNtscLineCycles > kFirstFetchLine)
		_firstMatrixFetch += kNtscFrameCycles;
}

void StartupClock::advance(uint count, bool reading) {
	while (count) {
		const uint phase = _busCycle % kNtscFrameCycles;
		const uint line = phase / kNtscLineCycles;
		uint column = phase % kNtscLineCycles;
		const bool fetchLine = _busCycle >= _firstMatrixFetch && line <= kLastFetchLine &&
							   line >= kFirstFetchLine && line % 8 == 0;
		if (!fetchLine && !_spriteDmaMask && (line != kSpriteY || !_enabledSprites)) {
			const uint span = MIN<uint>(count, kNtscLineCycles - column);
			_busCycle += span;
			count -= span;
			continue;
		}
		while (count && column < kNtscLineCycles) {
			if (line == kSpriteY && (column == kSpriteCheck || column == kSpriteCheck + 1))
				_spriteDmaMask |= _enabledSprites;
			if (line == kSpriteY + kSpriteRows && column == kSpriteRelease)
				_spriteDmaMask = 0;
			const uint slot = (column + kNtscLineCycles - kSpriteCheck) % kNtscLineCycles;
			const bool spriteFetch = slot < ARRAYSIZE(kSpriteFetchMasks) && (_spriteDmaMask & kSpriteFetchMasks[slot]);
			const bool matrixFetch = fetchLine && column >= kFetchStart && column < kFetchEnd;
			if (!reading || !(matrixFetch || spriteFetch))
				--count;
			++_busCycle;
			++column;
		}
	}
}

void StartupClock::read(uint count) { advance(count, true); }
void StartupClock::write(uint count) { advance(count, false); }

uint32 StartupClock::store() {
	read(3);
	const uint32 cycle = _busCycle - _entryCycle;
	write(1);
	return cycle;
}

void StartupClock::call() {
	read(3);
	write(2);
	read(1);
}

void StartupClock::delay() {
	call();
	read(kDelayCycles);
}

void StartupClock::hold() {
	call();
	read(2);
	store();
	for (uint left = kHoldRepeats; left; --left) {
		delay();
		decrementRam();
		branch(left > 1);
	}
	returnToCaller();
}

uint32 StartupClock::blank() {
	read(2);
	for (uint i = 0; i < 4; ++i)
		store();
	return store();
}

uint32 storeLoopCycles(uint size, uint firstAddressLow) {
	const uint storeAndCount = 33;
	const uint addressCarry = 5;
	const uint countBorrow = 4;
	return size * storeAndCount + ((firstAddressLow + size) / 256) * addressCarry + (size / 256) * countBorrow - 1;
}

uint32 titleSetupCycles(uint32 readCycles) {
	const uint configureVic = 7 * (2 + 4) + 4;
	const uint stopCiaTimer = 4 + 2 + 4;
	const uint selectVicBank = 4 + 2 + 2 + 4;
	const uint colorCells = 1024;
	const uint setCounter = 2 * (2 + 3);
	const uint colors = 2 * setCounter + colorCells * 2 + storeLoopCycles(kTitleMulticolorCells) +
			storeLoopCycles(colorCells - kTitleMulticolorCells, kTitleMulticolorCells % 256);
	const uint setStreamCursor = 5 * (2 + 3);
	const uint displayStore = 2 + 4 - 1;
	return configureVic + stopCiaTimer + selectVicBank + colors + 2 * setStreamCursor +
			storeLoopCycles(kScreenCells) + storeLoopCycles(kCharsetSize) + readCycles + displayStore;
}

uint32 titleDuration(uint phase) {
	StartupClock bus(phase);
	bus.write(1);
	for (uint i = 0; i < 6; ++i)
		bus.hold();
	return bus.blank();
}

} // namespace Labyrinth
