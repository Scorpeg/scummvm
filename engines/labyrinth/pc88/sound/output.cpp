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

#include "audio/softsynth/fmtowns_pc98/towns_pc98_fmsynth.h"
#include "audio/softsynth/pcspk.h"
#include "labyrinth/pc88/sound/track.h"
#include "labyrinth/shared/sound/scene_sound.h"

namespace Labyrinth {

namespace PC88 {

class FmOutput : public Scripts::SceneSound, public TownsPC98_FmSynth {
public:
	explicit FmOutput(Audio::Mixer &mixer) :
		SceneSound(mixer), TownsPC98_FmSynth(&mixer, kType26), _beeper(mixer.getOutputRate()), _score(*this) {}

	~FmOutput() override {
		SceneSound::_mixer.stopHandle(_handle);
		deinit();
	}

	bool open() override {
		if (!init())
			return false;
		TownsPC98_FmSynth::reset();
		SceneSound::_mixer.playStream(Audio::Mixer::kSFXSoundType, &_handle, &_beeper, -1,
									  Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::NO, true);
		return SceneSound::_mixer.isSoundHandleActive(_handle);
	}

	void service() override {}

	void beep(bool enabled) override {
		if (enabled)
			_beeper.play(Audio::PCSpeaker::kWaveFormSquare, kBeeperHz, -1);
		else
			_beeper.stop();
	}

	void output(byte reg, byte value) override { writeReg(0, reg, value); }

private:
	enum { kBeeperHz = 2400 };
	Audio::SoundHandle _handle;
	Audio::PCSpeakerStream _beeper;
	FmPlayer _score;

	Scripts::TrackPlayer &player() override { return _score; }

	void timerCallbackA() override {}

	void timerCallbackB() override {
		if (_score.valid())
			_score.tick();
	}
};

} // namespace PC88

Scripts::SceneSound *Scripts::createFm(Audio::Mixer &mixer) {
	return new PC88::FmOutput(mixer);
}

} // namespace Labyrinth
