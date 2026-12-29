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

#include "labyrinth/msx/sound/psg.h"

#include "labyrinth/msx/game/clock.h"

namespace Labyrinth {

namespace MSX2 {

enum {
	kPeriodTable = 0x6036,
	kNotesPerOctave = 12,
	kOctave = 0xc0,
	kSlideDown = 0xc8,
	kSlideUp = 0xc9,
	kVibrato = 0xca,
	kDescend = 0xcb,
	kShortCut = 0xcc,
	kBend = 0xcd,
	kRise = 0xce,
	kResetEffect = 0xcf,
	kPulse = 0xd0,
	kMediumCut = 0xd1,
	kLongCut = 0xd2,
	kDivider = 0xe0,
	kNoise = 0xe6,
	kMixer = 0xe7,
	kCopyVoice = 0xe8,
	kEnvelope = 0xf0,
	kEnd = 0xff,
	kInactivePage = 0xff,
	kNoiseReg = 6,
	kMixerReg = 7,
	kVolumeReg = 8,
	kMixerEnable = 0x80,
	kDefaultMixer = 0xb8,
	kRiseLimit = 13,
	kSlowRate = 40,
	kBendEnd = 17,
	kVibratoLength = 36,
	kPulseEnd = 4,
	kTrimPhase = 4,
	kScoreBase = 0x6000,
	kTrackTable = 0x660d,
	kFirstEffect = 0x600c,
	kVectorSize = 3,
	kPhrasePointer = 9,
	kPhraseCount = 21,
	kLoopStep = 25,
	kLoadStride = 3,
	kStoreStride = 6,
	kTimerBranch = 0x4632,
	kOpeningStep = 20,
	kFrontA = 0,
	kFrontB = 1,
	kBackB = 4
};

struct EffectChannels {
	byte first;
	byte count;
};

static const EffectChannels kEffects[] = {
	{kFrontB, 2}, {kFrontB, 1}, {kFrontA, 0}, {kBackB, 1},
	{kBackB, 1}, {kFrontB, 1}, {kBackB, 2}, {kFrontB, 2},
	{kFrontB, 2}, {kFrontB, 1}, {kBackB, 1}, {kFrontB, 1},
	{kFrontB, 1}, {kFrontA, 3}
};

static const bool kSinglePhrase[] = {
	false, true, false, false, false, false, true,
	false, false, false, true, false, false, true
};

void PsgVoice::refreshPeriod(Bytes score) {
	const uint offset = byte(octave * kNotesPerOctave * 2) + (note >> 4) * 2;
	period = score.getUint16LEAt(kPeriodTable - kScoreBase + offset);
}

void PsgVoice::applyEffect() {
	switch (effect) {
	case kSlideDown:
		--period;
		break;
	case kSlideUp:
		++period;
		break;
	case kVibrato:
		if (duration >= 7 && duration <= 32) {
			if (duration >= 31 || (duration >= 26 && duration < 29) ||
				(duration >= 19 && duration < 23) || (duration >= 11 && duration < 15))
				--period;
			else
				++period;
		}
		break;
	case kDescend:
		if (note >> 4) {
			note -= 16;
		} else {
			note |= (kNotesPerOctave - 1) << 4;
			if (octave)
				--octave;
			else
				volume = 0;
		}
		break;
	case kShortCut:
	case kMediumCut:
	case kLongCut: {
		const byte longCut = effect == kMediumCut ? 16 : 22;
		const byte threshold = effect == kShortCut ? 4 : longCut;
		if (duration < threshold)
			volume = 0;
		break;
	}
	case kBend:
		++counter;
		if (counter == 1)
			period += 8;
		else if (counter < kBendEnd && (counter & 1))
			--period;
		else if (counter == kBendEnd)
			effect = duration >= kVibratoLength ? kVibrato : 0;
		break;
	case kPulse:
		++counter;
		if (counter < kPulseEnd)
			--volume;
		else if (counter == kPulseEnd)
			volume += 3;
		break;
	}
}

void PsgVoice::stepEnvelope() {
	if (!rate || --countdown)
		return;
	countdown = rate;
	if (rising) {
		if (volume < kRiseLimit)
			++volume;
	} else if (volume) {
		--volume;
	}
}

bool PsgScore::readNote(Bytes score, PsgVoice &voice) {
	for (uint reads = 0; reads < score.size(); ++reads) {
		if (voice.cursor < kScoreBase || uint(voice.cursor - kScoreBase) >= score.size())
			return false;
		const byte code = score[voice.cursor++ - kScoreBase];
		if (code == kEnd) {
			voice.cursor = 0;
			return true;
		}
		if (code < kOctave || code == kNoise || code == kMixer || code == kCopyVoice) {
			if (uint(voice.cursor - kScoreBase) >= score.size())
				return false;
			const byte value = score[voice.cursor++ - kScoreBase];
			if (code == kCopyVoice) {
				const byte index = (value - 1) & 15;
				if (index >= kVoices || &voice == &_voices[index])
					return false;
				voice = _voices[index];
			} else if (code == kNoise || code == kMixer) {
				_registers[code == kNoise ? kNoiseReg : kMixerReg] = value;
			} else {
				voice.note = code;
				voice.duration = value;
				if (voice.effect != kPulse)
					voice.counter = 0;
				voice.refreshPeriod(score);
				voice.volume = code & 15;
				voice.countdown = voice.rate;
				voice.started = 0xff;
				return true;
			}
		} else if (code < kSlideDown) {
			voice.octave = code & 15;
		} else if (code == kRise) {
			voice.rising = code;
		} else if (code == kResetEffect) {
			voice.rising = voice.effect = 0;
		} else if (code <= kLongCut) {
			voice.effect = code;
		} else if (code >= kDivider && code < kNoise) {
			voice.divider = (code & 15) * 17;
		} else if (code >= kEnvelope) {
			voice.rate = code & 15;
			if (voice.rate == 13)
				voice.rate = kSlowRate;
			voice.countdown = voice.rate;
		}
	}
	return false;
}

bool PsgScore::tickVoice(Bytes score, PsgVoice &voice) {
	const byte high = voice.cursor >> 8;
	if (!high || high == kInactivePage) {
		voice = PsgVoice();
		return true;
	}
	if (voice.effect == kDescend)
		voice.refreshPeriod(score);
	if (voice.divider & 15) {
		--voice.divider;
		return true;
	}
	voice.divider |= voice.divider >> 4;
	if (voice.duration) {
		voice.applyEffect();
	} else {
		if (!readNote(score, voice))
			return false;
		if (!voice.cursor)
			return true;
	}
	voice.stepEnvelope();
	if (voice.duration)
		--voice.duration;
	return true;
}

void PsgScore::mix(bool extraAudio) {
	uint16 periods[kChannels];
	for (uint i = 0; i < kChannels; ++i) {
		const PsgVoice *voice = &_voices[kChannels + i];
		if (_voices[i].volume)
			voice = &_voices[i];
		else if (i && !voice->volume && !extraAudio)
			--voice;
		periods[i] = voice->period;
		_registers[kVolumeReg + i] = voice->volume;
	}
	if (periods[1] == periods[0])
		++periods[1];
	if (periods[2] == periods[0])
		++periods[2];
	if (periods[2] == periods[1])
		++periods[2];
	for (uint i = 0; i < kChannels; ++i) {
		if (periods[i] >> 8) {
			if ((_phase & 7) == kTrimPhase)
				--periods[i];
			else if (!(_phase & 7))
				++periods[i];
		}
		_registers[i * 2] = byte(periods[i]);
		_registers[i * 2 + 1] = periods[i] >> 8;
	}
}

void PsgScore::publish(PsgOutput &output) const {
	for (uint i = 0; i < ARRAYSIZE(_registers); ++i)
		output.writeRegister(i, _registers[i]);
}

void PsgScore::mute(PsgOutput &output) {
	_banks.mapService();
	_enabled = false;
	memset(_registers + kVolumeReg, 0, kChannels);
	publish(output);
	_banks.restore();
}

void PsgScore::enable() {
	_banks.mapService();
	_enabled = true;
	_banks.restore();
}

bool PsgScore::advance(Bytes score, Countdown &clock, bool extraAudio) {
	if (extraAudio && !(_registers[kMixerReg] & kMixerEnable))
		_registers[kMixerReg] = kDefaultMixer;
	for (PsgVoice &voice : _voices)
		if (!tickVoice(score, voice))
			return false;
	if (extraAudio)
		return true;
	for (uint i = kChannels; i < kVoices; ++i)
		if (_voices[i].cursor >> 8)
			return true;
	if (!selectPhrase(score, clock, 0))
		return false;
	for (uint i = kChannels; i < kVoices; ++i)
		if (!tickVoice(score, _voices[i]))
			return false;
	return true;
}

bool PsgScore::tick(Countdown &clock, bool extraAudio, PsgOutput &output) {
	if (!_enabled)
		return true;
	_banks.mapService();
	const bool ok = tickMapped(clock, extraAudio, output);
	_banks.restore();
	return ok;
}

bool PsgScore::tickMapped(Countdown &clock, bool extraAudio, PsgOutput &output) {
	if (!advance(_banks.view(kScoreBase), clock, extraAudio))
		return false;
	mix(extraAudio);
	publish(output);
	return true;
}

bool PsgScore::selectPhrase(Bytes score, Countdown &clock, byte counter) {
	static_assert(ARRAYSIZE(kSinglePhrase) == kTrackCount, "Track count");
	const byte track = _selector < kTrackCount ? _selector : 0;
	uint16 setup = score.getUint16LEAt(kTrackTable - kScoreBase + track * 2);
	const bool single = kSinglePhrase[track];
	if (!single) {
		const uint offset = setup - kScoreBase;
		const uint table = score.getUint16LEAt(offset + kPhrasePointer) - kScoreBase;
		const byte count = score[offset + kPhraseCount];
		const byte index = byte(_step * 2);
		if (_step >= count && (track != 0 || _step != kOpeningStep))
			return false;
		setup = score.getUint16LEAt(table + index);
		if (++_step >= count)
			_step = score[offset + kLoopStep];
		if (setup == kTimerBranch) {
			clock.digits[counter == 1 ? Countdown::kHourTens : Countdown::kSecondTens] = 0;
			return true;
		}
	}
	const uint stride = single ? kStoreStride : kLoadStride;
	for (uint i = 0; i < kChannels; ++i)
		_voices[kChannels + i].start(score.getUint16LEAt(setup - kScoreBase + 1 + stride * i));
	return true;
}

bool PsgScore::selectMusic(Countdown &clock, byte counter) {
	_banks.mapService();
	const bool ok = selectPhrase(_banks.view(kScoreBase), clock, counter);
	_banks.restore();
	return ok;
}

void PsgScore::playEffect(PsgEffect effect) {
	static_assert(ARRAYSIZE(kEffects) == kEffectCount, "Effect count");
	assert(effect < kEffectCount);
	_banks.mapService();
	const Bytes score = _banks.view(kScoreBase);
	const uint vector = kFirstEffect - kScoreBase + effect * kVectorSize;
	const uint setup = score.getUint16LEAt(vector + 1) - kScoreBase;
	const EffectChannels &channels = kEffects[effect];
	for (uint i = 0; i < channels.count; ++i)
		_voices[channels.first + i].start(score.getUint16LEAt(setup + 1 + kStoreStride * i));
	_banks.restore();
}

} // namespace MSX2

} // namespace Labyrinth
