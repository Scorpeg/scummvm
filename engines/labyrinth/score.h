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

#ifndef LABYRINTH_SCORE_H
#define LABYRINTH_SCORE_H

#include "labyrinth/resources.h"

namespace Labyrinth {

struct ResidentVideo;

class ScoreOutput {
public:
	virtual ~ScoreOutput() {}
	virtual bool startSong(const Bytes &overlay, uint16 base, uint16 song, bool loop = false) = 0;
	virtual bool startResidentSong() { return false; }
	virtual void stopSong() = 0;
	virtual void playPitchedEffect(byte tone, byte id, byte offset) {}
	virtual void playEffect(byte id) = 0;
	virtual byte playSpeechEffect(byte id) {
		playEffect(id);
		return id;
	}
	virtual void tickFrame() {}
};

class ResidentScore {
public:
	bool load(const ResidentImage &resident);
	void resetChannels(const ResidentVideo &video);
	bool serviceEffects();
	bool startSong(const Bytes &overlay, uint16 base, uint16 song);
	bool startDefaultSong();
	void playPitchedEffect(byte tone, byte id, byte offset);
	void stopSong();
	byte playEffect(byte id);
	bool tick();
	bool playing() const;
	bool songFinished() const;
	const Bytes &memory() const { return _scoreMemory; }
	Bytes sidWrites;

private:
	Bytes _scoreMemory;
	uint16 channelWord(uint16 low, uint16 high, byte slot) const;
	void setChannelWord(uint16 low, uint16 high, byte slot, uint16 value);
	void enterSong(uint16 song);
	void setPitch(uint16 instrument, byte pitch);
	void writeVoicePitch(byte slot);
	bool _scoreValid = true;
	byte read(uint16 address) const { return _scoreMemory[address]; }
	uint16 readWord(uint16 address) const;
	void writeWord(uint16 address, uint16 value);
	bool channelActive(int slot) const;
	uint16 instrumentAddress(byte id) const;
	void write(byte reg, byte value);
	void writeVoiceControl(int slot);
	void readFilterSettings(uint16 &commandCursor);
	void nextPhrase();
	void startVoice(int slot, byte id);
	void readCommand(int slot);
};

} // namespace Labyrinth

#endif
