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

#ifndef LABYRINTH_SCENE_H
#define LABYRINTH_SCENE_H

#include "labyrinth/shared/game/character.h"
#include "labyrinth/shared/game/room.h"
#include "labyrinth/shared/game/room_script.h"
#include "labyrinth/shared/game/state.h"
#include "labyrinth/shared/graphics/resident_video.h"
#include "labyrinth/shared/input.h"
#include "labyrinth/shared/loaders/resource_layout.h"
#include "labyrinth/shared/rooms/movie_begins.h"

namespace Labyrinth {

class Renderer;
class SceneLoader;
class ScoreOutput;

class SceneController {
public:
	SceneController(GameState &player, ResidentImage &resident, ResidentVideo &video, const SceneLoader &loader, ScoreOutput *audio = nullptr)
		: _player(player), _resident(resident), _video(video), _sceneState(video.sceneState), _loader(loader), _audio(audio),
		  _opening(player, video, audio, _overlay), _script(player, resident, video, audio) {
		video.sceneState.bindGame(resident, player);
		if (resident.appleRules && audio)
			_sceneState.sound = audio;
	}
	static bool prepareRoom(const SceneLoader &loader, const ResidentImage &resident, byte scene, Room &room);
	static bool prepareJump(const SceneLoader &loader, const ResidentImage &resident, byte scene, byte entry, Room &room);
	bool load(byte scene = kMovieBeginsScene, byte entry = kNoEntryTile);
	bool canWalk() const { return _entryPhase == kPlayScene && (!_room.usesEntrance() || (_scene == kEntranceGate && (_sceneState.workRam[SceneState::kRiseLock] & 0x80) && !_opening.closing())); }
	bool waitingForRoom() const {
		return _script.waitingForTunnel() || _script.waitingForRescue() || _script.waitingForClock() ||
		       _script.waitingForFall() || _opening.awaitingExit;
	}
	bool messageVisible() const { return _script.cardVisible(); }
	const WordWheels &wheel() const { return _script.wheel(); }
	const WordWheels *visibleWheel() const {
		if (_appleWheelCleared)
			return nullptr;
		return _entryPhase == kPlayScene && !_room.usesEntrance() && (_resident.appleRules || _script.ready()) ? &_script.wheel() : nullptr;
	}
	bool usesRoomWheel() const { return _entryPhase == kPlayScene && _script.ready(); }
	bool frame();
	char mapSuffix(byte scene) const { return Room::mapSuffix(_resident, scene); }
	bool jumpToScene(byte scene, byte entry);
	bool debugEntry() const { return _debugEntry; }
	bool giveItem(byte item, byte amount) { return usesRoomWheel() && !_script.cardVisible() && _script.giveItem(item, amount); }
	void setGoblinCapture(bool enabled) { _script.setGoblinCapture(enabled); }
	void skipSceneCard() {
		if (_entryPhase == kShowCard)
			_cardFrames = 1;
	}
	RoomScript::SlotAction slotAction() const { return _script.slotAction; }
	bool resumeSlotMenu(bool saved);
	bool hasOutcome() const { return _hasOutcome; }
	bool render(const Renderer &renderer, Bytes &pixels) const;
	byte cue() const { return _room.usesEntrance() ? _opening.cue() : 0; }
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
	bool updateActors();
	bool finishRoomTick();
	bool _debugEntry = false;
	bool _resumeRoom = false;
	EntryPhase _entryPhase = kBlankScene;
	bool startScene(byte scene);
	void enterScene(byte scene, bool debug);
	GameState &_player;
	ResidentImage &_resident;
	ResidentVideo &_video;
	SceneState &_sceneState;
	const SceneLoader &_loader;
	ScoreOutput *_audio;
	Bytes _overlay;
	EntranceProgram _opening;
	RoomScript _script;
	Room _room;
	CharacterResource _avatar, _npc;
	byte _scene = kMovieBeginsScene;
	bool _hasOutcome = false;
	bool _appleSecondPage = false;
	bool _appleWheelCleared = false;
	bool _membersLoaded = false;
	int _cardFrames = 0;
	bool loadSceneMembers();
	bool loadRoomData();
	void saveClock();
};

} // namespace Labyrinth

#endif
