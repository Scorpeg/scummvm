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

#include "labyrinth/c64/sound/score.h"

#include "labyrinth/shared/graphics/resident_video.h"

namespace Labyrinth {

namespace {

enum ScoreData {
	kNoEffectQueued = 0xff,
	kEffectQueue = 0x1bb1,
	kChannelControls = 0x1bcd,
	kActiveChannels = 0x1c0a,
	kInstrumentLowTable = 0xe3,
	kInstrumentHighTable = 0xe5,
	kSongDescriptor = 0xe7,
	kSongStatus = 0x0357,
	kPhraseOffset = 0x2512,
	kVoiceCursors = 0xa5,
	kControlRegister = 4,
	kSongStopped = 0xff,
	kFilterRouting = 0x1ba4,
	kVolumeMode = 0x1ba3,
	kVoiceRegisters = 0x1f22,
	kPulseRegisters = 0x1f26,
	kFilterEnableMasks = 0x1f29,
	kFilterClearMasks = 0x1f30,
	kEffectPointersLow = 0x1f33,
	kEffectPointersHigh = 0x1f6e,
	kEffectChannels = 0x1fa9,
	kAttackDecay = 0x1ba5,
	kSustainRelease = 0x1ba8,
	kCallbackLow = 0x1bab,
	kCallbackHigh = 0x1bae,
	kCursorLow = 0x1bb8,
	kCursorHigh = 0x1bbf,
	kChannelFlags = 0x1bc6,
	kOutputHigh = 0x1bd4,
	kOutputLow = 0x1bdb,
	kTicksHigh = 0x1be2,
	kTicksLow = 0x1be9,
	kStepHigh = 0x1bf0,
	kStepLow = 0x1bf7,
	kRepeats = 0x1bfe,
	kCurrentVoice = 0x1c05,
	kCommandBits = 0x1c06,
	kExtraBits = 0x1c07,
	kCommandFlags = 0x1c08,
	kIsVoice = 0x1c09,
	kCommandOffset = 0x1c0b,
	kCommandPointer = 0x9f,
	kPitchTarget = 0xa1,
	kDefaultSong = 0x2679,
	kToneOffset = 0x0ce5,
	kToneStep = 0x0ce6,
	kToneEffect = 0x0ce7,
	kToneIndex = 0x0d27,
	kCpuBank = 1,
	kBankMirror = 0x61,
	kPitchBank = 0x24,
	kGameBank = 0x25,
	kPitchLow = 0xddb4,
	kPitchHigh = 0xdd56
};

enum ScoreCommand {
	kSetGate = 1,
	kEndInstrument = 2,
	kSetFrequency = 4,
	kSetEnvelope = 8,
	kExtraFields = 16,
	kSetWaveform = 32,
	kHoldFrequency = 64,
	kRepeatCommand = 128
};

} // namespace

uint16 ResidentScore::readWord(uint16 address) const {
	return read(address) | (read(address + 1) << 8);
}

void ResidentScore::writeWord(uint16 address, uint16 value) {
	_scoreMemory[address] = byte(value);
	_scoreMemory[uint16(address + 1)] = byte(value >> 8);
}

bool ResidentScore::channelActive(int slot) const {
	return (read(kActiveChannels) & read(kFilterEnableMasks + slot)) != 0;
}

bool ResidentScore::playing() const {
	return !_scoreMemory.empty() && !(read(kSongStatus) & 0x80);
}

bool ResidentScore::songFinished() const {
	return !_scoreMemory.empty() && read(kSongStatus) != 0;
}

uint16 ResidentScore::instrumentAddress(byte id) const {
	return read(readWord(kInstrumentLowTable) + id) | (read(readWord(kInstrumentHighTable) + id) << 8);
}

bool ResidentScore::load(const ResidentImage &resident) {
	if (resident.bank.size() != kRelocatedSize || resident.program.size() < kRelocatedSource - kResidentBase + kRelocatedSize ||
		resident.program.size() > kAddressSpaceSize - kResidentBase)
		return false;
	_scoreMemory.resize(65536);
	memset(_scoreMemory.data(), 0, _scoreMemory.size());
	memcpy(_scoreMemory.data() + kResidentBase, resident.program.data(), resident.program.size());
	memcpy(_scoreMemory.data() + kRelocatedBase, resident.bank.data(), kRelocatedSize);
	_scoreValid = true;
	_sidWrites.clear();
	return true;
}

void ResidentScore::resetChannels(const ResidentVideo &video) {
	if (_scoreMemory.empty())
		return;
	memcpy(_scoreMemory.data(), video.sceneState.workRam, sizeof(video.sceneState.workRam));
	_scoreValid = true;
	stopSong();
}

bool ResidentScore::startSong(const Bytes &overlay, uint16 base, uint16 song) {
	if (_scoreMemory.empty() || overlay.size() < 2 || overlay.size() - 2 > 65536U - base ||
		song < base || uint(song - base) + 6 > overlay.size() - 2)
		return false;
	const uint header = kPrgHeaderSize + song - base;
	if (overlay[header + 5] && header + 10 > overlay.size())
		return false;
	memcpy(_scoreMemory.data() + base, overlay.data() + kPrgHeaderSize, overlay.size() - kPrgHeaderSize);
	enterSong(song);
	return _scoreValid;
}

bool ResidentScore::startDefaultSong() {
	if (_scoreMemory.empty())
		return false;
	enterSong(kDefaultSong);
	return _scoreValid;
}

void ResidentScore::enterSong(uint16 song) {
	writeWord(kSongDescriptor, song);
	stopSong();
	writeWord(kInstrumentLowTable, readWord(song));
	writeWord(kInstrumentHighTable, readWord(song + 2));
	_scoreMemory[kPhraseOffset] = 4;
	_scoreMemory[kSongStatus] = 0;
	nextPhrase();
}

void ResidentScore::write(byte reg, byte value) {
	_sidWrites.push_back(reg);
	_sidWrites.push_back(value);
}

void ResidentScore::writeVoiceControl(int slot) {
	if (slot < 3)
		write(read(kVoiceRegisters + slot) + kControlRegister, read(kChannelControls + slot));
}

void ResidentScore::readFilterSettings(uint16 &commandCursor) {
	_scoreMemory[kFilterRouting] |= read(commandCursor++);
	write(23, _scoreMemory[kFilterRouting]);
	_scoreMemory[kVolumeMode] = read(commandCursor++);
	write(24, read(kVolumeMode));
}

void ResidentScore::stopSong() {
	if (_scoreMemory.empty())
		return;
	writeWord(kInstrumentLowTable, kEffectPointersLow);
	writeWord(kInstrumentHighTable, kEffectPointersHigh);
	for (int slot = 6; slot >= 0; --slot) {
		if (channelActive(slot)) {
			_scoreMemory[kChannelControls + slot] &= read(kSoundStopMask);
			writeVoiceControl(slot);
		}
	}
	_scoreMemory[kSongStatus] = kSongStopped;
	_scoreMemory[kActiveChannels] = 0;
}

void ResidentScore::nextPhrase() {
	const uint16 song = readWord(kSongDescriptor);
	byte offset = read(kPhraseOffset);
	for (uint voice = 0; voice < 3; ++voice) {
		const byte low = read(song + offset++);
		const byte high = read(song + offset++);
		writeWord(kVoiceCursors + 2 * voice, low | (high << 8));
		if (!voice && !high) {
			_scoreMemory[kSongStatus] = kSongStopped;
			stopSong();
			return;
		}
	}
	_scoreMemory[kPhraseOffset] = offset;
}

byte ResidentScore::playEffect(byte id) {
	if (playing() || _scoreMemory.empty())
		return id;
	_scoreMemory[kEffectQueue + 3] = 0;
	const byte slot = read(kEffectChannels + id) ^ 0xff;
	_scoreMemory[kEffectQueue + slot] = id;
	const byte next = id + 1;
	const byte extraChannel = read(kEffectChannels + next);
	if (extraChannel & 0x80)
		return id;
	_scoreMemory[kEffectQueue + extraChannel] = next;
	return next;
}

uint16 ResidentScore::channelWord(uint16 low, uint16 high, byte slot) const {
	return read(low + slot) | (read(high + slot) << 8);
}

void ResidentScore::setChannelWord(uint16 low, uint16 high, byte slot, uint16 value) {
	_scoreMemory[low + slot] = byte(value);
	_scoreMemory[high + slot] = byte(value >> 8);
}

void ResidentScore::setPitch(uint16 instrument, byte pitch) {
	writeWord(kPitchTarget, instrument);
	const byte low = read(kPitchLow + pitch);
	_scoreMemory[uint16(instrument + 6)] = read(kPitchHigh + pitch);
	_scoreMemory[uint16(instrument + 5)] = low;
}

void ResidentScore::playPitchedEffect(byte tone, byte id, byte offset) {
	if (_scoreMemory.empty())
		return;
	_scoreMemory[kToneOffset] = offset;
	_scoreMemory[kToneStep] = tone;
	_scoreMemory[kToneEffect] = id;
	const byte index = 7 * tone + offset;
	_scoreMemory[kToneIndex] = index;
	const uint16 instrument = read(kEffectPointersLow + id) | (read(kEffectPointersHigh + id) << 8);
	_scoreMemory[kBankMirror] = _scoreMemory[kCpuBank] = kPitchBank;
	setPitch(instrument, 99 - index);
	_scoreMemory[kBankMirror] = _scoreMemory[kCpuBank] = kGameBank;
	playEffect(id);
}

void ResidentScore::startVoice(int slot, byte id) {
	_scoreMemory[kCurrentVoice] = slot;
	_scoreMemory[kIsVoice] = slot < 3 ? 0xff : 0;
	uint16 cursor = instrumentAddress(id);
	setChannelWord(kCursorLow, kCursorHigh, slot, cursor);
	writeWord(kCommandPointer, cursor);
	if (slot < 3) {
		_scoreMemory[kCallbackLow + slot] = read(cursor + 1);
		_scoreMemory[kCallbackHigh + slot] = read(cursor + 2);
		if (read(cursor + 3) & 15)
			_scoreMemory[kFilterRouting] |= read(kFilterEnableMasks + slot);
		else
			_scoreMemory[kFilterRouting] &= read(kFilterClearMasks + slot);
		write(23, read(kFilterRouting));
		cursor += 4;
	} else if (slot == 3) {
		readFilterSettings(cursor);
	}
	setChannelWord(kCursorLow, kCursorHigh, slot, cursor);
	_scoreMemory[kActiveChannels] |= read(kFilterEnableMasks + slot);
}

void ResidentScore::readCommand(int slot) {
	for (uint count = 0; _scoreValid && count < 65536; ++count) {
		const uint16 start = channelWord(kCursorLow, kCursorHigh, slot);
		uint16 pos = start;
		writeWord(kCommandPointer, start);
		const byte flags = read(pos++);
		_scoreMemory[kCommandFlags] = _scoreMemory[kChannelFlags + slot] = flags;
		byte &bits = _scoreMemory[kCommandBits];
		bits = flags >> 1;
		if (slot < 3)
			_scoreMemory[kChannelControls + slot] = (read(kChannelControls + slot) & ~kSetGate) | (flags & kSetGate);
		bits >>= 1;
		if (flags & kEndInstrument) {
			writeVoiceControl(slot);
			_scoreMemory[kActiveChannels] -= read(kFilterEnableMasks + slot);
			const byte next = read(pos);
			if (!next)
				return;
			startVoice(slot, next);
			continue;
		}
		bits >>= 1;
		uint16 ticks = 0;
		uint16 step = 0;
		if (flags & kSetFrequency) {
			setChannelWord(kOutputLow, kOutputHigh, slot, readWord(pos));
			pos += 2;
			if (!(flags & kHoldFrequency)) {
				ticks = readWord(pos);
				step = readWord(pos + 2);
				pos += 4;
			}
		}
		setChannelWord(kTicksLow, kTicksHigh, slot, ticks);
		setChannelWord(kStepLow, kStepHigh, slot, step);
		bits >>= 1;
		if (slot < 3 && (flags & kSetEnvelope)) {
			_scoreMemory[kCommandOffset] = byte(pos - start - 1);
			_scoreMemory[kChannelControls + slot] &= ~kSetGate;
			writeVoiceControl(slot);
			_scoreMemory[kAttackDecay + slot] = read(pos++);
			_scoreMemory[kSustainRelease + slot] = read(pos++);
			_scoreMemory[kChannelControls + slot] |= flags & kSetGate;
		}
		bits >>= 1;
		if (flags & kExtraFields) {
			const byte fields = read(pos++);
			_scoreMemory[kExtraBits] = fields >> 3;
			if (slot < 3 && (fields & 1)) {
				const byte reg = read(kPulseRegisters + slot);
				write(reg, read(pos++));
				write(reg + 1, read(pos++));
			}
			if (fields & 2) {
				readFilterSettings(pos);
				write(21, read(pos++));
				write(22, read(pos++));
			}
			if (fields & 4) {
				setChannelWord(kStepLow, kStepHigh, slot, 0);
				setChannelWord(kTicksLow, kTicksHigh, slot, readWord(pos));
				pos += 2;
			}
		}
		if (flags & kSetWaveform)
			_scoreMemory[kChannelControls + slot] = (read(kChannelControls + slot) & 15) | read(pos++);
		bits = 0;
		if (!(flags & kRepeatCommand)) {
			setChannelWord(kCursorLow, kCursorHigh, slot, pos);
			return;
		}
		byte &repeats = _scoreMemory[kRepeats + slot];
		if (repeats == 1) {
			repeats = 0;
			setChannelWord(kCursorLow, kCursorHigh, slot, pos + 2);
		} else {
			const byte back = read(pos++);
			setChannelWord(kCursorLow, kCursorHigh, slot, start - back);
			repeats = repeats ? repeats - 1 : read(pos);
		}
	}
	_scoreValid = false;
}

void ResidentScore::writeVoicePitch(byte slot) {
	const byte base = read(kVoiceRegisters + slot);
	write(base, read(kOutputLow + slot));
	write(base + 1, read(kOutputHigh + slot));
	if (slot < 3) {
		write(base + 5, read(kAttackDecay + slot));
		write(base + 6, read(kSustainRelease + slot));
	}
}

bool ResidentScore::tick() {
	if (_scoreMemory.empty() || !_scoreValid)
		return false;
	uint emptyGroups = 0;
	for (int i = 0; playing() && i < 3; ++i) {
		if (channelActive(i))
			continue;
		const uint16 cursor = readWord(kVoiceCursors + 2 * i);
		const byte id = read(cursor + 1);
		if (!id) {
			if (++emptyGroups > 128)
				return false;
			nextPhrase();
			i = -1;
			continue;
		}
		emptyGroups = 0;
		const uint16 descriptor = instrumentAddress(id);
		const byte pitch = read(cursor);
		_scoreMemory[kCpuBank] = kPitchBank;
		setPitch(descriptor, pitch);
		writeWord(kVoiceCursors + 2 * i, cursor + 2);
		_scoreMemory[kCpuBank] = kGameBank;
		_scoreMemory[kEffectQueue + i] = kNoEffectQueued;
		startVoice(i, id);
		readCommand(i);
	}
	return serviceEffects();
}

bool ResidentScore::serviceEffects() {
	if (_scoreMemory.empty() || !_scoreValid)
		return false;
	for (int i = 6; i >= 0; --i) {
		if (_scoreMemory[kEffectQueue + i] != kNoEffectQueued) {
			const byte id = _scoreMemory[kEffectQueue + i];
			_scoreMemory[kEffectQueue + i] = kNoEffectQueued;
			startVoice(i, id);
			readCommand(i);
		}
	}
	if (!read(kActiveChannels))
		return _scoreValid;
	for (int i = 6; i >= 0; --i) {
		if (!channelActive(i))
			continue;
		_scoreMemory[kCurrentVoice] = i;
		_scoreMemory[kIsVoice] = i < 3 ? 0xff : 0;
		const uint16 ticks = channelWord(kTicksLow, kTicksHigh, i);
		setChannelWord(kTicksLow, kTicksHigh, i, ticks - 1);
		if (ticks) {
			const uint16 value = channelWord(kOutputLow, kOutputHigh, i) + channelWord(kStepLow, kStepHigh, i);
			setChannelWord(kOutputLow, kOutputHigh, i, value);
		} else {
			readCommand(i);
		}
		if (i < 3 && read(kCallbackHigh + i)) {
			writeWord(kCommandPointer, channelWord(kCallbackLow, kCallbackHigh, i));
			_scoreValid = false;
			return false;
		}
		writeVoicePitch(i);
	}
	for (int i = 6; i >= 0; --i) {
		_scoreMemory[kCurrentVoice] = i;
		if (channelActive(i))
			writeVoiceControl(i);
	}
	return _scoreValid;
}

} // namespace Labyrinth
