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

#include "labyrinth/game_audio.h"

#include "audio/sid.h"

#include "common/func.h"

#include "labyrinth/startup.h"

namespace Labyrinth {

GameAudio::~GameAudio() {
	if (_sid) {
		_sid->stop();
		delete _sid;
	}
}

bool GameAudio::open(uint sampleRate) {
	if (!sampleRate)
		return false;
	_sid = SID::Config::create(SID::Config::kSidNTSC);
	if (!_sid || !_sid->init()) {
		delete _sid;
		_sid = nullptr;
		return false;
	}
	flushWrites();
	_sid->start(new Common::Functor0Mem<void, GameAudio>(this, &GameAudio::drainRegisters), sampleRate);
	return true;
}

bool GameAudio::restart(ResidentImage &image, ResidentVideo &video) {
	Common::StackLock lock(_mutex);
	_loopSongAddress = 0;
	return startResident(image, video, _score);
}

bool GameAudio::startSong(const Bytes &overlay, uint16 base, uint16 song, bool loop) {
	Common::StackLock lock(_mutex);
	_loopSongAddress = loop ? song : 0;
	if (loop) {
		_loopOverlay = overlay;
		_loopLoadAddress = base;
	}
	_scoreOk = _score.startSong(overlay, base, song);
	return _scoreOk;
}

bool GameAudio::startResidentSong() {
	Common::StackLock lock(_mutex);
	_loopSongAddress = 0;
	_scoreOk = _score.startDefaultSong();
	return _scoreOk;
}

void GameAudio::stopSong() {
	Common::StackLock lock(_mutex);
	_loopSongAddress = 0;
	_score.stopSong();
}

void GameAudio::playPitchedEffect(byte tone, byte id, byte offset) {
	Common::StackLock lock(_mutex);
	_score.playPitchedEffect(tone, id, offset);
}

void GameAudio::playEffect(byte id) {
	Common::StackLock lock(_mutex);
	_score.playEffect(id);
}

byte GameAudio::playSpeechEffect(byte id) {
	Common::StackLock lock(_mutex);
	return _score.playEffect(id);
}

void GameAudio::tickFrame() {
	Common::StackLock lock(_mutex);
	if (_loopSongAddress && !_score.playing())
		_score.startSong(_loopOverlay, _loopLoadAddress, _loopSongAddress);
	_scoreOk = _score.tick();
	if (!_scoreOk)
		_loopSongAddress = 0;
	if (!_sid)
		_score.sidWrites.clear();
}

SongState GameAudio::songState() {
	Common::StackLock lock(_mutex);
	if (!_scoreOk)
		return kSongError;
	return _score.songFinished() ? kSongFinished : kSongRunning;
}

void GameAudio::drainRegisters() {
	Common::StackLock lock(_mutex);
	flushWrites();
}

void GameAudio::flushWrites() {
	for (uint i = 0; i < _score.sidWrites.size(); i += 2)
		_sid->writeReg(_score.sidWrites[i], _score.sidWrites[i + 1]);
	_score.sidWrites.clear();
}

} // namespace Labyrinth
