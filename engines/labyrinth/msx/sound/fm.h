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

#ifndef LABYRINTH_MSX_FM_H
#define LABYRINTH_MSX_FM_H

#include "labyrinth/msx/sound/psg.h"

namespace Labyrinth {

namespace MSX2 {

class FmOutput {
public:
	virtual ~FmOutput() {}
	virtual void writeFm(byte reg, byte value) = 0;
};

class Music {
public:
	enum { kTrackCount = 9, kChannelCount = 6 };

	Music(BankMap &banks, FmOutput &output) : _psg(banks), _banks(banks), _output(output) {}
	void initialize(bool available);
	void resetState();
	bool selectTrack(byte track);
	void startTrack();
	void playTrack(byte track);
	bool playTheme(Countdown &clock, byte selector, byte step = 0);
	void silence(PsgOutput &output);
	void stopTrack();
	bool tick(Countdown &clock, PsgOutput &output);
	byte marker() const { return _marker; }

	bool available() const { return _available; }

	PsgScore _psg;

private:
	struct Channel {
		byte gate = 0;
		byte high = 0;
		byte low = 0;
		byte length = 0;
		byte remaining = 0;
	};

	void resetOutput(Bytes data);
	void loadTrack(Bytes data);
	void restartLoop();
	void keyMask(byte mask);
	bool advanceFm(Bytes data);
	bool playRhythm(Bytes data);
	bool playMelody(Bytes data);

	BankMap &_banks;
	FmOutput &_output;
	Channel _channels[kChannelCount];
	Common::Array<uint16> _returns;
	bool _available = false;
	bool _busy = false;
	bool _playing = false;
	byte _selected = 0;
	byte _current = 0;
	byte _marker = 0;
	uint16 _melodyBase = 0;
	uint16 _melody = 0;
	uint16 _listBase = 0;
	uint16 _list = 0;
	uint16 _rhythm = 0;
	uint16 _nextMelody = 0;
	uint16 _repeatTarget = 0;
	byte _repeat = 0;
	byte _beatWait = 0;
	byte _noteWait = 0;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
