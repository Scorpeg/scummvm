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

#ifndef LABYRINTH_SCRIPT_TRACK_H
#define LABYRINTH_SCRIPT_TRACK_H

#include "labyrinth/shared/loaders/scene_data.h"

namespace Labyrinth {

namespace Scripts {

struct SoundPort {
	virtual ~SoundPort() = default;
	virtual void output(byte reg, byte value) = 0;
};

enum TrackBank { kOrdinary, kFinal, kResident };

struct SoundTables {
	uint16 base;
	uint16 directory;
	uint16 pitch;
	uint16 voices;
	uint16 effects;
	uint16 levels;
};

class TrackPlayer {
public:
	TrackPlayer(SoundPort &port, bool psg);
	virtual ~TrackPlayer() = default;

	void load(const Data &driver, const Data &music, TrackBank bank);
	bool start(byte row);
	void enable(byte fade, byte interval);
	void stop(byte shutdown, byte fade, byte interval);
	void request(byte effect) { _effect = effect; }
	bool tick();
	bool playing() const { return _playing; }

	bool clocked() const { return _clocked; }

	bool valid() const { return _valid; }

	bool effectActive() const { return _effect != kIdle; }

protected:
	enum { kIdle = 0xff, kChannels = 3, kMaxLevel = 15, kMixer = 7 };

	struct Channel {
		byte duration = 0;
		byte octave = 0;
		byte remaining = 0;
		bool tied = false;
		byte algorithm = 0;
		byte level = 0;
		bool active = false;
		byte loop = 0;
		byte amplitude = 0;
		byte delay = 0;
		byte phase = kIdle;
		byte envelope[6] = {};
		uint16 resume = 0;
		uint16 cursor = 0;
	};

	SoundPort &_port;
	Channel _channels[kChannels];
	SoundTables _tables = {};
	byte _up = 0;
	byte _down = 0;
	byte _limit = 0;
	TrackBank _bank = kOrdinary;

	byte lookup(uint address);
	uint16 pointer(uint address);
	virtual SoundTables selectTables(TrackBank bank) const = 0;
	virtual void reset() = 0;
	virtual void keyOff() = 0;
	virtual void event(uint index, byte pitch) = 0;
	virtual void voice(uint index, byte value) = 0;
	virtual void volume(uint index) = 0;
	virtual void finishTick() = 0;

private:
	const bool _psg;
	Data _driver;
	Data _music;
	bool _clocked = false;
	bool _valid = false;
	bool _enabled = false;
	bool _playing = false;
	byte _divider = 1;
	byte _countdown = 1;
	byte _interval = 0;
	byte _fadeDelay = 0;
	byte _shutdown = 0;
	byte _effect = kIdle;
	byte _effectDelay = 0;
	uint16 _effectPos = 0;

	byte fetch(Channel &channel);
	uint16 target(Channel &channel);
	void channelTick(uint index);
	void effectTick();
	void stepFade(bool rising);
	void disable();
};

} // namespace Scripts

} // namespace Labyrinth

#endif
