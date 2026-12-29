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

#include "labyrinth/shared/sound/track_player.h"

namespace Labyrinth {

namespace Scripts {

namespace {

enum {
	kInitialDuration = 0x17,
	kInitialOctave = 3,
	kRowSize = 6,
	kSilent = 0x3f,
	kToneOnly = 0x38,
	kTimerPeriod = 0x26,
	kTimerControl = 0x27,
	kTimerReload = 0xf9,
	kStartTimer = 0x2a,
	kStopTimer = 0,
	kControl = 0x40,
	kFlow = 0x80,
	kReturn = 0xc0,
	kEnd = 0xff,
	kExplicitTime = 0x10,
	kSetLevel = 0x20,
	kWriteRegister = 0x30,
	kSetDuration = 0x10,
	kTie = 0x20,
	kDivider = 0x30,
	kJump = 0x10,
	kCall = 0x20,
	kEqual = 8,
	kLoopMask = 7,
	kEffectWait = 0x40,
	kEffectYield = 0x80,
	kOperandMask = 0x3f,
	kMaxCommands = 65536
};

} // namespace

TrackPlayer::TrackPlayer(SoundPort &port, bool psg) : _port(port), _psg(psg) {
}

void TrackPlayer::load(const Data &driver, const Data &music, TrackBank bank) {
	_driver = driver;
	_music = music;
	_bank = bank;
	_tables = selectTables(bank);
	_valid = true;
	_clocked = _enabled = _playing = false;
	_up = _down = _limit = 0;
	_effect = kIdle;
	for (Channel &ch : _channels)
		ch = Channel();
}

byte TrackPlayer::lookup(uint address) {
	if (_bank != kResident && address >= _tables.directory && address - _tables.directory < _music.size())
		return _music[address - _tables.directory];
	if (address >= _tables.base && address - _tables.base < _driver.size())
		return _driver[address - _tables.base];
	_valid = false;
	return 0;
}

uint16 TrackPlayer::pointer(uint address) {
	const byte low = lookup(address);
	return low | (lookup(address + 1) << 8);
}

bool TrackPlayer::start(byte row) {
	if (!_valid)
		return false;
	reset();
	const uint pos = _tables.directory + (byte)(row * kRowSize);
	for (uint i = 0; i < kChannels; ++i) {
		Channel &channel = _channels[i];
		channel.cursor = pointer(pos + i * 2);
		channel.duration = kInitialDuration;
		channel.octave = kInitialOctave;
		channel.remaining = 1;
		channel.tied = channel.active = false;
		channel.level = channel.amplitude = 0;
		if (_psg) {
			channel.phase = 2;
			channel.delay = channel.envelope[5];
		}
	}
	_countdown = _divider = 1;
	_effect = kIdle;
	_playing = _enabled = _valid;
	if (!_psg) {
		_port.output(kMixer, kSilent);
		_port.output(kTimerPeriod, kTimerReload);
	}
	return _valid;
}

void TrackPlayer::enable(byte fade, byte interval) {
	_up = fade;
	_interval = _fadeDelay = interval;
	_limit = _down = 0;
	_clocked = _enabled = true;
	_effect = kIdle;
	if (_psg) {
		_port.output(kMixer, kToneOnly);
	} else {
		_port.output(kTimerControl, kStartTimer);
		if (_bank == kOrdinary)
			keyOff();
	}
}

void TrackPlayer::disable() {
	_clocked = false;
	_playing = true;
	if (!_psg)
		_port.output(kTimerControl, kStopTimer);
	keyOff();
	_port.output(kMixer, kSilent);
}

void TrackPlayer::stop(byte shutdown, byte fade, byte interval) {
	_shutdown = shutdown;
	if (fade) {
		_down = fade;
		_interval = _fadeDelay = interval;
		_limit = kMaxLevel;
		if (_bank == kOrdinary || (_psg && _bank == kFinal))
			_up = 0;
	} else {
		_enabled = false;
		if (shutdown)
			disable();
		if (!_psg)
			keyOff();
	}
}

byte TrackPlayer::fetch(Channel &channel) {
	return lookup(channel.cursor++);
}

uint16 TrackPlayer::target(Channel &channel) {
	const uint16 address = pointer(channel.cursor);
	channel.cursor += 2;
	return address;
}

void TrackPlayer::channelTick(uint index) {
	Channel &ch = _channels[index];
	if (--ch.remaining)
		return;
	for (uint n = 0; n < kMaxCommands && _valid; ++n) {
		const byte command = fetch(ch);
		const byte operand = command & kOperandMask;
		const byte value = operand & kMaxLevel;
		if (command < kControl) {
			if (operand < kSetLevel) {
				event(index, value);
				ch.tied = false;
				ch.remaining = (operand & kExplicitTime) ? fetch(ch) : ch.duration;
				return;
			}
			if (operand < kWriteRegister) {
				ch.level = value;
				volume(index);
			} else if (operand == kWriteRegister) {
				const byte reg = fetch(ch);
				const byte data = fetch(ch);
				if (!_psg || index != 2 || !effectActive())
					_port.output(reg, data);
			} else {
				voice(index, fetch(ch));
			}
		} else if (command < kFlow) {
			if (operand < kSetDuration) {
				const byte shift = _psg ? 0 : 3;
				if (value < 8)
					ch.octave = value << shift;
				else
					ch.octave = (ch.octave + ((value == 15 ? -1 : 1) * (1 << shift))) & (7 << shift);
			} else if (operand < kTie) {
				ch.duration = fetch(ch);
			} else if (operand == kDivider) {
				_divider = fetch(ch);
				if (_bank == kOrdinary || (_psg && _bank == kFinal))
					_countdown = _divider;
			} else {
				ch.tied = true;
			}
		} else if (command < kReturn) {
			if (!operand) {
				ch.loop = 0;
			} else if (operand == kJump || operand == kCall) {
				if (operand == kCall)
					ch.resume = ch.cursor + 2;
				const uint16 address = target(ch);
				ch.cursor = address;
			} else {
				const bool equal = ++ch.loop == (operand & kLoopMask);
				const uint16 address = target(ch);
				if (equal == ((operand & kEqual) != 0))
					ch.cursor = address;
			}
		} else if (command == kEnd) {
			--ch.cursor;
			_playing = false;
			if (!_psg)
				keyOff();
			return;
		} else {
			ch.cursor = ch.resume;
		}
	}
	_valid = false;
}

void TrackPlayer::effectTick() {
	if (_effect < kEffectYield) {
		_effectPos = pointer(_tables.effects + _effect * 2);
		_effect = kEffectYield;
	} else if (--_effectDelay) {
		return;
	}
	for (uint n = 0; n < kMaxCommands && _valid; ++n) {
		const byte reg = lookup(_effectPos++);
		if (reg == kEnd) {
			_effect = kIdle;
			return;
		}
		if (reg == kEffectYield) {
			++_effectPos;
			return;
		}
		const byte data = lookup(_effectPos++);
		if (reg == kEffectWait)
			_effectDelay = data;
		else
			_port.output(reg, data);
	}
	_valid = false;
}

void TrackPlayer::stepFade(bool rising) {
	if (--_fadeDelay)
		return;
	_fadeDelay = _interval;
	if (rising) {
		if (++_limit == (_psg ? 16 : 15))
			_up = 0;
	} else if (!--_limit) {
		keyOff();
		_enabled = false;
		if (_psg)
			_down = 0;
		if (_shutdown)
			disable();
		return;
	}
	if (!_psg) {
		for (uint i = 0; i < kChannels; ++i)
			volume(i);
	}
}

bool TrackPlayer::tick() {
	if (!_valid)
		return false;
	if (_enabled && !--_countdown) {
		_countdown = _divider;
		for (uint i = 0; i < kChannels && _valid; ++i)
			channelTick(i);
	}
	if (effectActive())
		effectTick();
	if (_up)
		stepFade(true);
	if (_down)
		stepFade(false);
	finishTick();
	if (!_playing)
		stop(0, 0, 0);
	if (!_psg)
		_port.output(kTimerControl, kStartTimer);
	return _valid;
}

} // namespace Scripts

} // namespace Labyrinth
