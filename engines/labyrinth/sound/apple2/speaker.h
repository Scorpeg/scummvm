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

#include "audio/mixer.h"
#include "labyrinth/sound.h"

namespace Labyrinth {

class AppleSpeaker : public ScoreOutput {
public:
	~AppleSpeaker() override;
	bool open(Audio::Mixer *mixer, const Bytes &resident);
	void playEffect(byte id) override;
	void playDirectEffect(byte id) override;
	void dispatchPending();
	void clearPending() { _pending = 0; }
	bool effectPlaying() const;
	bool startSong(const Bytes &overlay, uint16 base, uint16 song, bool loop = false) override;
	bool startResidentSong() override { return true; }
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
	bool _music = false;
	Common::Array<uint32> _edges;
	uint32 _cycle = 0;
	byte _pending = 0;
	byte _noise = 0;
	byte _parity = 0;

	void toggle() { _edges.push_back(_cycle); }
	void sample(byte first, byte second, byte count, bool paired);
	void pattern(uint offset, byte length, byte count, bool paired = false);
	void noise(byte count);
	void sweep(byte pitch);
	void submit();
};

} // namespace Labyrinth

#endif
