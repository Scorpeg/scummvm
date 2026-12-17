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

#ifndef LABYRINTH_GAME_AUDIO_H
#define LABYRINTH_GAME_AUDIO_H

#include "common/mutex.h"

#include "labyrinth/sound.h"
#include "labyrinth/sound/c64/score.h"

namespace SID {
class SID;
}
namespace Labyrinth {

enum SongState {
	kSongRunning,
	kSongFinished,
	kSongError
};

class C64Sound : public ScoreOutput {
public:
	~C64Sound() override;
	bool open(uint sampleRate);
	bool restart(ResidentImage &image, ResidentVideo &video);
	bool startSong(const Bytes &overlay, uint16 base, uint16 song, bool loop = false) override;
	bool startResidentSong() override;
	void stopSong() override;
	void playPitchedEffect(byte tone, byte id, byte offset) override;
	void playEffect(byte id) override;
	byte playSpeechEffect(byte id) override;
	SongState songState();
	void tickFrame() override;

private:
	Common::Mutex _mutex;
	ResidentScore _score;
	bool _scoreOk = false;
	SID::SID *_sid = nullptr;
	Bytes _loopOverlay;
	uint16 _loopLoadAddress = 0, _loopSongAddress = 0;
	void flushWrites();
	void drainRegisters();
};

} // namespace Labyrinth

#endif
