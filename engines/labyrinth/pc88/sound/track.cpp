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
#include "labyrinth/pc88/sound/track.h"

namespace Labyrinth {

namespace PC88 {

namespace {

const Scripts::SoundTables kGame = {0x100, 0x4a00, 0x465f, 0x4677, 0x4717, 0x464f};
const Scripts::SoundTables kFinale = {0x100, 0x4a00, 0x1907, 0x191f, 0x1b01, 0x18f7};
const Scripts::SoundTables kTitle = {0xa000, 0xaa5d, 0xa623, 0xa63b, 0xa81d, 0xa613};

enum {
	kGate = 0x28,
	kKeyOn = 0xf0,
	kVoiceStart = 0x30,
	kVoiceEnd = 0x90,
	kOperatorLevel = 0x40,
	kPitchLow = 0xa0,
	kPitchHigh = 0xa4,
	kAlgorithm = 0xb0,
	kOperatorStep = 4
};

} // namespace

Scripts::SoundTables FmPlayer::selectTables(Scripts::TrackBank bank) const {
	if (bank == Scripts::kResident)
		return kTitle;
	return bank == Scripts::kFinal ? kFinale : kGame;
}

void FmPlayer::reset() {
	if (_bank != Scripts::kOrdinary)
		keyOff();
}

void FmPlayer::keyOff() {
	for (byte i = 0; i < kChannels; ++i)
		_port.output(kGate, i);
}

void FmPlayer::event(uint index, byte pitch) {
	Channel &channel = _channels[index];
	if (!channel.tied) {
		_port.output(kGate, index);
		channel.active = false;
	}
	if (pitch) {
		const uint pos = _tables.pitch + (pitch - 1) * 2;
		_port.output(kPitchHigh + index, channel.octave + lookup(pos));
		_port.output(kPitchLow + index, lookup(pos + 1));
		if (!channel.active)
			_port.output(kGate, kKeyOn + index);
	}
	channel.active = true;
}

void FmPlayer::volume(uint index) {
	const Channel &channel = _channels[index];
	const byte level = (_up || _down) ? MIN(_limit, channel.level) : channel.level;
	const byte value = lookup(_tables.levels + level);
	const byte algorithm = channel.algorithm & 7;
	const byte thresholds[] = {7, 5, 4, 0};
	for (int i = 3; i >= 0; --i)
		if (algorithm >= thresholds[i])
			_port.output(kOperatorLevel + index + kOperatorStep * i, value);
}

void FmPlayer::voice(uint index, byte value) {
	Channel &channel = _channels[index];
	if (channel.active)
		_port.output(kGate, index);
	uint pos = pointer(_tables.voices + (byte)((value - 1) * 2));
	for (uint reg = kVoiceStart; reg < kVoiceEnd; reg += kOperatorStep)
		_port.output(reg + index, lookup(pos++));
	channel.algorithm = lookup(pos);
	_port.output(kAlgorithm + index, channel.algorithm);
	volume(index);
}

} // namespace PC88

} // namespace Labyrinth
