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

}

Scripts::SceneSound *Scripts::createFm(Audio::Mixer &mixer) {
	return new PC88::FmOutput(mixer);
}

}
