#include "common/mutex.h"
#include "labyrinth/shared/sound/scene_sound.h"

namespace Labyrinth {
namespace Scripts {

void SceneSound::load(const Data &driver, const Data &music, TrackBank bank) {
	Common::StackLock lock(_mixer.mutex());
	if (_track)
		_track->stop(1, 0, 0);
	_track = &player();
	_track->load(driver, music, bank);
}

void SceneSound::control(byte start, byte mode, byte interval, byte shutdown) {
	Common::StackLock lock(_mixer.mutex());
	if (!_track)
		return;
	if (!start) {
		_track->stop(shutdown, mode, interval);
	} else if (_track->start(start - 1)) {
		_track->enable(mode, interval);
	}
}

void SceneSound::layer(bool audible, byte interval, byte fade) {
	Common::StackLock lock(_mixer.mutex());
	if (!_track)
		return;
	if (audible)
		_track->enable(interval ? fade : 0, interval);
	else
		_track->stop(0, 0xff, interval);
}

void SceneSound::request(byte effect) {
	Common::StackLock lock(_mixer.mutex());
	if (_track)
		_track->request(effect);
}

bool SceneSound::playing() const {
	Common::StackLock lock(_mixer.mutex());
	return _track && _track->valid() && _track->playing();
}

bool SceneSound::activeEffect() const {
	Common::StackLock lock(_mixer.mutex());
	return _track && _track->valid() && _track->effectActive();
}

bool SceneSound::valid() const {
	Common::StackLock lock(_mixer.mutex());
	return !_track || _track->valid();
}

}
}
