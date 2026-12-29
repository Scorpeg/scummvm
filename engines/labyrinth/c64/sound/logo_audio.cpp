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

#include "labyrinth/c64/sound/logo_audio.h"

#include "audio/sid.h"

#include "common/func.h"

#include "labyrinth/shared/graphics/timing.h"

namespace Labyrinth {

LogoSound::LogoSound(const LogoScore &score) : _sid(nullptr), _sampleCount(0), _sampleRate(0), _score(score), _nextWrite(0) {}

LogoSound::~LogoSound() {
	if (_sid) {
		_sid->stop();
		delete _sid;
	}
}

bool LogoSound::start(uint32 sampleRate) {
	if (!sampleRate || _sid)
		return false;
	_sid = SID::Config::create(SID::Config::kSidNTSC);
	if (!_sid)
		return false;
	if (!_sid->init()) {
		delete _sid;
		_sid = nullptr;
		return false;
	}
	_sampleRate = sampleRate;
	const Common::Array<TimedSidWrite> &writes = _score.writes();
	while (_nextWrite < writes.size() && !writes[_nextWrite].cycle) {
		const TimedSidWrite &write = writes[_nextWrite++];
		_sid->writeReg(write.reg, write.value);
	}
	_sid->start(new Common::Functor0Mem<void, LogoSound>(this, &LogoSound::tick), sampleRate);
	return true;
}

void LogoSound::tick() {
	const uint64 cycles = _sampleCount++ * kNtscClock / _sampleRate;
	const Common::Array<TimedSidWrite> &writes = _score.writes();
	while (_nextWrite < writes.size() && writes[_nextWrite].cycle <= cycles) {
		const TimedSidWrite &write = writes[_nextWrite++];
		_sid->writeReg(write.reg, write.value);
	}
}

} // namespace Labyrinth
