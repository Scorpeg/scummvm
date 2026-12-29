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

#ifndef LABYRINTH_SOUND_H
#define LABYRINTH_SOUND_H

#include "labyrinth/shared/resources.h"

namespace Labyrinth {

enum SongState {
	kSongRunning,
	kSongFinished,
	kSongError
};

class ScoreOutput {
public:
	virtual ~ScoreOutput() {}
	virtual bool startSong(const Bytes &overlay, uint16 base, uint16 song, bool loop = false) = 0;
	virtual bool startResidentSong() { return false; }

	virtual SongState songState() { return kSongFinished; }

	virtual void clearPending() {}

	virtual void finishRefresh() {}

	virtual void toggleMute() {}
	virtual void stopSong() = 0;
	virtual void playPitchedEffect(byte tone, byte id, byte offset) {}
	virtual void playEffect(byte id) = 0;
	virtual void playDirectEffect(byte id) { playEffect(id); }

	virtual byte playSpeechEffect(byte id) {
		playEffect(id);
		return id;
	}

	virtual void tickFrame() {}
};

} // namespace Labyrinth

#endif
