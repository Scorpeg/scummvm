#ifndef LABYRINTH_SCRIPT_SOUND_H
#define LABYRINTH_SCRIPT_SOUND_H

#include "audio/mixer.h"
#include "labyrinth/shared/sound/track_player.h"

namespace Labyrinth {
namespace Scripts {

class SceneSound : public SoundPort {
public:
	explicit SceneSound(Audio::Mixer &mixer) : _mixer(mixer) {}
	~SceneSound() override = default;
	virtual bool open() = 0;
	virtual void beep(bool enabled) {}
	virtual void service() = 0;
	void load(const Data &driver, const Data &music, TrackBank bank);
	void control(byte start, byte mode, byte interval, byte shutdown);
	void layer(bool audible, byte interval, byte fade = 0xff);
	void request(byte effect);
	bool playing() const;
	bool activeEffect() const;
	bool valid() const;

protected:
	Audio::Mixer &_mixer;
	virtual TrackPlayer &player() = 0;
	TrackPlayer *_track = nullptr;
};

SceneSound *createFm(Audio::Mixer &mixer);
SceneSound *createPsg(Audio::Mixer &mixer, bool timer);

}
}

#endif
