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

} // namespace Scripts

} // namespace Labyrinth
