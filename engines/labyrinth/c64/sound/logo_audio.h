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

#ifndef LABYRINTH_LOGO_AUDIO_H
#define LABYRINTH_LOGO_AUDIO_H

#include "labyrinth/shared/resources.h"

namespace SID {

class SID;

} // namespace SID

namespace Labyrinth {

class StartupClock;

struct TimedSidWrite {
	uint32 cycle;
	byte reg;
	byte value;
};

class LogoScore {
public:
	bool load(const Bytes &prg, uint entryPhase, uint32 bitmapReadCycles);
	uint32 borderStart() const { return _borderStart; }

	uint32 displayStart() const { return _displayStart; }

	const Common::Array<TimedSidWrite> &writes() const { return _writes; }

	uint32 spriteStart(uint index) const { return _spriteStarts[index]; }

	uint32 duration() const { return _duration; }

private:
	void prepare(uint16 bass, uint32 bitmapReadCycles);
	void emit(StartupClock &bus, byte reg, byte value);
	void sweep(StartupClock &bus, uint16 lead, uint16 harmony);
	void chime(StartupClock &bus);
	Common::Array<TimedSidWrite> _writes;
	uint32 _spriteStarts[9] = {};
	uint32 _borderStart = 0;
	uint32 _displayStart = 0;
	uint32 _duration = 0;
};

class LogoSound {
public:
	explicit LogoSound(const LogoScore &score);
	~LogoSound();
	bool start(uint32 sampleRate);

private:
	void tick();
	SID::SID *_sid;
	uint64 _sampleCount;
	uint32 _sampleRate;
	const LogoScore &_score;
	uint _nextWrite;
};

} // namespace Labyrinth

#endif
