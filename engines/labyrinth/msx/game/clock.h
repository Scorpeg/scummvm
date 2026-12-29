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

#ifndef LABYRINTH_MSX_CLOCK_H
#define LABYRINTH_MSX_CLOCK_H

#include "labyrinth/msx/game/wheels.h"

namespace Labyrinth {

namespace MSX2 {

struct Countdown {
	enum Digit { kHourTens, kHourUnits, kMinuteTens, kMinuteUnits, kSecondTens, kSecondUnits, kDigits };
	byte digits[kDigits] = {1, 3};
	byte lastSecond = 0;
	byte overrideCode = 0;

	void sample(byte clock);
	void subtractHour();
	bool empty() const;
};

class Polling {
public:
	virtual ~Polling() {}

	virtual bool stopped() const { return false; }
	virtual void readControls(ControlSample &sample) = 0;
	virtual void waitCycles(uint cycles) = 0;
	virtual void showFrame() {}
	void delayInner(byte count);
	void delayPeach();
	void delayMiddle(byte count);
	void delayOuter(byte count);
	byte pollSkipInput();
	void waitOrSkip();
	Controls _controls;
	bool _captureEnabled = true;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
