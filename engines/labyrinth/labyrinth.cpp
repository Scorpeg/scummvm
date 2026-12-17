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

#include "engines/util.h"

#include "graphics/paletteman.h"

#include "labyrinth/debugger.h"
#include "labyrinth/logo_audio.h"
#include "labyrinth/media.h"
#include "labyrinth/resources.h"
#include "labyrinth/room.h"
#include "labyrinth/scene_controller.h"
#include "labyrinth/startup_clock.h"
#include "labyrinth/text.h"
#include "labyrinth/timing.h"
#include "labyrinth/town.h"
#include "labyrinth/town_printer.h"
#include "labyrinth/wheel.h"

namespace Labyrinth {

namespace {

enum LogoFrame {
	kBlackFrame = -3,
	kBrownFrame,
	kLogoFrame
};

enum {
	kCastleWheel = 0x8f2b
};

enum {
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

static const byte kC64Palette[] = {
	0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x96, 0x28, 0x2e, 0x5b, 0xd6, 0xce,
	0x9f, 0x2d, 0xad, 0x41, 0xb9, 0x36, 0x27, 0x24, 0xc4, 0xef, 0xf3, 0x47,
	0x9f, 0x48, 0x15, 0x5e, 0x35, 0x00, 0xda, 0x5f, 0x66, 0x47, 0x47, 0x47,
	0x78, 0x78, 0x78, 0x91, 0xff, 0x84, 0x68, 0x64, 0xff, 0xae, 0xae, 0xae};

static const int kCancelledSlot = -2;

static const byte kSlotKeys[] = {kKeySlotOne, kKeySlotTwo, kKeySlotThree,
								 kKeyRestartOne, kKeyRestartTwo, kKeyRestartThree};

static const byte kWheelKeys[] = {kKeyWheelUp, kKeyWheelDown, kKeyWheelSwitch, kKeyDelete, kKeyReturn, kKeyRestart};

static const byte kWalkButtons[] = {kStickLeft, kStickRight, kStickUp, kStickDown, kStickFire};

} // namespace

bool LabyrinthEngine::showLogo() {
	Bytes bitmap, background, pixels;
	uint32 bitmapReadCycles;
	if (!decodeLogoBitmap(_startup.logo, bitmap, &bitmapReadCycles) || !renderLogoBitmap(bitmap, background))
		return false;
	initGraphics(kScreenWidth, kScreenHeight);
	_system->getPaletteManager()->setPalette(kC64Palette, 0, 16);
	if (!_startup.publisher.empty()) {
		if (!renderPublisher(_startup.publisher, pixels))
			return false;
		_system->copyRectToScreen(pixels.data(), kScreenWidth, 0, 0, kScreenWidth, kScreenHeight);
		_system->updateScreen();
		const uint32 start = _system->getMillis();
		const uint32 duration = cyclesToMillis(kPublisherCycles);
		while (!shouldQuit()) {
			Common::Event event;
			while (_system->getEventManager()->pollEvent(event)) {
			}
			const uint32 elapsed = _system->getMillis() - start;
			if (elapsed >= duration)
				break;
			_system->delayMillis(MIN<uint32>(5, duration - elapsed));
		}
		if (shouldQuit())
			return true;
	}
	LogoScore score;
	const uint phase = _startup.publisher.empty() ? kLogoEntryPhase : kRetailLogoPhase;
	if (!score.load(_startup.logo, phase, bitmapReadCycles))
		return false;
	const uint32 duration = cyclesToMillis(score.duration());
	LogoSound sound(score);
	if (!sound.start(_mixer->getOutputRate()))
		warning("Labyrinth: could not start logo sound");
	const uint32 start = _system->getMillis();
	int previous = kBlackFrame;
	_system->fillScreen(0);
	_system->updateScreen();
	while (!shouldQuit()) {
		const uint32 elapsed = _system->getMillis() - start;
		if (elapsed >= duration)
			break;
		int sprite = kLogoFrame;
		uint32 next = duration;
		if (elapsed < cyclesToMillis(score.borderStart())) {
			sprite = kBlackFrame;
			next = cyclesToMillis(score.borderStart());
		} else if (elapsed < cyclesToMillis(score.displayStart())) {
			sprite = kBrownFrame;
			next = cyclesToMillis(score.displayStart());
		} else {
			for (uint i = 0; i < 9; ++i) {
				const uint32 transition = cyclesToMillis(score.spriteStart(i));
				if (elapsed < transition) {
					next = transition;
					break;
				}
				sprite = i < 8 ? int(i) : kLogoFrame;
			}
		}
		if (sprite != previous) {
			if (sprite == kBrownFrame) {
				_system->fillScreen(kLogoGroundColor);
			} else {
				pixels = background;
				if (sprite >= 0 && !overlayLogoSprite(_startup.logo, (byte)sprite, pixels))
					return false;
				_system->copyRectToScreen(pixels.data(), kScreenWidth, 0, 0, kScreenWidth, kScreenHeight);
			}
			_system->updateScreen();
			previous = sprite;
		}
		Common::Event event;
		while (_system->getEventManager()->pollEvent(event)) {
		}
		_system->updateScreen();
		const uint32 now = _system->getMillis() - start;
		if (now < next)
			_system->delayMillis(MIN<uint32>(5, next - now));
	}
	_system->fillScreen(0);
	_system->updateScreen();
	return true;
}

bool LabyrinthEngine::showTitle() {
	Bytes screen, font, pixels;
	uint32 readCycles;
	if (!decodeTitle(_startup.title, screen, font, &readCycles) || !renderTitle(screen, font, pixels))
		return false;
	initGraphics(kScreenWidth, kScreenHeight);
	_system->getPaletteManager()->setPalette(kC64Palette, 0, 16);
	_system->fillScreen(0);
	_system->updateScreen();
	const uint32 prepCycles = titleSetupCycles(readCycles);
	const uint phase = _startup.publisher.empty() ? kTitleEntryPhase : kRetailTitlePhase;
	const uint32 displayPhase = (phase + prepCycles) % kNtscFrameCycles;
	const uint32 enable = cyclesToMillis(prepCycles);
	const uint32 duration = cyclesToMillis(prepCycles + titleDuration(displayPhase));
	const uint32 start = _system->getMillis();
	bool displayed = false;
	while (!shouldQuit() && _system->getMillis() - start < duration) {
		if (!displayed && _system->getMillis() - start >= enable) {
			_system->copyRectToScreen(pixels.data(), kScreenWidth, 0, 0, kScreenWidth, kScreenHeight);
			displayed = true;
		}
		Common::Event event;
		while (_system->getEventManager()->pollEvent(event)) {
		}
		_system->updateScreen();
		const uint32 elapsed = _system->getMillis() - start;
		const uint32 next = displayed ? duration : enable;
		if (elapsed < next) {
			const uint32 left = next - elapsed;
			_system->delayMillis(left < 10 ? left : 10);
		}
	}
	_system->fillScreen(0);
	_system->updateScreen();
	return true;
}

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
	if (!SceneController::prepareRoom(SearchMan, _startup.resident, state.get(kRequestedScene), room))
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
	if (_state.get(kCurrentScene) == kFinalConfrontation) {
		Bytes program, wheel;
		if (!readPrgMember(SearchMan, "UQ", program) ||
			!copyWheelTemplate(program, kPrgHeaderSize + kCastleWheel - kRoomLoadBase, wheel) ||
			kWheelBase - kResidentBase + wheel.size() > _startup.resident.program.size())
			return kIntroError;
		memcpy(_startup.resident.program.data() + kWheelBase - kResidentBase, wheel.data(), wheel.size());
	}
	_video.clearSceneMembers();
	_state.initialize();
	return saveCurrentSlot().getCode() == Common::kNoError ? kIntroRestart : kIntroSaveError;
}

void LabyrinthEngine::pauseEngineIntern(bool pause) {
	Engine::pauseEngineIntern(pause);
	const uint32 now = _system->getMillis();
	if (pause)
		_pauseMillis = now;
	else
		_rasterMillis += now - _pauseMillis;
}

uint64 LabyrinthEngine::elapsedDisplayCycles() {
	const uint32 now = _system->getMillis();
	const uint64 cycles = uint64(now - _rasterMillis) * kNtscClock + _rasterRemainder;
	_rasterMillis = now;
	_rasterRemainder = cycles % 1000;
	return cycles / 1000;
}

bool LabyrinthEngine::advanceDisplay() {
	if (_video.advanceRasterCycles(elapsedDisplayCycles()))
		return true;
	warning("Labyrinth: unknown resident display IRQ vector $%04x", _video.irqVector());
	return false;
}

bool LabyrinthEngine::restartResident() {
	if (_video.irqEnabled && !advanceDisplay())
		return false;
	_video.bindGame(_startup.resident, _state);
	if (!_sound.restart(_startup.resident, _video))
		return false;
	_rasterMillis = _system->getMillis();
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

int LabyrinthEngine::chooseSlot(bool &restart, bool inRoom, bool writing) {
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
		_video.workRam[kKeyQueueLength] = 0;
		if (!_video.openRoomSlots(_roster, _currentSlot, writing) || !_video.renderCardField(pixels))
			return -1;
	} else if (!_roster.render(_startup.resident.bank, pixels))
		return -1;
	_system->getPaletteManager()->setPalette(kC64Palette, 0, 16);
	_system->copyRectToScreen(pixels.data(), kScreenWidth, 0, 0, kScreenWidth, kScreenHeight);
	_system->updateScreen();
	if (!inRoom)
		_sound.startSong(_startup.slots, kSlotsLoadBase, kSlotMenuSong, true);
	debug(1, "Labyrinth: showing game slots");
	while (!shouldQuit() && _pendingSlot < 0) {
		if (!advanceDisplay())
			return -1;
		byte key;
		while (_video.workRam[kKeyQueueLength] && readQueuedKey(_video.workRam, key)) {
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
				enqueueKey(_video.workRam, kSlotKeys[event.customType - kSelectSlotOne]);
			else if (inRoom && event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && event.customType == kCancelSlot)
				enqueueKey(_video.workRam, ' ');
			continue;
		}
		_system->delayMillis(10);
	}
	return _pendingSlot;
}

void LabyrinthEngine::pollTownInput() {
	Common::Event event;
	while (_system->getEventManager()->pollEvent(event)) {
		if (event.type == Common::EVENT_KEYDOWN || event.type == Common::EVENT_KEYUP) {
			_video.input.setMatrixKey(event.kbd, event.type == Common::EVENT_KEYDOWN);
			continue;
		}
		const bool pressed = event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START;
		if (!pressed && event.type != Common::EVENT_CUSTOM_ENGINE_ACTION_END)
			continue;
		const uint action = event.customType;
		if (action == kCurtainFire || (action >= kTownStickUp && action <= kTownStickRight)) {
			const byte button = action == kCurtainFire ? kStickFire : 1 << (action - kTownStickUp);
			if (pressed)
				_video.input.portPins &= ~button;
			else
				_video.input.portPins |= button;
		} else if (pressed) {
			if (action >= kWheelUp && action <= kWheelRestart)
				enqueueKey(_video.workRam, kWheelKeys[action - kWheelUp]);
			else if (action >= kSelectSlotOne && action <= kRestartSlotThree)
				enqueueKey(_video.workRam, kSlotKeys[action - kSelectSlotOne]);
			else if (action == kSkipCurtain)
				enqueueKey(_video.workRam, kKeyReturn);
		}
	}
}

bool LabyrinthEngine::showTownText(const WordWheels *wheel) {
	Bytes pixels;
	if (!_video.renderTextPanel(pixels))
		return false;
	if (wheel)
		renderWheelRows(_startup.resident.bank, wheel->cells(), wheel->colors(), pixels);
	_system->copyRectToScreen(pixels.data(), kScreenWidth, 0, 0, kScreenWidth, kScreenHeight);
	_system->updateScreen();
	return true;
}

bool LabyrinthEngine::finishTownPrint(TownPrinter &printer, const WordWheels *wheel) {
	while (printer.busy()) {
		pollTownInput();
		if (shouldQuit() || _pendingSlot >= 0)
			return false;
		_townCycles += elapsedDisplayCycles();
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
	debug(1, "Labyrinth: east sidewalk word wheel");
	while (ok && running && !shouldQuit() && _pendingSlot < 0) {
		pollTownInput();
		_townCycles += elapsedDisplayCycles();
		bool frame;
		if (!_video.advanceToFrame(_townCycles, frame)) {
			ok = false;
			break;
		}
		if (curtain) {
			if (_video.curtainWaitDone())
				break;
		} else {
			byte code;
			while (_video.workRam[kKeyQueueLength] && readQueuedKey(_video.workRam, code)) {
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
						_video.clearWheelColors();
						_video.workRam[ResidentVideo::kHours] = TownData::kMovieStartHour;
						_video.beginCurtainWait(TownData::kMovieStartHour);
						curtain = true;
						running = !_video.curtainWaitDone();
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
	if (curtain && !shouldQuit()) {
		mapper->getKeymap("townstick")->setEnabled(false);
		if (!town.startMovie(wheel, _startup.resident))
			return kIntroError;
		_video.finishTownIntro();
		debug(1, "Labyrinth: The Movie Begins");
		return playScenes();
	}
	return result;
}

IntroResult LabyrinthEngine::playScenes(byte scene) {
	if (!advanceDisplay())
		return kIntroError;
	SceneController game(_state, _startup.resident, _video, &_sound);
	if (!game.load(SearchMan, scene))
		return kIntroError;
	Debugger *debugger = static_cast<Debugger *>(getDebugger());
	debugger->setGame(&game);
	const IntroResult result = runScenes(game);
	debugger->setGame(nullptr);
	return result;
}

IntroResult LabyrinthEngine::runScenes(SceneController &game) {
	Bytes pixels;
	Common::Keymap *map = _system->getEventManager()->getKeymapper()->getKeymap("castlegate");
	map->setEnabled(true);
	bool ok = true;
	uint64 cycles = 0;
	int lastScene = game.scene();
	bool lastCard = false;
	bool hadControl = false;
	while (!shouldQuit() && ok && _pendingSlot < 0) {
		cycles += elapsedDisplayCycles();
		bool changed = false;
		bool cardOpened = false;
		while (ok && cycles) {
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
			_video.input.portPins = 0xff;
			return restartTownSlot();
		}
		if (action == RoomScript::kWriteSlot || action == RoomScript::kReadSlot) {
			const bool writing = action == RoomScript::kWriteSlot;
			Common::Keymap *slots = _system->getEventManager()->getKeymapper()->getKeymap("roomslots");
			map->setEnabled(false);
			_video.input.portPins = 0xff;
			slots->setEnabled(true);
			bool restart = false;
			const int slot = chooseSlot(restart, true, writing);
			slots->setEnabled(false);
			if (shouldQuit() || _pendingSlot >= 0)
				break;
			if (slot == kCancelledSlot) {
				ok = game.resumeSlotMenu(false);
			} else if (slot < 0) {
				return kIntroError;
			} else if (restart) {
				_currentSlot = slot;
				_video.workRam[ResidentVideo::kMoveTimer] = 0;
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
				_video.saveSceneItems(_state);
				_state.set(kRequestedScene, _state.get(kCurrentScene));
				_state.set(kCurrentScene, 1);
				_state.sealScene(true);
				const Common::Error saved = saveCurrentSlot();
				_state = live;
				_currentSlot = active;
				if (saved.getCode() != Common::kNoError)
					return kIntroSaveError;
				ok = game.resumeSlotMenu(true);
			} else {
				if (!_saveFileMan->exists(getSaveStateName(slot))) {
					_pendingRestore = GameState();
					_pendingRestore.restorePage();
					_pendingSlot = slot;
				} else if (loadGameState(slot).getCode() != Common::kNoError) {
					return kIntroError;
				}
				_video.clearSceneMembers();
				break;
			}
			map->setEnabled(true);
		}
		if (game.hasOutcome()) {
			_video.input.portPins = 0xff;
			_atSceneCard = false;
			map->setEnabled(false);
			if (!game.render(pixels))
				return kIntroError;
			_system->copyRectToScreen(pixels.data(), kScreenWidth, 0, 0, kScreenWidth, kScreenHeight);
			_system->updateScreen();
			return finishGame(_state.get(kGameOutcome), cycles);
		}
		if (ok && changed && (!game.atCard() || game.cardVisible())) {
			ok = game.render(pixels);
			if (ok) {
				_system->copyRectToScreen(pixels.data(), kScreenWidth, 0, 0, kScreenWidth, kScreenHeight);
				_system->updateScreen();
				if (cardOpened && !game.debugEntry()) {
					_state.sealScene();
					if (saveCurrentSlot().getCode() != Common::kNoError) {
						_video.input.portPins = 0xff;
						_atSceneCard = false;
						map->setEnabled(false);
						return kIntroSaveError;
					}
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
			if (game.cardVisible() && event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && event.customType == kSkipCardOrSpeech) {
				game.skipSceneCard();
				continue;
			}
			if (!game.usesRoomWheel() && event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && event.customType == kWheelRestart)
				enqueueKey(_video.workRam, kKeyRestart);
			if (game.usesRoomWheel()) {
				if (event.type == Common::EVENT_KEYDOWN || event.type == Common::EVENT_KEYUP)
					_video.input.setMatrixKey(event.kbd, event.type == Common::EVENT_KEYDOWN);
				if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START) {
					if (event.customType >= kWheelUp && event.customType <= kWheelRestart)
						enqueueKey(_video.workRam, kWheelKeys[event.customType - kWheelUp]);
				}
			}
			if ((event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START ||
				 event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_END) &&
				event.customType >= kWalkLeft && event.customType <= kSkipCardOrSpeech) {
				const byte button = kWalkButtons[event.customType - kWalkLeft];
				if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START)
					_video.input.portPins &= ~button;
				else
					_video.input.portPins |= button;
			}
		}
		_system->delayMillis(5);
	}
	_video.input.portPins = 0xff;
	_atSceneCard = false;
	map->setEnabled(false);
	if (_pendingSlot >= 0)
		return kIntroRestart;
	return ok ? kIntroDone : kIntroError;
}

bool LabyrinthEngine::showMessageCard(byte card) {
	Bytes pixels;
	if (!_video.openMessageCard(card) || !_video.renderCardField(pixels))
		return false;
	_system->copyRectToScreen(pixels.data(), kScreenWidth, 0, 0, kScreenWidth, kScreenHeight);
	_system->updateScreen();
	return true;
}

IntroResult LabyrinthEngine::finishGame(byte outcome, uint64 cycles) {
	if (outcome == kTimeExpired && !showMessageCard(kTimeoutCard))
		return kIntroError;
	if (outcome != kVictory) {
		Bytes music;
		if (!readPrgMember(SearchMan, "LR", music) || !_sound.startSong(music, kLossMusicBase, kLossScore))
			return kIntroError;
	}
	Common::Keymap *map = _system->getEventManager()->getKeymapper()->getKeymap("ending");
	map->setEnabled(true);
	bool shown = false;
	byte queueLength = 0;
	IntroResult result = kIntroError;
	while (!shouldQuit() && _pendingSlot < 0) {
		const SongState song = outcome == kVictory ? kSongFinished : _sound.songState();
		if (song == kSongError)
			break;
		if (!shown && song == kSongFinished) {
			if (!showMessageCard(kRestartCard))
				break;
			queueLength = _video.workRam[kKeyQueueLength];
			shown = true;
		}
		Common::Event event;
		while (_system->getEventManager()->pollEvent(event)) {
			if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && event.customType == kDismissEnding)
				enqueueKey(_video.workRam, kKeyReturn);
		}
		if (shouldQuit() || _pendingSlot >= 0)
			break;
		if (shown && _video.workRam[kKeyQueueLength] != queueLength) {
			--_video.workRam[kKeyQueueLength];
			_sound.stopSong();
			result = restartTownSlot();
			break;
		}
		cycles += elapsedDisplayCycles();
		bool reachedFrame;
		if (!_video.advanceToFrame(cycles, reachedFrame))
			break;
		if (!cycles)
			_system->delayMillis(5);
	}
	map->setEnabled(false);
	if (_pendingSlot >= 0 || shouldQuit()) {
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
	_video.beginTownIntro();
	if (!printText(printer, kWelcomeToLabyrinth))
		return kIntroError;
	printer.advanceLine();
	if (!finishTownPrint(printer, nullptr))
		return kIntroError;
	_video.workRam[kKeyQueueLength] = 0;
	_state.initialize();
	if (!loadIntroWheel(_townOverlay, _wheelRecord))
		return kIntroError;
	if (!printText(printer, kAskName))
		return kIntroError;
	TextEntry input;
	Question question = kNameQuestion;
	bool redraw = true;
	debug(1, "Labyrinth: showing name prompt");
	while (!shouldQuit() && _pendingSlot < 0) {
		pollTownInput();
		_townCycles += elapsedDisplayCycles();
		bool frame;
		if (!_video.advanceToFrame(_townCycles, frame))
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
					_video.workRam[ResidentVideo::kActorInks] = (byte)color;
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

Common::Error LabyrinthEngine::run() {
	setDebugger(new Debugger());
	Common::FSNode dir(ConfMan.getPath("path"));
	Common::SearchSet *media = new Common::SearchSet();
	MediaSources sources;
	if (!mountMedia(dir, *media, sources) || !identifyMedia(*media, sources, _diskSides)) {
		delete media;
		warning("Labyrinth: required original game files were not found");
		return Common::kNoGameDataFoundError;
	}
	debug(1, "Labyrinth: side A source %s, side B source %s", _diskSides.sideAPath.toString(Common::Path::kNativeSeparator).c_str(), _diskSides.sideBPath.toString(Common::Path::kNativeSeparator).c_str());
	SearchMan.add("labyrinth-media", media, 10, true);
	bool loaded = loadStartup(*media, _startup);
	if (!loaded) {
		SearchMan.remove("labyrinth-media");
		warning("Labyrinth: cannot load the supported side A startup data");
		return Common::kNoGameDataFoundError;
	}
	debug(1, "Labyrinth: loaded and decrypted the startup resources");
	int launcherSlot = ConfMan.hasKey("save_slot") ? ConfMan.getInt("save_slot") : -1;
	if (launcherSlot >= 0) {
		initGraphics(kScreenWidth, kScreenHeight);
		_system->getPaletteManager()->setPalette(kC64Palette, 0, 16);
		Common::Error result = loadGameState(launcherSlot);
		if (result.getCode() != Common::kNoError) {
			SearchMan.remove("labyrinth-media");
			return result;
		}
	} else if (!showLogo()) {
		SearchMan.remove("labyrinth-media");
		warning("Labyrinth: cannot decode the logo screen");
		return Common::kNoGameDataFoundError;
	}
	if (shouldQuit()) {
		SearchMan.remove("labyrinth-media");
		return Common::kNoError;
	}
	if (launcherSlot < 0 && !showTitle()) {
		SearchMan.remove("labyrinth-media");
		warning("Labyrinth: cannot decode the title screen");
		return Common::kNoGameDataFoundError;
	}
	if (shouldQuit()) {
		SearchMan.remove("labyrinth-media");
		return Common::kNoError;
	}
	if (!restartResident()) {
		SearchMan.remove("labyrinth-media");
		warning("Labyrinth: could not initialize resident game data");
		return Common::kNoGameDataFoundError;
	}
	_video.sound = &_sound;
	if (!_sound.open(_mixer->getOutputRate()))
		warning("Labyrinth: could not open game SID");
	IntroResult intro = kIntroRestart;
	_canLoadSlot = true;

	while (intro == kIntroRestart) {
		bool restart = false;
		int slot = _pendingSlot;
		if (slot < 0)
			slot = chooseSlot(restart);
		if (_pendingSlot >= 0 || shouldQuit())
			_sound.stopSong();
		if (shouldQuit()) {
			SearchMan.remove("labyrinth-media");
			return Common::kNoError;
		}
		if (slot < 0) {
			SearchMan.remove("labyrinth-media");
			warning("Labyrinth: cannot display game selection");
			return Common::kNoGameDataFoundError;
		}
		debug(1, "Labyrinth: selected slot %d%s", slot + 1, restart ? " for restart" : "");
		Common::Error result = openSlot(slot, restart);
		if (result.getCode() != Common::kNoError) {
			SearchMan.remove("labyrinth-media");
			return result;
		}
		if (_state.get(kTownIntroComplete) & 0x80) {
			intro = playScenes(_state.get(kRequestedScene));
		} else {
			Common::Keymap *stick = _system->getEventManager()->getKeymapper()->getKeymap("townstick");
			stick->setEnabled(true);
			intro = runQuestionnaire();
			stick->setEnabled(false);
			_video.input.portPins = 0xff;
			if (shouldQuit())
				intro = kIntroDone;
			else if (_pendingSlot >= 0)
				intro = kIntroRestart;
		}
		if (intro == kIntroRestart && !restartResident()) {
			SearchMan.remove("labyrinth-media");
			return Common::kNoGameDataFoundError;
		}
		if (intro == kIntroSaveError) {
			SearchMan.remove("labyrinth-media");
			return Common::kWritingFailed;
		}
		if (intro == kIntroError) {
			SearchMan.remove("labyrinth-media");
			warning("Labyrinth: cannot display the introduction");
			return Common::kNoGameDataFoundError;
		}
		if (shouldQuit()) {
			SearchMan.remove("labyrinth-media");
			return Common::kNoError;
		}
	}
	SearchMan.remove("labyrinth-media");
	return Common::kNoError;
}

} // namespace Labyrinth
