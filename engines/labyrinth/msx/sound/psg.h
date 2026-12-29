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

#ifndef LABYRINTH_MSX_PSG_H
#define LABYRINTH_MSX_PSG_H

#include "labyrinth/msx/loaders/cartridge.h"

namespace Labyrinth {

namespace MSX2 {

struct Countdown;

enum PsgEffect : byte {
	kCastleShot,
	kCorridorSound,
	kSilentEffect,
	kPickupSound,
	kWindowHit,
	kMovingStones,
	kRockCall,
	kSlasherAlias,
	kSlasherSound,
	kFrontSolo,
	kCutPassage,
	kOpenDoor,
	kCloseDoor,
	kFrontChord,
	kEffectCount
};

struct PsgVoice {
	uint16 cursor = 0;
	byte divider = 0;
	byte note = 0;
	byte duration = 0;
	uint16 period = 0;
	byte volume = 0;
	byte octave = 0;
	byte effect = 0;
	byte rate = 0;
	byte countdown = 0;
	byte started = 0;
	byte rising = 0;
	byte counter = 0;

	void refreshPeriod(Bytes score);
	void applyEffect();
	void stepEnvelope();

	void start(uint16 stream) {
		cursor = stream;
		duration = 0;
	}
};

class PsgOutput {
public:
	virtual ~PsgOutput() {}
	virtual void writeRegister(byte reg, byte value) = 0;
};

class PsgScore {
public:
	enum { kChannels = 3, kVoices = 6, kTrackCount = 14 };
	explicit PsgScore(BankMap &banks) : _banks(banks) {}

	bool selectMusic(Countdown &clock, byte counter);
	void playEffect(PsgEffect effect);
	void enable();
	void mute(PsgOutput &output);
	bool tick(Countdown &clock, bool extraAudio, PsgOutput &output);

	bool _enabled = false;
	byte _phase = 0;
	byte _selector = 0;
	byte _step = 0;
	PsgVoice _voices[kVoices];

private:
	friend class Music;
	bool tickMapped(Countdown &clock, bool extraAudio, PsgOutput &output);
	bool selectPhrase(Bytes score, Countdown &clock, byte counter);
	bool readNote(Bytes score, PsgVoice &voice);
	bool tickVoice(Bytes score, PsgVoice &voice);
	bool advance(Bytes score, Countdown &clock, bool extraAudio);
	void mix(bool extraAudio);
	void publish(PsgOutput &output) const;

	BankMap &_banks;
	byte _registers[13] = {};
};

} // namespace MSX2

} // namespace Labyrinth

#endif
