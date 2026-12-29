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

#include "labyrinth/msx/sound/output.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kMasterClock = 3579545,
	kPsgDivider = 2,
	kToneDivider = 8,
	kSampleDivider = kPsgDivider * kToneDivider,
	kToneRate = kMasterClock / kSampleDivider,
	kBatchSize = 256
};

} // namespace

SoundOutput::SoundOutput(Audio::Mixer &mixer, bool useFm) :
	_mixer(mixer), _psg(kToneRate, kMasterClock / kPsgDivider), _rate(mixer.getOutputRate()) {
#ifndef DISABLE_MAME_OPL
	if (useFm) {
		OPL::MAME::OPLBuildTables(OPL::MAME::FMOPL_ENV_BITS_HQ, OPL::MAME::FMOPL_EG_ENT_HQ);
		_fm = OPL::MAME::OPLCreate(OPL_TYPE_YM3526, kMasterClock, _rate);
	}
#endif
	_mixer.playStream(Audio::Mixer::kMusicSoundType, &_handle, this, -1,
					  Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::NO);
}

SoundOutput::~SoundOutput() {
	_mixer.stopHandle(_handle);
#ifndef DISABLE_MAME_OPL
	if (_fm)
		OPL::MAME::OPLDestroy(_fm);
#endif
}

bool SoundOutput::hasFm() const {
#ifndef DISABLE_MAME_OPL
	return _fm != nullptr;
#else
	return false;
#endif
}

void SoundOutput::writeRegister(byte reg, byte value) {
	Common::StackLock lock(_mutex);
	_psg.setReg(reg, value);
}

void SoundOutput::writeFm(byte reg, byte value) {
#ifndef DISABLE_MAME_OPL
	Common::StackLock lock(_mutex);
	if (_fm)
		OPL::MAME::OPLWriteReg(_fm, reg, value);
#endif
}

int SoundOutput::readBuffer(int16 *buffer, int count) {
	Common::StackLock lock(_mutex);
#ifndef DISABLE_MAME_OPL
	if (_fm)
		OPL::MAME::YM3812UpdateOne(_fm, buffer, count);
	else
#endif
		memset(buffer, 0, count * sizeof(*buffer));

	const uint period = _rate * kSampleDivider;
	int16 samples[kBatchSize * 2];
	int dest = 0;
	while (dest < count) {
		const uint frames = MIN<uint>(count - dest, (uint64(kBatchSize + 1) * period - _phase - 1) / kMasterClock);
		const uint batch = (uint64(frames) * kMasterClock + _phase) / period;
		_psg.readBuffer(samples, 2 * batch);
		uint pos = 0;
		for (uint frame = 0; frame < frames; ++frame) {
			_phase += kMasterClock;
			int sum = 0;
			const uint start = pos;
			while (_phase >= period) {
				_phase -= period;
				sum += samples[2 * pos] + samples[2 * pos + 1];
				++pos;
			}
			if (start != pos)
				_sample = sum / (2 * int(pos - start));
			buffer[dest] = CLIP<int>(buffer[dest] + _sample, -32768, 32767);
			++dest;
		}
	}
	return count;
}

} // namespace MSX2

} // namespace Labyrinth
