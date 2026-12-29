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

} // namespace Scripts

} // namespace Labyrinth

#endif
