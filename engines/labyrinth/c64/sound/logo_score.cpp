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

#include "common/endian.h"

#include "labyrinth/c64/graphics/startup_clock.h"
#include "labyrinth/shared/graphics/timing.h"
#include "labyrinth/c64/sound/logo_audio.h"

namespace Labyrinth {

namespace {

enum {
	kLeadPulseHigh = 6,
	kHarmonyPulseHigh = 4,
	kBassPulseHigh = 5
};

enum {
	kSawGate = 0x21,
	kSaw = 0x20,
	kChimeVolume = 0x8c,
	kChimePitchLow = 0x50,
	kChimePitchHigh = 0x68,
	kChimeAttackDecay = 0x03,
	kChimeSustainRelease = 0xd9,
	kChimeBassLow = 0xf8,
	kChimeBassHigh = 0x66,
	kTriangle = 0x10,
	kRingTriangleGate = 0x15,
	kTriangleGate = 0x11,
	kRingTriangle = 0x14,
	kSweepAttackDecay = 0xc6,
	kLeadSustainRelease = 0xf2,
	kBackingSustainRelease = 0xd2,
	kSweepPulseLow = 0xff
};

enum {
	kLowPitches = kPrgHeaderSize + 0x4cc6 - kLogoBase,
	kHighPitches = kLowPitches + 3,
	kLeadFreq = 0,
	kHarmonyFreq = 7,
	kBassFreq = 14,
	kPulseLow = 2,
	kPulseHigh = 3,
	kControl = 4,
	kAttackDecay = 5,
	kSustainRelease = 6,
	kModeVolume = 24,
	kPitchDecrement = 2,
	kSweepLowLimit = 0x47,
	kSweepHighLimit = 5,
	kPitchDelayCycles = 757
};

} // namespace

void LogoScore::emit(StartupClock &bus, byte reg, byte value) {
	_writes.push_back({_displayStart + bus.store(), reg, value});
}

void LogoScore::sweep(StartupClock &bus, uint16 lead, uint16 harmony) {
	bus.call();
	bus.read(2);
	emit(bus, kModeVolume, 15);
	auto writePitches = [&]() {
		bus.read(4);
		emit(bus, kLeadFreq, byte(lead));
		bus.read(4);
		emit(bus, kLeadFreq + 1, byte(lead >> 8));
		bus.read(4);
		emit(bus, kHarmonyFreq, byte(harmony));
		bus.read(4);
		emit(bus, kHarmonyFreq + 1, byte(harmony >> 8));
	};
	writePitches();
	bus.read(2);
	for (byte reg : {kBassFreq + kControl, kLeadFreq + kControl, kHarmonyFreq + kControl})
		emit(bus, reg, kSawGate);
	auto decrementPitch = [&](uint16 &pitch) {
		bus.read(4 + 2 + 2);
		bus.store();
		const bool borrow = byte(pitch) < kPitchDecrement;
		bus.branch(!borrow);
		if (borrow)
			bus.decrementRam();
		pitch -= kPitchDecrement;
	};
	for (;;) {
		writePitches();
		bus.call();
		bus.read(kPitchDelayCycles);
		decrementPitch(lead);
		decrementPitch(harmony);
		bus.read(2);
		const bool lowReached = byte(harmony) < kSweepLowLimit;
		bus.branch(lowReached);
		if (!lowReached) {
			bus.jump();
			continue;
		}
		bus.read(4 + 2);
		const bool highReached = (harmony >> 8) < kSweepHighLimit;
		bus.branch(highReached);
		if (highReached)
			break;
		bus.jump();
	}
	bus.hold();
	bus.read(2);
	for (byte reg : {kLeadFreq + kControl, kHarmonyFreq + kControl, kBassFreq + kControl})
		emit(bus, reg, kSaw);
	bus.returnToCaller();
}

void LogoScore::chime(StartupClock &bus) {
	bus.call();
	auto writeRegister = [&](byte value, byte reg) {
		bus.read(2);
		emit(bus, reg, value);
	};
	auto writeRegisterPair = [&](byte value, byte first, byte second) {
		writeRegister(value, first);
		emit(bus, second, value);
	};
	writeRegister(kChimeVolume, kModeVolume);
	writeRegisterPair(kChimePitchLow, kLeadFreq, kHarmonyFreq);
	writeRegisterPair(kChimePitchHigh, kLeadFreq + 1, kHarmonyFreq + 1);
	writeRegisterPair(kChimeAttackDecay, kLeadFreq + kAttackDecay, kHarmonyFreq + kAttackDecay);
	writeRegisterPair(kChimeSustainRelease, kLeadFreq + kSustainRelease, kHarmonyFreq + kSustainRelease);
	writeRegister(kChimeBassLow, kBassFreq);
	writeRegister(kChimeBassHigh, kBassFreq + 1);
	writeRegister(kTriangle, kBassFreq + kControl);
	writeRegisterPair(0, kBassFreq + kAttackDecay, kBassFreq + kSustainRelease);
	writeRegister(kRingTriangleGate, kLeadFreq + kControl);
	writeRegister(kTriangleGate, kHarmonyFreq + kControl);
	bus.delay();
	writeRegister(kRingTriangle, kLeadFreq + kControl);
	writeRegister(kTriangle, kHarmonyFreq + kControl);
	byte mask = 1;
	for (uint index = 1; index <= 8; ++index) {
		bus.call();
		bus.read(2 + 4 + 2);
		mask <<= 1;
		bus.store();
		_spriteStarts[index] = _displayStart + bus.store();
		bus.enableSprites(mask);
		bus.returnToCaller();
		bus.delay();
	}
	bus.returnToCaller();
}

void LogoScore::prepare(uint16 bass, uint32 bitmapReadCycles) {
	uint32 cycle = 0;
	auto scheduleSidWrite = [&](uint loadCycles, byte reg, byte value) {
		cycle += loadCycles + 4;
		_writes.push_back({cycle - 1, reg, value});
	};
	const uint loadImmediate = 2;
	const uint loadAbsolute = 4;
	const uint fourVicStores = loadImmediate + 4 * 4;
	scheduleSidWrite(loadImmediate, kLeadFreq + kAttackDecay, kSweepAttackDecay);
	scheduleSidWrite(loadImmediate, kModeVolume, 3);
	scheduleSidWrite(loadImmediate, kHarmonyFreq + kAttackDecay, kSweepAttackDecay);
	cycle += 2 * fourVicStores;
	scheduleSidWrite(loadImmediate, kLeadFreq + kPulseLow, kSweepPulseLow);
	scheduleSidWrite(0, kHarmonyFreq + kPulseLow, kSweepPulseLow);
	scheduleSidWrite(0, kBassFreq + kPulseLow, kSweepPulseLow);
	scheduleSidWrite(loadImmediate, kLeadFreq + kPulseHigh, kLeadPulseHigh);
	scheduleSidWrite(loadImmediate, kHarmonyFreq + kPulseHigh, kHarmonyPulseHigh);
	scheduleSidWrite(loadImmediate, kBassFreq + kPulseHigh, kBassPulseHigh);
	scheduleSidWrite(loadImmediate, kBassFreq + kAttackDecay, kSweepAttackDecay);
	scheduleSidWrite(loadImmediate, kLeadFreq + kSustainRelease, kLeadSustainRelease);
	scheduleSidWrite(loadImmediate, kBassFreq + kSustainRelease, kBackingSustainRelease);
	scheduleSidWrite(loadImmediate, kHarmonyFreq + kSustainRelease, kBackingSustainRelease);
	cycle += fourVicStores;
	scheduleSidWrite(loadAbsolute, kBassFreq, byte(bass));
	scheduleSidWrite(loadAbsolute, kBassFreq + 1, byte(bass >> 8));
	const uint setVic = loadImmediate + 4;
	cycle += 2 * setVic;
	_borderStart = cycle - 1;
	const uint stopCiaTimer = 4 + 2 + 4;
	const uint selectVicBank = 4 + 3 + 2 + 4;
	cycle += 3 * setVic + stopCiaTimer + selectVicBank + loadImmediate + 2 * 4;
	scheduleSidWrite(loadImmediate, kModeVolume, 7);
	cycle += 2 * setVic + loadImmediate + 8 * 4 + 2 * fourVicStores;
	const uint copySpritePointers = 2 + 8 * (4 + 5 + 2 + 3) - 1;
	const uint setCounter = 2 * (2 + 3);
	const uint fillCells = setCounter + kScreenCells * loadImmediate + storeLoopCycles(kScreenCells);
	const uint colorLoopPageCross = kScreenCells - 1;
	cycle += copySpritePointers + 2 * fillCells + colorLoopPageCross;
	const uint setBitmapCursor = 5 * (2 + 3);
	cycle += setBitmapCursor + bitmapReadCycles + storeLoopCycles(kLogoBitmapSize);
	_displayStart = cycle + setVic - 1;
}

bool LogoScore::load(const Bytes &prg, uint entryPhase, uint32 bitmapReadCycles) {
	_writes.clear();
	_duration = _borderStart = _displayStart = 0;
	memset(_spriteStarts, 0, sizeof(_spriteStarts));
	if (prg.size() < kHighPitches + 3 || READ_LE_UINT16(prg.data()) != kLogoBase)
		return false;
	const uint16 lead = prg[kLowPitches] | (prg[kHighPitches] << 8);
	const uint16 harmony = prg[kLowPitches + 1] | (prg[kHighPitches + 1] << 8);
	const uint16 bass = prg[kLowPitches + 2] | (prg[kHighPitches + 2] << 8);
	prepare(bass, bitmapReadCycles);
	StartupClock bus((entryPhase + _displayStart) % kNtscFrameCycles);
	bus.write(1);
	sweep(bus, lead, harmony);
	bus.read(2);
	_spriteStarts[0] = _displayStart + bus.store();
	bus.enableSprites(1);
	bus.store();
	chime(bus);
	bus.hold();
	bus.hold();
	_duration = _displayStart + bus.blank();
	return true;
}

} // namespace Labyrinth
