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

#include "labyrinth/apple2/sound/speaker.h"

#include "common/util.h"

#include "labyrinth/apple2/graphics/timing.h"

namespace Labyrinth {

namespace {

static const uint32 kCycleLimit = 0xffffffffu - 4500000u;

enum {
	kPianoSetup = 166,
	kPitchFoldCycles = 11,
	kPianoDuration = 16,
	kPitchLimit = 45,
	kPitchWrap = 69,
	kNotesPerCell = 7,
	kSlotScore = 0x2d6,
	kSlotFirstPoll = 48,
	kEndingFirstPoll = 53,
	kSlotNoteSetup = 113,
	kEndingNoteSetup = 112,
	kSlotNextPoll = 7,
	kEndingNextPoll = 12,
	kFinalScore = 0x6c4,
	kEffectCount = 59,
	kDirectEntry = 3,
	kQueueEntry = 12,
	kQueueReturn = 12,
	kDispatchCycles = 27,
	kMutedReturn = 11,
	kPatternSetup = 19,
	kReturnCycles = 6,
	kPulseSetup = 28,
	kPulseRepeat = 32,
	kPulseReturn = 14,
	kOddSetup = 34,
	kEvenSetup = 36,
	kSlowSetup = 22,
	kSweepSetup = 20,
	kNoiseSetup = 12,
	kNoiseCall = 12,
	kDutySetup = 8,
	kDutyReturn = 5,
	kShortNoiseSetup = 9,
	kLongNoiseSetup = 6,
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

} // namespace

ApplePlayback::ApplePlayback(uint rate, uint32 cycles, const Common::Array<uint32> &polls)
	: _rate(rate), _end(toSample(cycles)) {
	_samples.resize(_end);
	for (uint32 poll : polls)
		_polls.push_back(toSample(poll));
}

uint ApplePlayback::toSample(uint32 cycles) const {
	return uint(uint64(cycles) * 2 * _rate / kAppleClockTwice);
}

int ApplePlayback::readBuffer(int16 *buffer, int count) {
	Common::StackLock lock(_mutex);
	const int size = MIN<int>(count, _end - _position);
	if (size > 0) {
		memcpy(buffer, _samples.data() + _position, size * sizeof(int16));
		_position += size;
	}
	return size;
}

bool ApplePlayback::endOfData() const {
	Common::StackLock lock(_mutex);
	return _position == _end;
}

void ApplePlayback::interrupt(bool button) {
	Common::StackLock lock(_mutex);
	if (_position == _end)
		return;
	if (button)
		_buttonPending = true;
	else
		_keyPending = true;
	for (uint poll : _polls) {
		if (poll >= _position) {
			_end = poll;
			break;
		}
	}
}

void ApplePlayback::releaseButton() {
	Common::StackLock lock(_mutex);
	if (_position < _end && _buttonPending) {
		_buttonPending = false;
		if (!_keyPending)
			_end = _samples.size();
	}
}

bool ApplePlayback::resume() {
	Common::StackLock lock(_mutex);
	if (_position != _end || !(_keyPending || _buttonPending))
		return false;
	_keyPending = _buttonPending = false;
	_end = _samples.size();
	return true;
}

AppleSpeaker::~AppleSpeaker() {
	stopSong();
}

bool AppleSpeaker::open(Audio::Mixer *mixer, const Bytes &resident) {
	if (resident.size() <= kNoiseIndex)
		return false;
	stopPlayback();
	_effectTime = _timeCarry = 0;
	_resident = resident;
	_mixer = mixer;
	clearPending();
	_noise = resident[kNoiseIndex];
	_parity = resident[kParity];
	return true;
}

void AppleSpeaker::reset() {
	_edges.clear();
	_polls.clear();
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
	_cycle += kNoiseSetup;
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

uint64 AppleSpeaker::consumeEffectTime(uint64 &cycles) {
	const uint64 spent = MIN(cycles, _effectTime);
	cycles -= spent;
	_effectTime -= spent;
	return spent;
}

void AppleSpeaker::dispatchPending() {
	if (!_pending)
		return;
	const byte id = _pending;
	clearPending();
	dispatchEffect(id, true);
}

void AppleSpeaker::playDirectEffect(byte id) {
	dispatchEffect(id, false);
}

void AppleSpeaker::dispatchEffect(byte id, bool queued) {
	reset();
	if (songState() == kSongRunning || id >= kEffectCount || _resident.empty())
		return;
	_cycle = queued ? kQueueEntry : kDirectEntry;
	if (_muted) {
		_cycle += kMutedReturn + (queued ? kQueueReturn : 0);
		submit();
		return;
	}
	_cycle += kDispatchCycles;
	const uint16 target = _resident[kEffectLow + id] | (_resident[kEffectHigh + id] << 8);
	switch (target) {
	case kSilent:
		_cycle += kReturnCycles;
		break;
	case kPairedRise:
		_cycle += kPatternSetup;
		pattern(0xbe4, 10, 30, true);
		break;
	case kRepeatedPulse:
		_cycle += kPulseSetup;
		for (int i = 0; i < 40; ++i) {
			pattern(0xc5f, 8, 8);
			_cycle += i == 39 ? kPulseReturn : kPulseRepeat;
		}
		break;
	case kBrokenPulse:
		_cycle += kPatternSetup;
		pattern(0xc1c, 10, 5);
		break;
	case kPulse:
		_cycle += kPatternSetup;
		pattern(0xc5f, 10, 6);
		break;
	case kLongPulse:
		_cycle += kPatternSetup;
		pattern(0xc48, 23, 4);
		break;
	case kAlternate:
		_resident[kParity] = ++_parity;
		_cycle += (_parity & 1) ? kOddSetup : kEvenSetup;
		pattern(kParity + ((_parity & 1) ? 1 : 2), 1, 2, true);
		break;
	case kBriefPulse:
		_cycle += kPatternSetup;
		pattern(0xca5, 5, 2);
		break;
	case kSlowPulse:
		_cycle += kSlowSetup;
		pattern(0xcbc, 15, 14);
		_cycle += kReturnCycles;
		break;
	case kPairedSweep:
		_cycle += kPatternSetup;
		pattern(0xcdc, 11, 20, true);
		break;
	case kSweepAndPulse:
		_cycle += kSweepSetup;
		for (int x = 254; x; --x) {
			sample(x, 12, 12, true);
			_cycle += 13;
		}
		_cycle += 10;
		pattern(0xd09, 35, 2);
		break;
	case kPulseTail:
		_cycle += kPatternSetup;
		pattern(0xd09, 35, 2);
		break;
	case kNoiseAndSweep:
		_cycle += kNoiseCall;
		noise(40);
		_cycle += 19;
		pattern(0xd46, 28, 16, true);
		break;
	case kPairedTone:
		_cycle += kPatternSetup;
		pattern(0xd74, 4, 1, true);
		break;
	case kWarble:
		_cycle += kPatternSetup;
		pattern(0xd89, 14, 2, true);
		break;
	case kRapidPulse:
		_cycle += kPatternSetup;
		pattern(0xda8, 9, 2);
		break;
	case kDutySweep:
		_cycle += kDutySetup;
		for (int x = 50; x; --x) {
			sweep(x);
			_cycle += 5;
		}
		++_cycle;
		for (int x = 0; x < 30; ++x) {
			sweep(x);
			_cycle += 7;
		}
		_cycle += kDutyReturn;
		break;
	case kShortNoise:
		_cycle += kShortNoiseSetup;
		noise(20);
		break;
	case kLongNoise:
		_cycle += kLongNoiseSetup;
		noise(130);
		break;
	default:
		return;
	}
	if (queued)
		_cycle += kQueueReturn;
	submit();
}

void AppleSpeaker::note(byte first, byte second, byte duration) {
	byte x = first;
	byte y = second;
	bool high = false;
	bool low = false;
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
	_cycle = slots ? kSlotFirstPoll : kEndingFirstPoll;
	_polls.push_back(_cycle);
	for (uint pos = start; pos + 2 < source.size(); pos += 3) {
		if (source[pos] == kStop) {
			submit(true);
			_music = true;
			return true;
		}
		if (source[pos] == kRepeat || !source[pos + 2] || _cycle > kCycleLimit)
			return false;
		const byte low = byte(pos);
		_cycle += slots ? kSlotNoteSetup : kEndingNoteSetup;
		_cycle += (source[pos] == 0) + (source[pos + 1] == 0);
		_cycle += (low == 255) + (low >= 254) + 4 * (low >= 253);
		note(source[pos], source[pos + 1], source[pos + 2]);
		_cycle += slots ? kSlotNextPoll : kEndingNextPoll;
		_polls.push_back(_cycle);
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
	byte pitch = tone * kNotesPerCell + offset;
	uint setup = kPianoSetup;
	while (pitch >= kPitchLimit) {
		pitch -= kPitchWrap;
		setup += kPitchFoldCycles;
	}
	const uint pos = 3 * (kPitchLimit - pitch);
	if (pos + 1 >= _periods.size() || _periods[pos] == kStop || _periods[pos] == kRepeat)
		return;
	reset();
	const byte first = _periods[pos];
	const byte second = _periods[pos + 1];
	_cycle = setup + (first == 0) + (second == 0);
	note(first, second, kPianoDuration);
	_cycle += 2 * kReturnCycles;
	submit();
}

SongState AppleSpeaker::songState() {
	return _music && _mixer && _mixer->isSoundHandleActive(_handle) ? kSongRunning : kSongFinished;
}

void AppleSpeaker::interruptSong() {
	if (_music && _playback)
		_playback->interrupt();
}

void AppleSpeaker::setSlotButton(bool down) {
	if (!_music || !_playback)
		return;
	if (down)
		_playback->interrupt(true);
	else
		_playback->releaseButton();
}

bool AppleSpeaker::resumeSlotSong(const Bytes &slots) {
	if (_muted || songState() == kSongRunning)
		return true;
	if (!_music || !_playback || !_playback->resume())
		return playScore(slots, kSlotScore, true);
	if (!_playback->endOfData())
		startPlayback();
	return true;
}

void AppleSpeaker::stopSong() {
	stopPlayback();
}

void AppleSpeaker::stopPlayback() {
	_music = false;
	if (_mixer)
		_mixer->stopHandle(_handle);
	_playback.reset();
	_effects.reset();
}

void AppleSpeaker::submit(bool music) {
	if (!music) {
		const uint64 time = uint64(_cycle) * 2 * kNtscClock - _timeCarry;
		const uint64 delay = (time + kAppleClockTwice - 1) / kAppleClockTwice;
		_timeCarry = delay * kAppleClockTwice - time;
		_effectTime += delay;
	}
	if (!_mixer || _edges.empty())
		return;
	const uint rate = _mixer->getOutputRate();
	const uint samples = uint(uint64(_cycle) * 2 * rate / kAppleClockTwice);
	if (!samples)
		return;
	ApplePlayback *stream = new ApplePlayback(rate, _cycle, _polls);
	int16 *buffer = stream->samples();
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
		buffer[i] = int16(sum * 16384 / kAppleClockTwice);
		start = end;
	}
	if (music) {
		stopPlayback();
		_playback.reset(stream);
		startPlayback();
	} else {
		if (!_effects) {
			stopPlayback();
			_effects.reset(Audio::makeQueuingAudioStream(rate, false));
			_mixer->playStream(Audio::Mixer::kPlainSoundType, &_handle, _effects.get(), -1,
							   Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::NO);
		}
		_effects->queueAudioStream(stream);
	}
}

void AppleSpeaker::startPlayback() {
	_mixer->playStream(Audio::Mixer::kPlainSoundType, &_handle, _playback.get(), -1,
					   Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::NO);
}

} // namespace Labyrinth
