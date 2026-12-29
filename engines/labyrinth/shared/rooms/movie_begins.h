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

#ifndef LABYRINTH_MOVIE_H
#define LABYRINTH_MOVIE_H

#include "labyrinth/shared/game/state.h"
#include "labyrinth/shared/graphics/resident_video.h"
#include "labyrinth/shared/loaders/resource_layout.h"

namespace Labyrinth {

class ScoreOutput;

class EntranceProgram {
public:
	enum { kGateSong = 0x9200 };

	EntranceProgram(GameState &player, ResidentVideo &video, ScoreOutput *audio, Bytes &overlay)
		: _player(player), _video(video), _sceneState(video.sceneState), _audio(audio), _overlay(overlay) {}
	bool _awaitingExit = false;
	byte cue() const;
	bool closing() const;
	bool update();
	void finishExit();

private:
	GameState &_player;
	ResidentVideo &_video;
	SceneState &_sceneState;
	ScoreOutput *_audio;
	Bytes &_overlay;
	byte &field(uint address) { return _overlay[kPrgHeaderSize + address - kRoomLoadBase]; }
	void animateJarethFace();
	void raisePlayer();
	bool advanceCue();
	void editGateTile(uint table);
	bool runTerrainHook(byte vector);
};

} // namespace Labyrinth

#endif
