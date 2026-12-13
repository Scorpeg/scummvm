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

#ifndef LABYRINTH_GATE_H
#define LABYRINTH_GATE_H

#include "labyrinth/character.h"
#include "labyrinth/hallway.h"
#include "labyrinth/input.h"
#include "labyrinth/resident_video.h"
#include "labyrinth/room.h"
#include "labyrinth/state.h"

namespace Labyrinth {

class ScoreOutput;

class EntranceProgram {
public:
	EntranceProgram(GameState &player, ResidentVideo &video, ScoreOutput *audio)
		: _player(player), _video(video), _audio(audio) {}
	Bytes image;
	bool awaitingExit = false;
	byte cue() const;
	bool closing() const;
	bool update();
	void finishExit();

private:
	GameState &_player;
	ResidentVideo &_video;
	ScoreOutput *_audio;
	byte &field(uint address) { return image[kPrgHeaderSize + address - kRoomLoadBase]; }
	void animateJarethFace();
	void raisePlayer();
	bool advanceCue();
	void editGateTile(uint table);
	bool runTerrainHook(byte vector);
};

class LabyrinthEntrance {
public:
	LabyrinthEntrance(GameState &player, ResidentImage &resident, ResidentVideo &video, ScoreOutput *audio = nullptr)
		: _player(player), _resident(resident), _video(video), _program(player, video, audio), _hallway(player, resident, video, audio), _map(video.sceneMap) { video.bindGame(resident, player); }
	bool load(const Common::Archive &media, byte scene = 0);
	bool canWalk() const { return _entryPhase == kPlayScene && (_scene >= 2 || (_scene == 1 && (_video.workRam[ResidentVideo::kRiseLock] & 0x80) && !_program.closing())); }
	bool usesRoomWheel() const { return _scene >= 2 && _entryPhase == kPlayScene && _hallway.ready(); }
	bool frame();
	Hallway::SlotAction slotAction() const { return _hallway.slotAction; }
	bool resumeSlotMenu(bool saved);
	bool hasOutcome() const { return _hasOutcome; }
	bool render(Bytes &pixels) const;
	byte cue() const { return _scene < 2 ? _program.cue() : 0; }
	byte scene() const { return _scene; }
	bool atCard() const { return _entryPhase != kPlayScene; }
	bool cardVisible() const { return _entryPhase == kShowCard || _entryPhase == kClearCard; }

private:
	enum EntryPhase {
		kBlankScene,
		kShowCard,
		kClearCard,
		kPlayScene
	};

	bool refreshScene();
	bool finishGateTick();
	bool finishHallwayTick();
	bool _resumeHallway = false;
	EntryPhase _entryPhase = kBlankScene;
	void startScene(byte scene);
	GameState &_player;
	const ResidentImage &_resident;
	ResidentVideo &_video;
	EntranceProgram _program;
	Hallway _hallway;
	Bytes &_map;
	const Common::Archive *_media = nullptr;
	Room _room;
	CharacterResource _avatar, _jareth;
	byte _scene = 0;
	bool _hasOutcome = false;
	bool _membersLoaded = false;
	int _cardFrames = 0;
	bool readEntranceMap();
	bool runGateMotionHook(byte vector);
	void saveClock();
};

} // namespace Labyrinth

#endif
