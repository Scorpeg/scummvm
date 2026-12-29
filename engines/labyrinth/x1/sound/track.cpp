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

#include "common/util.h"
#include "labyrinth/x1/sound/track.h"

namespace Labyrinth {

namespace X1 {

namespace {

const Scripts::SoundTables kGame = {0x100, 0x4d00, 0x3a41, 0x3b01, 0x3b2b, 0};
const Scripts::SoundTables kFinale = {0x100, 0x4d00, 0x1451, 0x1511, 0x153b, 0};
const Scripts::SoundTables kTitle = {0x9100, 0xa905, 0xa62e, 0xa6ee, 0xa718, 0};

enum {
	kAttack, kDecay, kRelease,
	kVolume = 8,
	kFirstPort = 14,
	kPitchBytes = 24,
	kSilence = 0x3f
};

} // namespace

Scripts::SoundTables PsgPlayer::selectTables(Scripts::TrackBank bank) const {
	if (bank == Scripts::kResident)
		return kTitle;
	return bank == Scripts::kFinal ? kFinale : kGame;
}

void PsgPlayer::reset() {
	for (byte reg = 0; reg < kFirstPort; ++reg)
		_port.output(reg, 0);
	_port.output(kMixer, kSilence);
}

void PsgPlayer::keyOff() {
	for (byte i = 0; i < kChannels; ++i)
		_port.output(kVolume + i, 0);
}

void PsgPlayer::release(Channel &channel) {
	channel.active = channel.tied = false;
	channel.phase = kRelease;
	channel.delay = channel.envelope[5];
}

void PsgPlayer::event(uint index, byte pitch) {
	Channel &channel = _channels[index];
	if (!channel.tied)
		release(channel);
	if (!pitch)
		return;
	if (index != 2 || !effectActive()) {
		const uint pos = _tables.pitch + (byte)(channel.octave * kPitchBytes + 2 * (pitch - 1));
		_port.output(index * 2, lookup(pos));
		_port.output(index * 2 + 1, lookup(pos + 1));
	}
	if (!channel.active && !channel.tied) {
		channel.active = true;
		channel.phase = kAttack;
		channel.amplitude = 0;
		channel.delay = channel.envelope[1];
	}
}

void PsgPlayer::voice(uint index, byte value) {
	Channel &channel = _channels[index];
	if (channel.active)
		release(channel);
	const uint size = sizeof(channel.envelope);
	const uint pos = _tables.voices + (byte)((value - 1) * size);
	for (uint i = 0; i < size; ++i)
		channel.envelope[i] = lookup(pos + i);
}

byte PsgPlayer::ceiling(const Channel &channel) const {
	return (_up == 0xff || _down == 0xff) ? MIN(_limit, channel.level) : channel.level;
}

void PsgPlayer::envelope(Channel &channel) {
	if (channel.phase == kIdle || --channel.delay)
		return;
	const byte *pair = &channel.envelope[channel.phase * 2];
	channel.delay = pair[1];
	channel.amplitude += pair[0];
	if (channel.phase == kAttack) {
		const byte limit = ceiling(channel);
		if (channel.amplitude > limit) {
			channel.amplitude = limit;
			channel.phase = kDecay;
			channel.delay = channel.envelope[3];
		}
	} else if (channel.amplitude & 0x80) {
		channel.phase = kIdle;
		channel.amplitude = 0;
	}
}

void PsgPlayer::finishTick() {
	for (Channel &channel : _channels)
		envelope(channel);
	for (uint i = 0; i < kChannels; ++i) {
		const Channel &channel = _channels[i];
		if (i != 2 || !effectActive())
			_port.output(kVolume + i, MIN(ceiling(channel), channel.amplitude));
	}
}

} // namespace X1

} // namespace Labyrinth
