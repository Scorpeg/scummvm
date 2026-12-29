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

#include "labyrinth/msx/game/clock.h"

namespace Labyrinth {

namespace MSX2 {

void Countdown::sample(byte clock) {
	const byte second = clock & 15;
	if (second == lastSecond)
		return;
	lastSecond = second;
	for (int i = kSecondUnits; i >= kHourTens; --i) {
		if (digits[i]) {
			--digits[i];
			return;
		}
		if (i != kHourTens)
			digits[i] = i == kMinuteTens || i == kSecondTens ? 5 : 9;
	}
	overrideCode = 0xff;
}

void Countdown::subtractHour() {
	if (digits[kHourUnits]) {
		--digits[kHourUnits];
	} else if (digits[kHourTens]) {
		--digits[kHourTens];
		digits[kHourUnits] = 9;
	} else {
		digits[kMinuteTens] = digits[kMinuteUnits] = 0;
	}
}

bool Countdown::empty() const {
	for (byte digit : digits)
		if (digit)
			return false;
	return true;
}

namespace {

enum {
	kCompare = 8,
	kNoOp = 5,
	kCallCycles = 18,
	kReturnCycles = 11,
	kLoadByte = 8,
	kDecrement = 5,
	kBranch = 13,
	kLoop = 14,
	kLastSaving = 5,
	kVectorJump = 11,
	kPush = 12,
	kPop = 11,
	kInnerCount = 99,
	kMiddleCount = 100,
	kPeachGroups = 32,
	kPeachCount = 128,
	kCounterWrap = 256
};

uint passes(byte count) {
	return count ? uint(count) : uint(kCounterWrap);
}

uint innerCycles(byte count) {
	return kCallCycles + passes(count) * (kCompare + 5 * kNoOp + kLoop) - kLastSaving + kReturnCycles;
}

uint middleCycles(byte count) {
	const uint group = 4 * kNoOp + kLoadByte + innerCycles(kInnerCount) + kDecrement + kBranch;
	return kCallCycles + passes(count) * group - kLastSaving + kReturnCycles;
}

} // namespace

void Polling::delayInner(byte count) {
	waitCycles(innerCycles(count));
}

void Polling::delayMiddle(byte count) {
	waitCycles(middleCycles(count));
}

void Polling::delayOuter(byte count) {
	const uint group = kLoadByte + middleCycles(kMiddleCount) + kDecrement + kBranch;
	waitCycles(kCallCycles + passes(count) * group - kLastSaving + kReturnCycles);
}

void Polling::delayPeach() {
	const uint loop = kPush + kLoadByte + kPop + kLoop;
	const uint pass = loop + kVectorJump + innerCycles(kPeachCount);
	const uint group = loop + kPeachCount * pass - kLastSaving;
	waitCycles(kLoadByte + kPeachGroups * group - kLastSaving);
}

byte Polling::pollSkipInput() {
	ControlSample sample;
	readControls(sample);
	_controls.poll(sample);
	return _controls.skipKey();
}

void Polling::waitOrSkip() {
	for (uint group = 0; group < 32; ++group) {
		for (uint poll = 0; poll < 32; ++poll) {
			if (pollSkipInput() || stopped())
				return;
			delayInner(32);
		}
	}
}

} // namespace MSX2

} // namespace Labyrinth
