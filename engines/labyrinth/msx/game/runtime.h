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

#ifndef LABYRINTH_MSX_RUNTIME_H
#define LABYRINTH_MSX_RUNTIME_H

#include "labyrinth/msx/game/input.h"
#include "labyrinth/msx/game/room.h"

class OSystem;

namespace Labyrinth {

namespace MSX2 {

class FrameClock {
public:
	enum { kCyclesPerFrame = 228 * 262, kCyclesPerSecond = 3579545 };

	uint untilFrame() const { return kCyclesPerFrame - _phase; }
	uint advance(uint cycles);
	uint cyclesForMillis(uint ms) const { return (ms * kCyclesPerSecond - _remainder + 999) / 1000; }
	byte secondsDigit() const { return _seconds; }

private:
	uint _phase = 0;
	uint _remainder = 0;
	uint _elapsed = 0;
	byte _seconds = 0;
};

class Runtime : public Polling {
public:
	Runtime(OSystem &system, Pages &pages, Adventure &game, Music &music, PsgOutput &sound);
	void readControls(ControlSample &sample) override;
	void clearInput() { _input = Input(); }
	void waitCycles(uint cycles) override;
	bool stopped() const override { return _stopped || _interrupted; }

	void interrupt() { _interrupted = true; }

	bool valid() const { return _valid; }

	byte secondsDigit() const { return _clock.secondsDigit(); }
	void present();
	void showFrame() override;
	void waitForUpdate();
	void resume();

private:
	void pump();

	OSystem &_system;
	Pages &_pages;
	Adventure &_game;
	Music &_music;
	PsgOutput &_sound;
	FrameClock _clock;
	Input _input;
	Common::Array<byte> _pixels;
	uint32 _deadline;
	uint32 _lastUpdate = 0;
	bool _interrupted = false;
	bool _stopped = false;
	bool _valid = true;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
