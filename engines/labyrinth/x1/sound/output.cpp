#include "audio/softsynth/ay8912.h"
#include "common/mutex.h"
#include "common/util.h"
#include "labyrinth/shared/sound/scene_sound.h"
#include "labyrinth/x1/sound/track.h"

namespace Labyrinth {
namespace X1 {

namespace {

enum {
	kCrystal = 16000000,
	kCpuClock = kCrystal / 4,
	kPsgClock = kCrystal / 8,
	kToneRate = kPsgClock / 8,
	kTimerPeriod = 8192,
	kBatchSize = 256
};

}

class PsgOutput : public Scripts::SceneSound, public Audio::AudioStream {
public:
	PsgOutput(Audio::Mixer &mixer, bool timer) :
		SceneSound(mixer), _chip(kToneRate, kPsgClock), _score(*this), _timer(timer), _rate(mixer.getOutputRate()) {}

	~PsgOutput() override { _mixer.stopHandle(_handle); }
	bool open() override;
	void service() override;
	void output(byte reg, byte value) override { _chip.setReg(reg, value); }
	int readBuffer(int16 *buffer, int count) override;
	bool isStereo() const override { return false; }
	bool endOfData() const override { return false; }
	int getRate() const override { return _rate; }

private:
	Audio::SoundHandle _handle;
	Audio::AY8912Stream _chip;
	PsgPlayer _score;
	const bool _timer;
	const uint _rate;
	uint _phase = 0;
	uint64 _counter = 0;
	int16 _last = 0;

	Scripts::TrackPlayer &player() override { return _score; }
};

bool PsgOutput::open() {
	if (!_rate)
		return false;
	_mixer.playStream(Audio::Mixer::kMusicSoundType, &_handle, this, -1,
	                  Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::NO);
	return _mixer.isSoundHandleActive(_handle);
}

void PsgOutput::service() {
	if (!_timer) {
		Common::StackLock lock(_mixer.mutex());
		if (_score.valid())
			_score.tick();
	}
}

int PsgOutput::readBuffer(int16 *buffer, int count) {
	const uint64 period = (uint64)_rate * kTimerPeriod;
	int16 samples[kBatchSize * 2];
	int dest = 0;
	while (dest < count) {
		uint frames = MIN<uint>(count - dest, ((uint64)(kBatchSize + 1) * _rate - _phase - 1) / kToneRate);
		if (_timer)
			frames = MIN<uint>(frames, (period - _counter + kCpuClock - 1) / kCpuClock);
		const uint batch = (frames * kToneRate + _phase) / _rate;
		_chip.readBuffer(samples, 2 * batch);
		uint pos = 0;
		for (uint i = 0; i < frames; ++i) {
			_phase += kToneRate;
			const uint start = pos;
			int sum = 0;
			while (_phase >= _rate) {
				_phase -= _rate;
				sum += samples[pos * 2] + samples[pos * 2 + 1];
				++pos;
			}
			if (start != pos)
				_last = sum / (2 * (int)(pos - start));
			buffer[dest++] = _last;
		}
		if (_timer) {
			_counter += (uint64)frames * kCpuClock;
			if (_counter >= period) {
				_counter -= period;
				if (_score.valid() && _score.clocked())
					_score.tick();
			}
		}
	}
	return count;
}

}

Scripts::SceneSound *Scripts::createPsg(Audio::Mixer &mixer, bool timer) {
	return new X1::PsgOutput(mixer, timer);
}

}
