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

#ifndef LABYRINTH_APPLE_SPEAKER_H
#define LABYRINTH_APPLE_SPEAKER_H

#include "audio/audiostream.h"
#include "audio/mixer.h"
#include "common/mutex.h"
#include "labyrinth/shared/sound.h"

namespace Labyrinth {

class ApplePlayback : public Audio::AudioStream {
public:
	ApplePlayback(uint rate, uint32 cycles, const Common::Array<uint32> &polls);
	int getRate() const override { return _rate; }
	bool isStereo() const override { return false; }
	int readBuffer(int16 *buffer, int count) override;
	bool endOfData() const override;
	void interrupt(bool button = false);
	void releaseButton();
	bool resume();
	int16 *samples() { return _samples.data(); }

private:
	uint toSample(uint32 cycles) const;
	mutable Common::Mutex _mutex;
	Common::Array<int16> _samples;
	Common::Array<uint> _polls;
	uint _rate;
	uint _position = 0;
	uint _end;
	bool _keyPending = false;
	bool _buttonPending = false;
};

class AppleSpeaker : public ScoreOutput {
public:
	~AppleSpeaker() override;
	bool open(Audio::Mixer *mixer, const Bytes &resident);
	void playEffect(byte id) override;
	void playDirectEffect(byte id) override;
	void dispatchPending();
	uint32 elapsedCycles() const { return _cycle; }
	void clearPending() override {
		_pending = 0;
		_ready = false;
	}
	void finishRefresh() override { _ready = _pending != 0; }
	bool readyToPlay() const { return _ready; }
	uint64 consumeEffectTime(uint64 &cycles);
	bool startSong(const Bytes &overlay, uint16 base, uint16 song, bool loop = false) override;
	bool startResidentSong() override { return true; }
	void interruptSong();
	void setSlotButton(bool down);
	bool resumeSlotSong(const Bytes &slots);
	void toggleMute() override { _muted = !_muted; }
	bool muted() const { return _muted; }
	const Common::Array<uint32> &polls() const { return _polls; }
	void stopSong() override;
	SongState songState() override;
	void playPitchedEffect(byte tone, byte id, byte offset) override;
	bool playScore(const Bytes &source, uint start, bool slots = false);
	void loadRoom(char suffix, const Bytes &program);
	void note(byte first, byte second, byte duration);
	void reset();
	const Common::Array<uint32> &edges() const { return _edges; }

private:
	Audio::Mixer *_mixer = nullptr;
	Audio::SoundHandle _handle;
	Bytes _resident;
	Bytes _score;
	Bytes _periods;
	Bytes _tail;
	Common::Array<uint32> _polls;
	Common::ScopedPtr<ApplePlayback> _playback;
	Common::ScopedPtr<Audio::QueuingAudioStream> _effects;
	uint64 _effectTime = 0;
	uint32 _timeCarry = 0;
	bool _music = false;
	bool _muted = false;
	Common::Array<uint32> _edges;
	uint32 _cycle = 0;
	byte _pending = 0;
	bool _ready = false;
	byte _noise = 0;
	byte _parity = 0;

	void dispatchEffect(byte id, bool queued);
	void toggle() { _edges.push_back(_cycle); }
	void sample(byte first, byte second, byte count, bool paired);
	void pattern(uint offset, byte length, byte count, bool paired = false);
	void noise(byte count);
	void sweep(byte pitch);
	void submit(bool music = false);
	void startPlayback();
	void stopPlayback();
};

} // namespace Labyrinth

#endif
