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

#include "labyrinth/labyrinth.h"
#include "labyrinth/loaders/apple2.h"

#include "audio/mixer.h"

#include "backends/keymapper/keymap.h"
#include "backends/keymapper/keymapper.h"

#include "common/archive.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/events.h"
#include "common/fs.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/stream.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "labyrinth/debugger.h"
#include "labyrinth/game/room.h"
#include "labyrinth/game/scene_controller.h"
#include "labyrinth/game/wheel.h"
#include "labyrinth/graphics/c64/intro.h"
#include "labyrinth/loaders/media.h"
#include "labyrinth/resources.h"
#include "labyrinth/town/text.h"
#include "labyrinth/town/town.h"
#include "labyrinth/town/town_printer.h"

namespace Labyrinth {

namespace {

enum {
	kTownComplete = 0xff,
	kTimeExpired = 0,
	kVictory = 2,
	kRestartCard = 0x1f,
	kTimeoutCard = 0x21
};

enum Question {
	kNameQuestion,
	kSexQuestion,
	kColorQuestion
};

static const byte kSlotKeys[] = {kKeySlotOne, kKeySlotTwo, kKeySlotThree,
								 kKeyRestartOne, kKeyRestartTwo, kKeyRestartThree};

static const byte kWheelKeys[] = {kKeyWheelUp, kKeyWheelDown, kKeyWheelSwitch, kKeyDelete, kKeyReturn, kKeyRestart};

static const byte kWalkButtons[] = {kStickLeft, kStickRight, kStickUp, kStickDown, kStickFire};

} // namespace

bool LabyrinthEngine::hasFeature(EngineFeature feature) const {
	return feature == kSupportsLoadingDuringRuntime || feature == kSupportsSavingDuringRuntime ||
		   Engine::hasFeature(feature);
}

bool LabyrinthEngine::canLoadGameStateCurrently(Common::U32String *) {
	return _canLoadSlot;
}

bool LabyrinthEngine::canSaveGameStateCurrently(Common::U32String *) {
	return _atSceneCard;
}

Common::Error LabyrinthEngine::loadGameState(int slot) {
	if (slot < 0 || slot >= kSlotCount)
		return Common::kReadingFailed;
	Common::Error result = Engine::loadGameState(slot);
	if (result.getCode() == Common::kNoError)
		_pendingSlot = slot;
	return result;
}

Common::Error LabyrinthEngine::loadGameStream(Common::SeekableReadStream *stream) {
	GameState state;
	if (!state.readSave(*stream))
		return Common::kReadingFailed;
	state.restorePage();
	Room room;
	if (_platform == Common::kPlatformApple2) {
		AppleLoader loader(_media);
		if ((state.townIntroComplete & 0x80) &&
			!SceneController::prepareRoom(loader, _startup.resident, state.requestedScene, room))
			return Common::kReadingFailed;
	} else if (!SceneController::prepareRoom(_loader, _startup.resident, state.requestedScene, room))
		return Common::kReadingFailed;
	_pendingRestore = state;
	return Common::kNoError;
}

Common::Error LabyrinthEngine::saveGameStream(Common::WriteStream *stream, bool) {
	return _state.writeSave(*stream) ? Common::kNoError : Common::kWritingFailed;
}

Common::Error LabyrinthEngine::saveCurrentSlot() {
	Common::String name = _state.slotName();
	if (name.empty())
		name = Common::String::format("Game %d", _currentSlot + 1);
	return saveGameState(_currentSlot, name);
}

IntroResult LabyrinthEngine::restartTownSlot() {
	if (_debugStart)
		return kIntroRestart;
	if (_platform == Common::kPlatformApple2) {
		_state.restartAppleSlot();
		_state.sealScene();
		return saveCurrentSlot().getCode() == Common::kNoError ? kIntroRestart : kIntroSaveError;
	}
	if (_state.currentScene == kFinalConfrontation) {
		Bytes wheel;
		if (!_loader.loadCastleWheel(wheel) ||
			kWheelBase - kResidentBase + wheel.size() > _startup.resident.program.size())
			return kIntroError;
		memcpy(_startup.resident.program.data() + kWheelBase - kResidentBase, wheel.data(), wheel.size());
	}
	_startup.resident.clearSceneMembers();
	_state.initialize();
	return saveCurrentSlot().getCode() == Common::kNoError ? kIntroRestart : kIntroSaveError;
}

void LabyrinthEngine::pauseEngineIntern(bool pause) {
	Engine::pauseEngineIntern(pause);
	_displayClock.pause(pause, _system->getMillis());
}

bool LabyrinthEngine::advanceDisplay() {
	if (_video.advanceRasterCycles(_displayClock.elapsed(_system->getMillis())))
		return true;
	warning("Labyrinth: unknown resident display IRQ vector $%04x", _video.irqVector());
	return false;
}

bool LabyrinthEngine::restartResident() {
	if (_video.irqEnabled && !advanceDisplay())
		return false;
	_sceneState.bindGame(_startup.resident, _state);
	if (!_sound.restart(_startup.resident, _video))
		return false;
	_displayClock.resume(_system->getMillis());
	return true;
}

Common::Error LabyrinthEngine::openSlot(int slot, bool restart) {
	if (slot < 0 || slot >= kSlotCount)
		return Common::kReadingFailed;
	_currentSlot = slot;
	if (restart) {
		if (!restartResident())
			return Common::kNoGameDataFoundError;
		_state.initialize();
		Common::Error result = saveCurrentSlot();
		if (result.getCode() != Common::kNoError)
			return result;
	}
	if (_pendingSlot != slot && _saveFileMan->exists(getSaveStateName(slot))) {
		Common::Error result = loadGameState(slot);
		if (result.getCode() != Common::kNoError)
			return result;
	}
	if (_pendingSlot == slot) {
		_state = _pendingRestore;
		_pendingSlot = -1;
		return Common::kNoError;
	}
	_state = GameState();
	_state.restorePage();
	return Common::kNoError;
}

int LabyrinthEngine::chooseSlot(bool &restart, SceneController *room, bool writing) {
	Common::Keymap *slots = _system->getEventManager()->getKeymapper()->getKeymap("labyrinth");
	slots->setEnabled(true);
	const int slot = readSlotChoice(restart, room, writing);
	slots->setEnabled(false);
	return slot;
}

int LabyrinthEngine::readSlotChoice(bool &restart, SceneController *room, bool writing) {
	const bool inRoom = room != nullptr;
	Bytes pixels;
	if (!_roster.open(_startup.resident.program, _startup.slots))
		return -1;
	for (int slot = 0; slot < kSlotCount; ++slot) {
		GameState page;
		Common::ScopedPtr<Common::InSaveFile> file(_saveFileMan->openForLoading(getSaveStateName(slot)));
		if (file && !page.readSave(*file))
			warning("Labyrinth: unreadable save in slot %d", slot + 1);
		page.restorePage();
		_roster.setSlot(slot, page);
	}
	restart = false;
	if (!inRoom)
		_video.hideActors();
	if (inRoom) {
		_sceneState.workRam[kKeyQueueLength] = 0;
		if (!_video.openRoomSlots(_roster, _currentSlot, writing) || !_renderer.renderCard(pixels))
			return -1;
	} else if (!_renderer.renderSlots(_roster, _startup.resident.bank, pixels))
		return -1;
	_renderer.setPalette(*_system);
	_renderer.copyToScreen(*_system, pixels);
	_system->updateScreen();
	if (!inRoom)
		_sound.startSong(_startup.slots, kSlotsLoadBase, kSlotMenuSong, true);
	debug(1, "Labyrinth: showing game slots");
	while (!shouldQuit() && _pendingSlot < 0 && !_console->hasJump()) {
		if (room && room->slotAction() == RoomScript::kNoSlot)
			return kCancelledSlot;
		if (!advanceDisplay())
			return -1;
		byte key;
		while (_sceneState.workRam[kKeyQueueLength] && readQueuedKey(_sceneState.workRam, key)) {
			if (inRoom && key == ' ')
				return kCancelledSlot;
			for (uint i = 0; i < ARRAYSIZE(kSlotKeys); ++i) {
				if (kSlotKeys[i] != key)
					continue;
				restart = i >= kSlotCount;
				if (!restart && !inRoom)
					_sound.stopSong();
				_system->fillScreen(0);
				_system->updateScreen();
				if (restart)
					_sound.stopSong();
				return i % kSlotCount;
			}
		}
		Common::Event event;
		if (_system->getEventManager()->pollEvent(event)) {
			debug(3, "Labyrinth: slot event %d action %d", (int)event.type, (int)event.customType);
			if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START &&
				event.customType >= kSelectSlotOne && event.customType <= kRestartSlotThree)
				enqueueKey(_sceneState.workRam, kSlotKeys[event.customType - kSelectSlotOne]);
			else if (inRoom && event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && event.customType == kCancelSlot)
				enqueueKey(_sceneState.workRam, ' ');
			continue;
		}
		_system->delayMillis(10);
	}
	return _pendingSlot;
}

void LabyrinthEngine::readTextKey(const Common::Event &event) {
	if (_platform == Common::kPlatformApple2) {
		if (event.type == Common::EVENT_KEYDOWN) {
			if (event.kbd.keycode == Common::KEYCODE_RETURN || event.kbd.keycode == Common::KEYCODE_KP_ENTER)
				enqueueKey(_sceneState.workRam, kKeyReturn);
			else if (event.kbd.keycode == Common::KEYCODE_BACKSPACE || event.kbd.keycode == Common::KEYCODE_DELETE)
				enqueueKey(_sceneState.workRam, kKeyDelete);
			else if (event.kbd.ascii >= ' ' && event.kbd.ascii < kTextKeyLimit)
				enqueueKey(_sceneState.workRam, event.kbd.ascii);
		}
	} else {
		_sceneState.input.setMatrixKey(event.kbd, event.type == Common::EVENT_KEYDOWN);
	}
}

void LabyrinthEngine::pollTownInput() {
	Common::Event event;
	while (_system->getEventManager()->pollEvent(event)) {
		if (event.type == Common::EVENT_KEYDOWN || event.type == Common::EVENT_KEYUP) {
			readTextKey(event);
			continue;
		}
		const bool pressed = event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START;
		if (!pressed && event.type != Common::EVENT_CUSTOM_ENGINE_ACTION_END)
			continue;
		const uint action = event.customType;
		if (action == kCurtainFire || (action >= kTownStickUp && action <= kTownStickRight)) {
			const byte button = action == kCurtainFire ? kStickFire : 1 << (action - kTownStickUp);
			if (pressed)
				_sceneState.input.portPins &= ~button;
			else
				_sceneState.input.portPins |= button;
		} else if (pressed) {
			if (action >= kWheelUp && action <= kWheelRestart)
				enqueueKey(_sceneState.workRam, kWheelKeys[action - kWheelUp]);
			else if (action >= kSelectSlotOne && action <= kRestartSlotThree)
				enqueueKey(_sceneState.workRam, kSlotKeys[action - kSelectSlotOne]);
			else if (action == kSkipCurtain)
				enqueueKey(_sceneState.workRam, kKeyReturn);
		}
	}
}

bool LabyrinthEngine::advanceTown() {
	pollTownInput();
	if (_platform == Common::kPlatformApple2)
		return true;
	_townCycles += _displayClock.elapsed(_system->getMillis());
	bool frame;
	return _video.advanceToFrame(_townCycles, frame);
}

bool LabyrinthEngine::showTownText(const WordWheels *wheel) {
	if (_platform == Common::kPlatformApple2)
		return showAppleTown(wheel);
	Bytes pixels;
	if (!_renderer.renderTown(wheel, pixels))
		return false;
	_renderer.copyToScreen(*_system, pixels);
	_system->updateScreen();
	return true;
}

bool LabyrinthEngine::finishTownPrint(TownPrinter &printer, const WordWheels *wheel) {
	if (_platform == Common::kPlatformApple2) {
		printer.advance(_video, printer.remaining());
		return true;
	}
	while (printer.busy()) {
		pollTownInput();
		if (shouldQuit() || _pendingSlot >= 0)
			return false;
		if (_console->hasJump()) {
			printer.advance(_video, printer.remaining());
			break;
		}
		_townCycles += _displayClock.elapsed(_system->getMillis());
		if (!_townCycles) {
			_system->delayMillis(1);
			continue;
		}
		const uint budget = MIN<uint64>(_townCycles, printer.remaining());
		uint64 left = budget;
		bool frame;
		if (!_video.advanceToFrame(left, frame))
			return false;
		const uint spent = budget - left;
		printer.advance(_video, spent);
		_townCycles -= spent;
		if (frame && !showTownText(wheel))
			return false;
	}
	return true;
}

bool LabyrinthEngine::printText(TownPrinter &printer, uint16 address, const WordWheels *wheel) {
	return printer.record(_startup.resident.bank, _townOverlay, address, _textColor) && finishTownPrint(printer, wheel);
}

IntroResult LabyrinthEngine::playTown(TownPrinter &printer) {
	WordWheels wheel;
	if (!wheel.open(_wheelRecord, _startup.resident))
		return kIntroError;
	Town town(_townOverlay, _wheelRecord, _state);
	if (town.start() != kTownReady)
		return kIntroError;
	Common::Keymapper *mapper = _system->getEventManager()->getKeymapper();
	Common::Keymap *map = mapper->getKeymap("wordwheel");
	Common::Keymap *curtainMap = mapper->getKeymap("curtain");
	map->setEnabled(true);
	bool ok = true;
	for (uint16 address : town.messages()) {
		if (!printText(printer, address, &wheel)) {
			ok = false;
			break;
		}
	}
	_textColor = 4;
	bool curtain = false, running = true;
	IntroResult result = kIntroDone;
	if (_platform == Common::kPlatformApple2)
		ok = ok && showTownText(&wheel);
	debug(1, "Labyrinth: east sidewalk word wheel");
	while (ok && running && !shouldQuit() && _pendingSlot < 0 && !_console->hasJump()) {
		if (!advanceTown()) {
			ok = false;
			break;
		}
		if (_platform == Common::kPlatformApple2 && !_sceneState.workRam[kKeyQueueLength]) {
			_system->delayMillis(5);
			continue;
		}
		if (curtain) {
			if (_platform == Common::kPlatformApple2) {
				byte key;
				if (_sceneState.workRam[kKeyQueueLength] && readQueuedKey(_sceneState.workRam, key) && key == kKeyReturn)
					break;
			} else if (_sceneState.curtainWaitDone()) {
				break;
			}
		} else {
			byte code;
			while (_sceneState.workRam[kKeyQueueLength] && readQueuedKey(_sceneState.workRam, code)) {
				switch (code) {
				case kKeyWheelUp:
					ok = wheel.move(-1);
					break;
				case kKeyWheelDown:
					ok = wheel.move(1);
					break;
				case ' ':
				case kKeyWheelSwitch:
					ok = wheel.switchWheel();
					break;
				case kKeyDelete:
					wheel.clearPrefix();
					break;
				case kKeyRestart:
					result = restartTownSlot();
					running = false;
					break;
				case kKeyReturn: {
					const TownResult command = town.submit(wheel);
					ok = command != kTownError;
					if (!town.messages().empty() && town.messages().front() == TownData::kCommandEcho)
						_textColor = ResidentVideo::kAnswerInk;
					for (uint16 address : town.messages()) {
						if (!printText(printer, address, &wheel)) {
							ok = false;
							break;
						}
					}
					if (ok && command == kTownCurtain) {
						map->setEnabled(false);
						curtainMap->setEnabled(true);
						_sceneState.workRam[SceneState::kHours] = TownData::kMovieStartHour;
						curtain = true;
						if (_platform != Common::kPlatformApple2) {
							_video.clearWheelColors();
							_sceneState.beginCurtainWait(TownData::kMovieStartHour);
							running = !_sceneState.curtainWaitDone();
						}
						ok = showTownText(nullptr);
						debug(1, "Labyrinth: the lights dim");
					}
					break;
				}
				default:
					if (code < kTextKeyLimit)
						ok = wheel.typeLetter(code, &_video.border);
					break;
				}
				if (!ok || !running || curtain)
					break;
			}
		}
		if (ok)
			ok = showTownText(curtain ? nullptr : &wheel);
		if (!_townCycles && running)
			_system->delayMillis(5);
	}
	map->setEnabled(false);
	curtainMap->setEnabled(false);
	if (_pendingSlot >= 0)
		return kIntroRestart;
	if (!ok)
		return kIntroError;
	if ((curtain || _console->hasJump()) && !shouldQuit()) {
		mapper->getKeymap("townstick")->setEnabled(false);
		if (!town.startMovie(wheel, _startup.resident))
			return kIntroError;
		if (_platform == Common::kPlatformApple2) {
			_state.townIntroComplete = kTownComplete;
			return kIntroMovie;
		}
		_video.finishTownIntro();
		debug(1, "Labyrinth: The Movie Begins");
		return playScenes();
	}
	return result;
}

IntroResult LabyrinthEngine::playScenes(byte scene) {
	if (!advanceDisplay())
		return kIntroError;
	SceneController game(_state, _startup.resident, _video, _loader, &_sound);
	if (!_console->startGame(game, scene))
		return kIntroError;
	_console->setGame(&game);
	const IntroResult result = runScenes(game);
	_console->setGame(nullptr);
	return result;
}

IntroResult LabyrinthEngine::runScenes(SceneController &game, const AppleStartup *apple) {
	Bytes pixels;
	Common::Keymap *map = _system->getEventManager()->getKeymapper()->getKeymap("castlegate");
	map->setEnabled(true);
	bool ok = true;
	uint64 cycles = 0;
	uint64 heldCycles = 0;
	int lastScene = game.scene();
	bool lastCard = false;
	bool hadControl = false;
	while (!shouldQuit() && ok && _pendingSlot < 0) {
		cycles += _displayClock.elapsed(_system->getMillis());
		bool changed = false;
		bool cardOpened = false;
		while (ok && cycles) {
			if (apple) {
				if (game.atCard())
					_speaker.clearPending();
				else
					_speaker.dispatchPending();
				if (_speaker.effectPlaying()) {
					heldCycles += cycles;
					cycles = 0;
					if (heldCycles >= kNtscFrameCycles) {
						heldCycles %= kNtscFrameCycles;
						changed = true;
					}
					break;
				}
				cycles += heldCycles;
				heldCycles = 0;
			}
			bool reachedFrame;
			ok = _video.advanceToFrame(cycles, reachedFrame);
			if (!ok || !reachedFrame)
				break;
			const bool wasVisible = game.cardVisible();
			ok = game.frame();
			cardOpened = ok && !wasVisible && game.cardVisible();
			changed |= !game.atCard() || cardOpened;
			if (cardOpened || game.hasOutcome() || game.slotAction() != RoomScript::kNoSlot)
				break;
		}
		const RoomScript::SlotAction action = game.slotAction();
		if (action == RoomScript::kRestartSlot) {
			map->setEnabled(false);
			_sceneState.input.portPins = 0xff;
			return restartTownSlot();
		}
		if (action == RoomScript::kWriteSlot || action == RoomScript::kReadSlot) {
			const bool writing = action == RoomScript::kWriteSlot;
			Common::Keymap *slots = _system->getEventManager()->getKeymapper()->getKeymap("roomslots");
			map->setEnabled(false);
			_sceneState.input.portPins = 0xff;
			slots->setEnabled(true);
			bool restart = false;
			const int slot = apple ? chooseAppleSlot(*apple, restart, true, writing) : chooseSlot(restart, &game, writing);
			if (apple)
				_displayClock.resume(_system->getMillis());
			slots->setEnabled(false);
			if (shouldQuit() || _pendingSlot >= 0)
				break;
			if (game.slotAction() == RoomScript::kNoSlot) {
				map->setEnabled(true);
				continue;
			}
			if (slot == kCancelledSlot) {
				ok = game.resumeSlotMenu(false);
			} else if (slot < 0) {
				return kIntroError;
			} else if (restart) {
				_currentSlot = slot;
				_sceneState.workRam[SceneState::kMoveTimer] = 0;
				const IntroResult result = restartTownSlot();
				if (result == kIntroRestart) {
					_pendingRestore = _state;
					_pendingRestore.restorePage();
					_pendingSlot = slot;
				}
				return result;
			} else if (writing) {
				const GameState live = _state;
				const byte active = _currentSlot;
				_currentSlot = slot;
				_sceneState.saveSceneItems(_state);
				_state.requestedScene = _state.currentScene;
				_state.currentScene = 1;
				_state.sealScene(true);
				const Common::Error saved = saveCurrentSlot();
				_state = live;
				_currentSlot = active;
				if (saved.getCode() != Common::kNoError)
					return kIntroSaveError;
				ok = game.resumeSlotMenu(true);
			} else {
				if (!_saveFileMan->exists(getSaveStateName(slot))) {
					if (apple) {
						if (!apple->selectSlot(slot, false, _pendingRestore))
							return kIntroError;
					} else {
						_pendingRestore = GameState();
						_pendingRestore.restorePage();
					}
					_pendingSlot = slot;
				} else if (loadGameState(slot).getCode() != Common::kNoError) {
					return kIntroError;
				}
				_startup.resident.clearSceneMembers();
				break;
			}
			map->setEnabled(true);
		}
		if (game.hasOutcome()) {
			_console->setGame(nullptr);
			_sceneState.input.portPins = 0xff;
			_atSceneCard = false;
			map->setEnabled(false);
			if (apple) {
				if (_state.gameOutcome == kTimeExpired && !_video.openMessageCard(kTimeoutCard))
					return kIntroError;
				if (!showAppleScene(*apple, game))
					return kIntroError;
				if (_state.gameOutcome != kVictory && !_speaker.playScore(apple->lossMusic, 0xe3))
					return kIntroError;
				Common::Keymap *ending = _system->getEventManager()->getKeymapper()->getKeymap("ending");
				ending->setEnabled(true);
				bool dismissed = false;
				while (!dismissed && !shouldQuit() && _pendingSlot < 0 && !_console->hasJump()) {
					Common::Event event;
					while (_system->getEventManager()->pollEvent(event))
						if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && event.customType == kDismissEnding)
							dismissed = true;
					_system->delayMillis(10);
				}
				ending->setEnabled(false);
				_speaker.stopSong();
				return kIntroRestart;
			}
			if (!game.render(_renderer, pixels))
				return kIntroError;
			_renderer.copyToScreen(*_system, pixels);
			_system->updateScreen();
			return finishGame(_state.gameOutcome, cycles);
		}
		if (ok && changed && (!game.atCard() || game.cardVisible())) {
			if (apple) {
				ok = showAppleScene(*apple, game);
			} else if (!game.render(_renderer, pixels)) {
				ok = false;
			} else {
				_renderer.copyToScreen(*_system, pixels);
				_system->updateScreen();
			}
			if (ok && cardOpened && !_debugStart && !game.debugEntry()) {
				_state.sealScene();
				if (saveCurrentSlot().getCode() != Common::kNoError) {
					_sceneState.input.portPins = 0xff;
					_atSceneCard = false;
					map->setEnabled(false);
					return kIntroSaveError;
				}
			}
		}
		if (!hadControl && game.canWalk()) {
			hadControl = true;
			debug(1, "Labyrinth: Labyrinth entrance under player control");
		}
		if ((game.cardVisible() || !game.atCard()) && (lastScene != game.scene() || lastCard != game.atCard())) {
			lastScene = game.scene();
			lastCard = game.atCard();
			debug(1, "Labyrinth: scene %d %s", lastScene, lastCard ? "card" : "playfield");
		}
		if (cycles)
			continue;
		_atSceneCard = game.cardVisible();
		Common::Event event;
		while (_system->getEventManager()->pollEvent(event)) {
			if (apple && _speaker.songState() == kSongRunning &&
				(event.type == Common::EVENT_KEYDOWN || event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START)) {
				_speaker.stopSong();
				continue;
			}
			if (game.cardVisible() && event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && event.customType == kSkipCardOrSpeech) {
				game.skipSceneCard();
				continue;
			}
			if (!game.usesRoomWheel() && event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && event.customType == kWheelRestart)
				enqueueKey(_sceneState.workRam, kKeyRestart);
			if (game.usesRoomWheel()) {
				if (event.type == Common::EVENT_KEYDOWN || event.type == Common::EVENT_KEYUP)
					readTextKey(event);
				if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START) {
					if (event.customType >= kWheelUp && event.customType <= kWheelRestart)
						enqueueKey(_sceneState.workRam, kWheelKeys[event.customType - kWheelUp]);
				}
			}
			if ((event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START ||
				 event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_END) &&
				event.customType >= kWalkLeft && event.customType <= kSkipCardOrSpeech) {
				const byte button = kWalkButtons[event.customType - kWalkLeft];
				if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START)
					_sceneState.input.portPins &= ~button;
				else
					_sceneState.input.portPins |= button;
			}
		}
		_system->delayMillis(5);
	}
	_sceneState.input.portPins = 0xff;
	_atSceneCard = false;
	map->setEnabled(false);
	if (_pendingSlot >= 0)
		return kIntroRestart;
	return ok ? kIntroDone : kIntroError;
}

bool LabyrinthEngine::showMessageCard(byte card) {
	Bytes pixels;
	if (!_video.openMessageCard(card) || !_renderer.renderCard(pixels))
		return false;
	_renderer.copyToScreen(*_system, pixels);
	_system->updateScreen();
	return true;
}

IntroResult LabyrinthEngine::finishGame(byte outcome, uint64 cycles) {
	if (outcome == kTimeExpired && !showMessageCard(kTimeoutCard))
		return kIntroError;
	if (outcome != kVictory) {
		Bytes music;
		if (!_loader.loadLossMusic(music) || !_sound.startSong(music, kLossMusicBase, kLossScore))
			return kIntroError;
	}
	Common::Keymap *map = _system->getEventManager()->getKeymapper()->getKeymap("ending");
	map->setEnabled(true);
	bool shown = false;
	byte queueLength = 0;
	IntroResult result = kIntroError;
	while (!shouldQuit() && _pendingSlot < 0 && !_console->hasJump()) {
		const SongState song = outcome == kVictory ? kSongFinished : _sound.songState();
		if (song == kSongError)
			break;
		if (!shown && song == kSongFinished) {
			if (!showMessageCard(kRestartCard))
				break;
			queueLength = _sceneState.workRam[kKeyQueueLength];
			shown = true;
		}
		Common::Event event;
		while (_system->getEventManager()->pollEvent(event)) {
			if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && event.customType == kDismissEnding)
				enqueueKey(_sceneState.workRam, kKeyReturn);
		}
		if (shouldQuit() || _pendingSlot >= 0 || _console->hasJump())
			break;
		if (shown && _sceneState.workRam[kKeyQueueLength] != queueLength) {
			--_sceneState.workRam[kKeyQueueLength];
			_sound.stopSong();
			result = restartTownSlot();
			break;
		}
		cycles += _displayClock.elapsed(_system->getMillis());
		bool reachedFrame;
		if (!_video.advanceToFrame(cycles, reachedFrame))
			break;
		if (!cycles)
			_system->delayMillis(5);
	}
	map->setEnabled(false);
	if (_pendingSlot >= 0 || shouldQuit() || _console->hasJump()) {
		_sound.stopSong();
		return shouldQuit() ? kIntroDone : kIntroRestart;
	}
	return result;
}

IntroResult LabyrinthEngine::runQuestionnaire() {
	using namespace TownData;
	TownPrinter printer;
	_townCycles = 0;
	_townOverlay = _startup.text;
	_textColor = ResidentVideo::kAnswerInk;
	if (_platform == Common::kPlatformApple2) {
		memset(_video.screen, ' ', sizeof(_video.screen));
		memset(_video.cellColors, _textColor, sizeof(_video.cellColors));
	} else {
		_video.beginTownIntro();
	}
	if (!printText(printer, kWelcomeToLabyrinth))
		return kIntroError;
	printer.advanceLine();
	if (!finishTownPrint(printer, nullptr))
		return kIntroError;
	_sceneState.workRam[kKeyQueueLength] = 0;
	_state.initialize();
	if (!loadIntroWheel(_townOverlay, _wheelRecord))
		return kIntroError;
	if (!printText(printer, kAskName))
		return kIntroError;
	TextEntry input;
	Question question = kNameQuestion;
	bool redraw = true;
	debug(1, "Labyrinth: showing name prompt");
	while (!shouldQuit() && _pendingSlot < 0 && !_console->hasJump()) {
		if (!advanceTown())
			return kIntroError;
		while (_pendingSlot < 0) {
			const AnswerResult answer = printer.readAnswer(_video, input, redraw);
			if (answer == kAwaitAnswer)
				break;
			if (answer == kRestartAnswer)
				return restartTownSlot();
			if (!finishTownPrint(printer, nullptr))
				return kIntroError;
			uint16 nextPrompt = 0, correctionText = 0, asideText = 0;
			if (question == kNameQuestion) {
				if (!input.size()) {
					correctionText = kEnterYourName;
					nextPrompt = kAskName;
				} else {
					_state.setName(input);
					question = kSexQuestion;
					nextPrompt = kAskSex;
					debug(1, "Labyrinth: showing sex prompt");
				}
			} else if (question == kSexQuestion) {
				const byte initial = input.at(0);
				AvatarSex sex;
				if (parseAvatarSex(initial, sex)) {
					_state.setSex(sex);
					if (sex == kFemaleAvatar && !applyFemaleText(_townOverlay))
						return kIntroError;
					question = kColorQuestion;
					nextPrompt = kAskFavoriteColor;
					debug(1, "Labyrinth: showing color prompt");
				} else {
					if (initial == 'O' || initial == 'N')
						asideText = kDoubtAnswer;
					nextPrompt = kAskMaleOrFemale;
				}
			} else {
				const int color = parseColorEntry(_startup.resident.bank, _townOverlay, input);
				if (color >= 0) {
					_sceneState.workRam[SceneState::kActorInks] = (byte)color;
					_state.setColor((byte)color);
					debug(1, "Labyrinth: questionnaire complete");
					return playTown(printer);
				}
				correctionText = kListFavoriteColors;
				nextPrompt = kAskFavoriteColor;
			}
			if (asideText && !printText(printer, asideText))
				return kIntroError;
			if (correctionText && !printText(printer, correctionText))
				return kIntroError;
			if (!printText(printer, nextPrompt))
				return kIntroError;
			input.reset();
			redraw = true;
		}
		if (redraw) {
			if (!showTownText(nullptr))
				return kIntroError;
			redraw = false;
		}
		if (!_townCycles)
			_system->delayMillis(5);
	}
	return _pendingSlot >= 0 ? kIntroRestart : kIntroDone;
}

void LabyrinthEngine::initDebugPlayer() {
	_state.initialize();
	_state.setSex(kMaleAvatar);
	_state.clockHours = TownData::kMovieStartHour;
	_state.townIntroComplete = kTownComplete;
	_sceneState.workRam[kKeyQueueLength] = 0;
}

Common::Error LabyrinthEngine::run() {
	_console = new Debugger();
	setDebugger(_console);
	if (_platform == Common::kPlatformApple2)
		return runAppleIntro();

	Common::FSNode dir(ConfMan.getPath("path"));
	MediaInfo sides;
	MediaSources sources;
	if (!mountMedia(dir, _media, sources) || !identifyMedia(_media, sources, sides)) {
		warning("Labyrinth: required original game files were not found");
		return Common::kNoGameDataFoundError;
	}
	debug(1, "Labyrinth: side A source %s, side B source %s",
		  sides.sideA.empty() ? "combined" : sides.sideAPath.toString(Common::Path::kNativeSeparator).c_str(),
		  sides.sideB.empty() ? "combined" : sides.sideBPath.toString(Common::Path::kNativeSeparator).c_str());
	if (!_loader.loadStartup(_startup)) {
		warning("Labyrinth: cannot load the supported side A startup data");
		return Common::kNoGameDataFoundError;
	}
	debug(1, "Labyrinth: loaded and decrypted the startup resources");
	_console->setWorld(_loader, _startup.resident);
	const C64Intro presentation(*_system, *_mixer, _startup, *_console);
	int launcherSlot = ConfMan.hasKey("save_slot") ? ConfMan.getInt("save_slot") : -1;
	if (launcherSlot >= 0) {
		_renderer.setupScreen(*_system);
		Common::Error result = loadGameState(launcherSlot);
		if (result.getCode() != Common::kNoError)
			return result;
	} else if (!presentation.showLogo()) {
		warning("Labyrinth: cannot decode the logo screen");
		return Common::kNoGameDataFoundError;
	}
	if (shouldQuit())
		return Common::kNoError;
	if (launcherSlot < 0 && !_console->hasJump() && !presentation.showTitle()) {
		warning("Labyrinth: cannot decode the title screen");
		return Common::kNoGameDataFoundError;
	}
	if (shouldQuit())
		return Common::kNoError;
	if (!restartResident()) {
		warning("Labyrinth: could not initialize resident game data");
		return Common::kNoGameDataFoundError;
	}
	_sceneState.sound = &_sound;
	if (!_sound.open(_mixer->getOutputRate()))
		warning("Labyrinth: could not open game SID");
	IntroResult intro = kIntroRestart;
	_canLoadSlot = true;

	while (intro == kIntroRestart) {
		bool restart = false;
		int slot = _pendingSlot;
		if (slot < 0 && !_console->hasJump())
			slot = chooseSlot(restart);
		if (_pendingSlot >= 0 || shouldQuit() || _console->hasJump())
			_sound.stopSong();
		if (shouldQuit())
			return Common::kNoError;
		_debugStart = _console->hasJump();
		if (_debugStart) {
			initDebugPlayer();
		} else if (slot < 0) {
			warning("Labyrinth: cannot display game selection");
			return Common::kNoGameDataFoundError;
		} else {
			debug(1, "Labyrinth: selected slot %d%s", slot + 1, restart ? " for restart" : "");
			Common::Error result = openSlot(slot, restart);
			if (result.getCode() != Common::kNoError)
				return result;
		}
		if (_state.townIntroComplete & 0x80) {
			intro = playScenes(_state.requestedScene);
		} else {
			Common::Keymap *stick = _system->getEventManager()->getKeymapper()->getKeymap("townstick");
			stick->setEnabled(true);
			intro = runQuestionnaire();
			stick->setEnabled(false);
			_sceneState.input.portPins = 0xff;
			if (_console->hasJump() && !shouldQuit()) {
				_video.finishTownIntro();
				initDebugPlayer();
				intro = playScenes();
			}
			if (shouldQuit())
				intro = kIntroDone;
			else if (_pendingSlot >= 0)
				intro = kIntroRestart;
		}
		if (intro == kIntroRestart && !restartResident())
			return Common::kNoGameDataFoundError;
		if (intro == kIntroSaveError)
			return Common::kWritingFailed;
		if (intro == kIntroError) {
			warning("Labyrinth: cannot display the introduction");
			return Common::kNoGameDataFoundError;
		}
		if (shouldQuit())
			return Common::kNoError;
	}
	return Common::kNoError;
}

} // namespace Labyrinth
