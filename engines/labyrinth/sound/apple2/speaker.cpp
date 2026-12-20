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

#include "labyrinth/graphics/apple2/timing.h"
#include "labyrinth/sound/apple2/speaker.h"

#include "audio/audiostream.h"
#include "audio/decoders/raw.h"
#include "common/endian.h"

namespace Labyrinth {

namespace {

enum {
	kFinalScore = 0x6c4,
	kEffectCount = 59,
	kEffectLow = 0xb5d,
	kEffectHigh = 0xb98,
	kNoiseSource = 0xbd3,
	kNoiseMask = 0xe08,
	kNoiseIndex = 0xe21,
	kParity = 0xc91,
	kRest = 255,
	kStop = 1,
	kRepeat = 2,
	kSilent = 0x6b55,
	kPairedRise = 0x6bd3,
	kRepeatedPulse = 0x6bef,
	kBrokenPulse = 0x6c0b,
	kPulse = 0x6c26,
	kLongPulse = 0x6c37,
	kAlternate = 0x6c69,
	kBriefPulse = 0x6c94,
	kSlowPulse = 0x6caa,
	kPairedSweep = 0x6ccb,
	kSweepAndPulse = 0x6ce7,
	kPulseTail = 0x6cf8,
	kNoiseAndSweep = 0x6d2d,
	kPairedTone = 0x6d63,
	kWarble = 0x6d78,
	kRapidPulse = 0x6d97,
	kDutySweep = 0x6db2,
	kShortNoise = 0x6dcc,
	kLongNoise = 0x6dd4
};

}

AppleSpeaker::~AppleSpeaker() {
	stopSong();
}

bool AppleSpeaker::open(Audio::Mixer *mixer, const Bytes &resident) {
	if (resident.size() <= kNoiseIndex)
		return false;
	_resident = resident;
	_mixer = mixer;
	clearPending();
	_noise = resident[kNoiseIndex];
	_parity = resident[kParity];
	return true;
}

void AppleSpeaker::reset() {
	_edges.clear();
	_cycle = 0;
}

void AppleSpeaker::sample(byte first, byte second, byte count, bool paired) {
	_cycle += paired ? 12 : 16;
	if (first == kRest) {
		_cycle += 1 + 2 + 6 + (paired ? 10 : 70) * 1283 - 1 + 6 + 10;
		return;
	}
	if (paired) {
		_cycle += 14;
		count += first >> 3;
	}
	do {
		_cycle += 7 + 5 * (256 - first);
		toggle();
		if (paired) {
			_cycle += 7 + 5 * (256 - second);
			toggle();
		}
		_cycle += 5;
	} while (--count);
	_cycle += 12;
}

void AppleSpeaker::pattern(uint offset, byte length, byte count, bool paired) {
	_cycle += 10;
	for (byte i = 0; i < length; ++i) {
		const byte value = _resident[offset + i];
		_cycle += (paired ? 14 : 10) + ((offset & 255) + i >= 256);
		sample(value, value, count, paired);
		_cycle += 9;
	}
	_cycle += 5;
}

void AppleSpeaker::noise(byte count) {
	for (int mask = 0; mask < 10; ++mask) {
		_cycle += 16;
		for (int i = 0; i < count; ++i) {
			const byte index = _noise++;
			const uint pos = kNoiseSource + index;
			const byte value = (_resident[pos] ^ _resident[pos + 10]) & _resident[kNoiseMask + mask];
			_cycle += 6 + 24 + ((pos & 255) < index) + (((pos + 10) & 255) < index) + 4 + 6 + 8;
			const uint delay = 5 * (value ? value : 256) + 5;
			_cycle += delay;
			toggle();
			_cycle += delay;
			toggle();
			_cycle += 19;
		}
		_cycle += 15;
	}
	_cycle += 4;
}

void AppleSpeaker::sweep(byte pitch) {
	_cycle += 16;
	for (int i = 0; i < 6; ++i) {
		pitch >>= 1;
		_cycle += 7 * (pitch ? pitch : 256) + 7;
		toggle();
		_cycle += 7 * (256 - pitch) + 5;
		toggle();
		_cycle += 5;
	}
	_cycle += 9;
}

void AppleSpeaker::playEffect(byte id) {
	_pending = id;
}

bool AppleSpeaker::effectPlaying() const {
	return !_music && _mixer && _mixer->isSoundHandleActive(_handle);
}

void AppleSpeaker::dispatchPending() {
	if (!_pending || effectPlaying())
		return;
	const byte id = _pending;
	clearPending();
	playDirectEffect(id);
}

void AppleSpeaker::playDirectEffect(byte id) {
	reset();
	if (songState() == kSongRunning || id >= kEffectCount || _resident.empty())
		return;
	switch (_resident[kEffectLow + id] | (_resident[kEffectHigh + id] << 8)) {
	case kSilent: return;
	case kPairedRise: pattern(0xbe4, 10, 30, true); break;
	case kRepeatedPulse:
		for (int i = 0; i < 40; ++i) {
			pattern(0xc5f, 8, 8);
			_cycle += 32;
		}
		break;
	case kBrokenPulse: pattern(0xc1c, 10, 5); break;
	case kPulse: pattern(0xc5f, 10, 6); break;
	case kLongPulse: pattern(0xc48, 23, 4); break;
	case kAlternate:
		_resident[kParity] = ++_parity;
		pattern(kParity + ((_parity & 1) ? 1 : 2), 1, 2, true);
		break;
	case kBriefPulse: pattern(0xca5, 5, 2); break;
	case kSlowPulse: pattern(0xcbc, 15, 14); break;
	case kPairedSweep: pattern(0xcdc, 11, 20, true); break;
	case kSweepAndPulse:
		for (int x = 254; x; --x) {
			sample(x, 12, 12, true);
			_cycle += 13;
		}
		_cycle += 10;
		pattern(0xd09, 35, 2);
		break;
	case kPulseTail: pattern(0xd09, 35, 2); break;
	case kNoiseAndSweep:
		noise(40);
		_cycle += 19;
		pattern(0xd46, 28, 16, true);
		break;
	case kPairedTone: pattern(0xd74, 4, 1, true); break;
	case kWarble: pattern(0xd89, 14, 2, true); break;
	case kRapidPulse: pattern(0xda8, 9, 2); break;
	case kDutySweep:
		for (int x = 50; x; --x) {
			sweep(x);
			_cycle += 5;
		}
		++_cycle;
		for (int x = 0; x < 30; ++x) {
			sweep(x);
			_cycle += 7;
		}
		break;
	case kShortNoise: noise(20); break;
	case kLongNoise: noise(130); break;
	default: return;
	}
	submit();
}

void AppleSpeaker::note(byte first, byte second, byte duration) {
	byte x = first, y = second;
	bool high = false, low = false;
	_cycle += 4;
	toggle();
	for (uint i = 0; i < 256u * duration; ++i) {
		const bool previous = low;
		_cycle += 9;
		if (high)
			toggle();
		_cycle += 27;
		if (high != low)
			toggle();
		if ((!--x || x == first / 2) && first)
			high = !high;
		if (!x)
			x = first;
		if ((!--y || y == second / 2) && second)
			low = !low;
		if (!y)
			y = second;
		_cycle += 23;
		if ((i & 255) == 255) {
			_cycle += 6;
			if (i + 1 == 256u * duration) {
				_cycle += previous ? 7 : 4;
				if (previous)
					toggle();
				break;
			}
		}
		_cycle += 7;
		if (previous)
			toggle();
	}
}

bool AppleSpeaker::playScore(const Bytes &source, uint start, bool slots) {
	reset();
	for (uint pos = start; pos + 2 < source.size(); pos += 3) {
		if (source[pos] == kStop) {
			submit();
			_music = true;
			return true;
		}
		if (source[pos] == kRepeat || !source[pos + 2] || _cycle > 0xffffffffu - 4500000u)
			return false;
		if (pos != start) {
			const byte low = byte(pos);
			_cycle += slots ? 120 : 124;
			_cycle += (source[pos] == 0) + (source[pos + 1] == 0);
			_cycle += (low == 255) + (low >= 254) + 4 * (low >= 253);
		}
		note(source[pos], source[pos + 1], source[pos + 2]);
	}
	return false;
}

void AppleSpeaker::loadRoom(char suffix, const Bytes &program) {
	enum { kPianoTable = 0x700, kPeriodEnd = 0x787 };
	if (program.size() >= kPeriodEnd + 2)
		_tail.assign(program.begin() + kPeriodEnd, program.begin() + kPeriodEnd + 2);
	_periods.clear();
	_score.clear();
	if (suffix == 'O' && program.size() >= kPeriodEnd) {
		_periods.assign(program.begin() + kPianoTable, program.begin() + kPeriodEnd);
		_periods.push_back(_tail);
	}
	if (suffix == 'Q' && program.size() > kFinalScore)
		_score = program;
}

bool AppleSpeaker::startSong(const Bytes &, uint16, uint16, bool) {
	return _score.empty() || playScore(_score, kFinalScore);
}

void AppleSpeaker::playPitchedEffect(byte tone, byte id, byte offset) {
	if (_periods.empty()) {
		playEffect(id);
		return;
	}
	byte pitch = tone * 7 + offset;
	while (pitch >= 45)
		pitch -= 69;
	const uint pos = 3 * (45 - pitch);
	if (pos + 1 >= _periods.size() || _periods[pos] == kStop || _periods[pos] == kRepeat)
		return;
	reset();
	note(_periods[pos], _periods[pos + 1], 16);
	submit();
}

SongState AppleSpeaker::songState() {
	return _music && _mixer && _mixer->isSoundHandleActive(_handle) ? kSongRunning : kSongFinished;
}

void AppleSpeaker::stopSong() {
	_music = false;
	if (_mixer)
		_mixer->stopHandle(_handle);
}

void AppleSpeaker::submit() {
	if (!_mixer || _edges.empty())
		return;
	const uint rate = _mixer->getOutputRate();
	const uint samples = uint(uint64(_cycle) * 2 * rate / kAppleClockTwice);
	if (!samples)
		return;
	byte *buffer = (byte *)malloc(samples * 2);
	uint edge = 0;
	uint64 start = 0;
	int level = -1;
	for (uint i = 0; i < samples; ++i) {
		const uint64 end = uint64(i + 1) * kAppleClockTwice;
		int64 sum = 0;
		while (edge < _edges.size()) {
			const uint64 at = uint64(_edges[edge]) * 2 * rate;
			if (at >= end)
				break;
			sum += int64(at - start) * level;
			level = -level;
			start = at;
			++edge;
		}
		sum += int64(end - start) * level;
		WRITE_LE_UINT16(buffer + 2 * i, int16(sum * 16384 / kAppleClockTwice));
		start = end;
	}
	stopSong();
	auto *stream = Audio::makeRawStream(buffer, 2 * samples, rate, Audio::FLAG_16BITS | Audio::FLAG_LITTLE_ENDIAN);
	_mixer->playStream(Audio::Mixer::kPlainSoundType, &_handle, stream);
}

} // namespace Labyrinth
