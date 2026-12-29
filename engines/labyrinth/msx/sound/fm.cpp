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

#include "labyrinth/msx/sound/fm.h"

namespace Labyrinth {

namespace MSX2 {

enum {
	kScoreBase = 0x6000,
	kRhythmStart = 0x6180,
	kInitialPairs = 0x6458,
	kDirectory = 0x67c5,
	kTrackStride = 4,
	kKeyOn = 0x20,
	kPitchLow = 0xa0,
	kPitchHigh = 0xb0,
	kDrums = 0xbd,
	kDrumEnable = 0x20,
	kDrumBits = 0x1f,
	kTrigger = 0x80,
	kTimerControl = 4,
	kTimerStop = 0x78,
	kLevel = 0x43,
	kSkipNote = 0xc0,
	kLength = 0xe0,
	kVolume = 0xe8,
	kWait = 0xf0,
	kSkipByte,
	kMarker,
	kJump,
	kRepeat,
	kClearRepeat,
	kBranch,
	kLoopPoints,
	kReload,
	kReturn,
	kInstrument,
	kWritePair,
	kWriteChannel,
	kCallPhrase,
	kKeyMask,
	kRestart
};

static const byte kPatchRegs[] = {
	0xc0, 0x20, 0x40, 0x60, 0x80, 0x23, 0x43, 0x63, 0x83
};

static byte mapRegister(byte base, byte channel) {
	if (base >= kPitchLow)
		return base + channel;
	if (channel < 3)
		return base + channel;
	return base + channel + (channel < 6 ? 5 : 10);
}

void Music::resetState() {
	_psg._enabled = false;
	_psg._phase = _psg._selector = _psg._step = 0;
	memset(_psg._registers, 0, sizeof(_psg._registers));
	for (PsgVoice &voice : _psg._voices)
		voice = PsgVoice();
	for (Channel &channel : _channels)
		channel = Channel();
	_returns.clear();
	_busy = _playing = false;
	_selected = _current = _marker = 0;
	_melodyBase = _melody = _listBase = _list = _rhythm = 0;
	_nextMelody = _repeatTarget = 0;
	_repeat = _beatWait = _noteWait = 0;
}

void Music::initialize(bool available) {
	_psg._enabled = false;
	_available = available;
	_banks.selectStartup();
	if (!_available)
		return;
	_selected = _current = 0;
	_busy = false;
	resetOutput(_banks.view(kScoreBase));
	for (Channel &channel : _channels) {
		channel = Channel();
		channel.gate = kKeyOn;
	}
}

void Music::resetOutput(Bytes data) {
	_playing = false;
	_marker = 0;
	for (uint i = kInitialPairs - kScoreBase; data[i]; i += 2)
		_output.writeFm(data[i], data[i + 1]);
}

bool Music::selectTrack(byte track) {
	_banks.mapStartup();
	const bool valid = track < kTrackCount;
	if (valid)
		_selected = track;
	_banks.restore();
	return valid;
}

void Music::playTrack(byte track) {
	if (selectTrack(track))
		startTrack();
}

bool Music::playTheme(Countdown &clock, byte selector, byte step) {
	_psg._selector = selector;
	_psg._step = step;
	if (!_psg.selectMusic(clock, 0))
		return false;
	_psg.enable();
	return true;
}

void Music::silence(PsgOutput &output) {
	if (_available)
		stopTrack();
	_psg.mute(output);
}

void Music::startTrack() {
	_banks.mapStartup();
	loadTrack(_banks.view(kScoreBase));
	_banks.restore();
	_psg._enabled = true;
}

void Music::stopTrack() {
	_banks.mapStartup();
	resetOutput(_banks.view(kScoreBase));
	_output.writeFm(kTimerControl, kTimerStop);
	_banks.restore();
}

void Music::loadTrack(Bytes data) {
	resetOutput(data);
	_current = _selected;
	const uint entry = kDirectory - kScoreBase + _current * kTrackStride;
	_melodyBase = data.getUint16LEAt(entry);
	_listBase = data.getUint16LEAt(entry + 2);
	_nextMelody = data.getUint16LEAt(entry + 4);
	_returns.clear();
	restartLoop();
	_playing = true;
	_busy = false;
	_marker = 1;
}

void Music::restartLoop() {
	_melody = _melodyBase;
	_list = _listBase;
	_rhythm = kRhythmStart;
	_repeat = 0;
	_noteWait = _beatWait = 1;
	for (Channel &channel : _channels) {
		channel.gate = kKeyOn;
		channel.length = 0;
	}
}

void Music::keyMask(byte mask) {
	for (uint i = 0; i < kChannelCount; ++i) {
		const bool bit = mask & (1 << i);
		if (mask & kTrigger)
			_channels[i].gate = bit ? kKeyOn : 0;
		if ((mask & kTrigger) ? !bit : bit)
			_output.writeFm(kPitchHigh + i, _channels[i].high);
	}
}

bool Music::playRhythm(Bytes data) {
	if (--_beatWait)
		return true;
	for (uint reads = 0; reads < data.size(); ++reads) {
		const byte reg = data[_rhythm++ - kScoreBase];
		if (reg == kRestart) {
			_rhythm = data.getUint16LEAt(_list - kScoreBase);
			_list += 2;
		} else if (reg & kTrigger) {
			_output.writeFm(kDrums, kDrumEnable);
			_beatWait = data[_rhythm++ - kScoreBase];
			_output.writeFm(kDrums, kDrumEnable | (reg & kDrumBits));
			return true;
		} else {
			_output.writeFm(reg, data[_rhythm++ - kScoreBase]);
		}
	}
	return false;
}

bool Music::playMelody(Bytes data) {
	for (uint i = 0; i < kChannelCount; ++i) {
		Channel &channel = _channels[i];
		if (channel.remaining && !--channel.remaining)
			_output.writeFm(kPitchHigh + i, channel.high);
	}
	if (--_noteWait)
		return true;
	for (uint reads = 0; reads < data.size(); ++reads) {
		const byte op = data[_melody++ - kScoreBase];
		const uint args = _melody - kScoreBase;
		if (op < kSkipNote) {
			const byte index = op >> 5;
			Channel &channel = _channels[index];
			channel.high = op & 31;
			channel.low = data[args];
			++_melody;
			_output.writeFm(kPitchHigh + index, channel.high);
			_output.writeFm(kPitchHigh + index, channel.high | channel.gate);
			_output.writeFm(kPitchLow + index, channel.low);
			channel.remaining = channel.length;
			continue;
		}
		if (op < kLength)
			continue;
		if (op < kWait) {
			const byte index = op & 7;
			if (op >= kVolume) {
				_output.writeFm(mapRegister(kLevel, index), data[args]);
			} else {
				if (index >= kChannelCount)
					return false;
				_channels[index].length = _channels[index].remaining = data[args];
			}
			++_melody;
			continue;
		}
		switch (op) {
		case kWait:
			_noteWait = data[args];
			++_melody;
			return true;
		case kSkipByte:
			++_melody;
			break;
		case kMarker:
			_marker = data[args] ? data[args] : byte(_marker + 1);
			++_melody;
			break;
		case kJump:
			_melody = data.getUint16LEAt(args);
			break;
		case kRepeat:
			if (_repeat) {
				--_repeat;
			} else {
				_repeat = data[args] - 1;
				if (_repeat)
					_repeatTarget = data.getUint16LEAt(args + 1);
			}
			_melody = _repeat ? _repeatTarget : _melody + 3;
			break;
		case kClearRepeat:
			_repeat = 0;
			break;
		case kBranch:
			_melody = data[args] == _repeat ? data.getUint16LEAt(args + 1) : _melody + 3;
			break;
		case kLoopPoints:
			_melodyBase = data.getUint16LEAt(args);
			_listBase = data.getUint16LEAt(args + 2);
			_melody += 4;
			break;
		case kReload:
			loadTrack(data);
			return true;
		case kReturn:
			if (_returns.empty())
				return false;
			_melody = _returns.back();
			_returns.pop_back();
			break;
		case kInstrument: {
			const uint patch = data.getUint16LEAt(args + 1) - kScoreBase;
			for (uint i = 0; i < ARRAYSIZE(kPatchRegs); ++i)
				_output.writeFm(mapRegister(kPatchRegs[i], data[args]), data[patch + i]);
			_melody += 3;
			break;
		}
		case kWritePair:
			_output.writeFm(data[args], data[args + 1]);
			_melody += 2;
			break;
		case kWriteChannel:
			_output.writeFm(mapRegister(data[args + 1], data[args]), data[args + 2]);
			_melody += 3;
			break;
		case kCallPhrase:
			_returns.push_back(_melody + 2);
			_melody = data.getUint16LEAt(args);
			break;
		case kKeyMask:
			keyMask(data[args]);
			++_melody;
			break;
		case kRestart:
			restartLoop();
			return true;
		}
	}
	return false;
}

bool Music::advanceFm(Bytes data) {
	if (_busy || !_playing)
		return true;
	_busy = true;
	const bool ok = playRhythm(data) && playMelody(data);
	_busy = false;
	return ok;
}

bool Music::tick(Countdown &clock, PsgOutput &output) {
	if (!_psg._enabled)
		return true;
	_banks.mapService();
	bool ok = _psg.tickMapped(clock, _available, output);
	if (ok && _available) {
		_banks.mapStartup();
		ok = advanceFm(_banks.view(kScoreBase));
	}
	_banks.restore();
	return ok;
}

} // namespace MSX2

} // namespace Labyrinth
