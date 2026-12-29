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

#include "labyrinth/c64/sound/sid.h"

#include "audio/sid.h"

#include "common/func.h"

#include "labyrinth/shared/startup.h"

namespace Labyrinth {

C64Sound::~C64Sound() {
	if (_sid) {
		_sid->stop();
		delete _sid;
	}
}

bool C64Sound::open(uint sampleRate) {
	if (!sampleRate)
		return false;
	_sid = SID::Config::create(SID::Config::kSidNTSC);
	if (!_sid || !_sid->init()) {
		delete _sid;
		_sid = nullptr;
		return false;
	}
	flushWrites();
	_sid->start(new Common::Functor0Mem<void, C64Sound>(this, &C64Sound::drainRegisters), sampleRate);
	return true;
}

bool C64Sound::restart(ResidentImage &image, ResidentVideo &video) {
	Common::StackLock lock(_mutex);
	_loopSongAddress = 0;
	return startResident(image, video, _score);
}

bool C64Sound::startSong(const Bytes &overlay, uint16 base, uint16 song, bool loop) {
	Common::StackLock lock(_mutex);
	_loopSongAddress = loop ? song : 0;
	if (loop) {
		_loopOverlay = overlay;
		_loopLoadAddress = base;
	}
	_scoreOk = _score.startSong(overlay, base, song);
	return _scoreOk;
}

bool C64Sound::startResidentSong() {
	Common::StackLock lock(_mutex);
	_loopSongAddress = 0;
	_scoreOk = _score.startDefaultSong();
	return _scoreOk;
}

void C64Sound::stopSong() {
	Common::StackLock lock(_mutex);
	_loopSongAddress = 0;
	_score.stopSong();
}

void C64Sound::playPitchedEffect(byte tone, byte id, byte offset) {
	Common::StackLock lock(_mutex);
	_score.playPitchedEffect(tone, id, offset);
}

void C64Sound::playEffect(byte id) {
	Common::StackLock lock(_mutex);
	_score.playEffect(id);
}

byte C64Sound::playSpeechEffect(byte id) {
	Common::StackLock lock(_mutex);
	return _score.playEffect(id);
}

void C64Sound::tickFrame() {
	Common::StackLock lock(_mutex);
	if (_loopSongAddress && !_score.playing())
		_score.startSong(_loopOverlay, _loopLoadAddress, _loopSongAddress);
	_scoreOk = _score.tick();
	if (!_scoreOk)
		_loopSongAddress = 0;
	if (!_sid)
		_score._sidWrites.clear();
}

SongState C64Sound::songState() {
	Common::StackLock lock(_mutex);
	if (!_scoreOk)
		return kSongError;
	return _score.songFinished() ? kSongFinished : kSongRunning;
}

void C64Sound::drainRegisters() {
	Common::StackLock lock(_mutex);
	flushWrites();
}

void C64Sound::flushWrites() {
	for (uint i = 0; i < _score._sidWrites.size(); i += 2)
		_sid->writeReg(_score._sidWrites[i], _score._sidWrites[i + 1]);
	_score._sidWrites.clear();
}

} // namespace Labyrinth
