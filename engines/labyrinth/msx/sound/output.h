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

#ifndef LABYRINTH_MSX_OUTPUT_H
#define LABYRINTH_MSX_OUTPUT_H

#include "audio/mixer.h"
#include "audio/softsynth/ay8912.h"
#include "audio/softsynth/opl/mame.h"
#include "labyrinth/msx/sound/fm.h"

namespace Labyrinth {

namespace MSX2 {

class SoundOutput : public Audio::AudioStream, public PsgOutput, public FmOutput {
public:
	SoundOutput(Audio::Mixer &mixer, bool useFm);
	~SoundOutput() override;
	bool hasFm() const;
	void writeRegister(byte reg, byte value) override;
	void writeFm(byte reg, byte value) override;
	int readBuffer(int16 *buffer, int count) override;
	int getRate() const override { return _rate; }

	bool isStereo() const override { return false; }

	bool endOfData() const override { return false; }

private:
	Audio::Mixer &_mixer;
	Audio::SoundHandle _handle;
	Audio::AY8912Stream _psg;
	Common::Mutex _mutex;
	const int _rate;
	uint _phase = 0;
	int _sample = 0;
#ifndef DISABLE_MAME_OPL
	OPL::MAME::FM_OPL *_fm = nullptr;
#endif
};

} // namespace MSX2

} // namespace Labyrinth

#endif
