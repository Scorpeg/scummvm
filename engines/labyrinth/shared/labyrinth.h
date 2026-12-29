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

#ifndef LABYRINTH_ENGINE_H
#define LABYRINTH_ENGINE_H

#include "common/archive.h"
#include "common/platform.h"
#include "engines/engine.h"

#include "labyrinth/shared/game/state.h"
#include "labyrinth/c64/graphics/renderer.h"
#include "labyrinth/shared/graphics/resident_video.h"
#include "labyrinth/shared/graphics/timing.h"
#include "labyrinth/shared/input.h"
#include "labyrinth/c64/loaders/c64.h"
#include "labyrinth/shared/loaders/media.h"
#include "labyrinth/shared/loaders/resource_layout.h"
#include "labyrinth/c64/sound/sid.h"
#include "labyrinth/apple2/sound/speaker.h"
#include "labyrinth/shared/startup.h"

namespace Common {
struct Event;
}

namespace Labyrinth {

enum IntroResult {
	kIntroDone,
	kIntroMovie,
	kIntroRestart,
	kIntroSaveError,
	kIntroError
};

struct AppleStartup;
class SceneController;
class Debugger;
class TownPrinter;
class WordWheels;

enum GameAction {
	kSelectSlotOne = 1,
	kSelectSlotTwo,
	kSelectSlotThree,
	kRestartSlotOne,
	kRestartSlotTwo,
	kRestartSlotThree,
	kWheelUp,
	kWheelDown,
	kSwitchWordWheel,
	kWheelClear,
	kWheelAccept,
	kWheelRestart,
	kSkipCurtain,
	kCurtainFire,
	kWalkLeft,
	kWalkRight,
	kWalkToBack,
	kWalkToFront,
	kSkipCardOrSpeech,
	kDismissEnding,
	kCancelSlot,
	kTownStickUp,
	kTownStickDown,
	kTownStickLeft,
	kTownStickRight,
	kToggleSpeaker,
	kPauseSlotMusic,
	kPauseSlotAlt,
	kAppleLeft,
	kAppleUp,
	kAppleRight,
	kAppleDown,
	kAppleUpLeft,
	kAppleUpRight,
	kAppleDownLeft,
	kAppleDownRight
};

class LabyrinthEngine : public Engine {
public:
	LabyrinthEngine(OSystem *system, Common::Platform platform) : Engine(system), _platform(platform), _loader(_media) {}
	Common::Error run() override;
	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave) override;
	Common::Error loadGameState(int slot) override;
	bool hasFeature(EngineFeature feature) const override;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;
	int getAutosaveSlot() const override { return -1; }

private:
	const Common::Platform _platform;
	Debugger *_console = nullptr;
	bool _debugStart = false;
	void initDebugPlayer();
	enum { kCancelledSlot = -2 };
	Common::Error runAppleIntro();
	int chooseAppleSlot(const AppleStartup &data, bool &restart, bool inRoom, bool writing);
	bool showAppleTown(const WordWheels *wheel);
	enum TextMode { kAnswerText, kWheelText, kRoomText, kCurtainText };
	KeyTable _appleKeys;
	bool advanceTown(TextMode mode);
	const AppleStartup *_appleTown = nullptr;
	void pauseEngineIntern(bool pause) override;
	bool advanceDisplay();
	bool showMessageCard(byte card);
	IntroResult finishGame(byte outcome, uint64 cycles);
	IntroResult finishAppleGame(const AppleStartup &data, const SceneController &game);
	bool restartResident();
	IntroResult runScenes(SceneController &game, const AppleStartup *apple = nullptr);
	bool showAppleScene(const AppleStartup &data, const SceneController &game);
	bool drawAppleText(const AppleStartup &data, const WordWheels *wheel, Bytes &pixels);
	IntroResult playScenes(byte scene = kMovieBeginsScene);
	Common::Error saveCurrentSlot();
	Common::Error openSlot(int slot, bool restart);
	int readSlotChoice(bool &restart, SceneController *room, bool writing);
	int chooseSlot(bool &restart, SceneController *room = nullptr, bool writing = false);
	IntroResult runQuestionnaire();
	IntroResult restartTownSlot();
	IntroResult playTown(TownPrinter &printer);
	void queueInput(byte key);
	void readTextKey(const Common::Event &event, TextMode mode);
	void queueRoomKey(byte key);
	void pollTownInput(TextMode mode = kWheelText);
	bool showTownText(const WordWheels *wheel);
	bool finishTownPrint(TownPrinter &printer, const WordWheels *wheel);
	bool printText(TownPrinter &printer, uint16 address, const WordWheels *wheel = nullptr);
	uint64 _townCycles = 0;
	Common::SearchSet _media;
	C64Loader _loader;
	StartupData _startup;
	SceneState _sceneState;
	ResidentVideo _video{_sceneState};
	C64Renderer _renderer{_video};
	DisplayClock _displayClock;
	SlotRoster _roster;
	GameState _state;
	GameState _pendingRestore;
	int _pendingSlot = -1;
	bool _canLoadSlot = false;
	bool _atSceneCard = false;
	C64Sound _sound;
	AppleSpeaker _speaker;
	Bytes _townOverlay;
	Bytes _wheelRecord;
	byte _textColor = 3;

	byte _currentSlot = 0;
};

} // namespace Labyrinth

#endif
