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

#include "labyrinth/graphics/apple2/timing.h"
#include "labyrinth/labyrinth.h"
#include "labyrinth/debugger.h"

#include "backends/keymapper/keymap.h"
#include "backends/keymapper/keymapper.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/events.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/translation.h"
#include "gui/message.h"

#include "engines/util.h"

#include "graphics/blit.h"

#include "labyrinth/graphics/apple2/display.h"
#include "labyrinth/loaders/apple2.h"
#include "labyrinth/loaders/media.h"
#include "labyrinth/game/scene_controller.h"
#include "labyrinth/game/wheel.h"

namespace Labyrinth {

namespace {

enum {
	kWheelRows = 3,
	kPublisherWait = 4951220,
	kTitleWait = 9970265
};

uint32 appleMillis(uint32 cycles) {
	return (uint64(cycles) * 2000 + kAppleClockTwice - 1) / kAppleClockTwice;
}

void presentApple(OSystem &system, const Bytes &pixels) {
	const Graphics::PixelFormat target = system.getScreenFormat();
	const Graphics::PixelFormat source = Graphics::PixelFormat::createFormatRGBA32();
	const uint pitch = AppleDisplay::kWidth * target.bytesPerPixel;
	Bytes converted;
	const byte *frame = pixels.data();
	if (source != target) {
		converted.resize(pitch * AppleDisplay::kHeight);
		if (!Graphics::crossBlit(converted.data(), frame, pitch, AppleDisplay::kPitch,
				AppleDisplay::kWidth, AppleDisplay::kHeight, target, source))
			error("Unsupported Apple II screen format");
		frame = converted.data();
	}
	system.copyRectToScreen(frame, pitch, 0, 0, AppleDisplay::kWidth, AppleDisplay::kHeight);
	system.updateScreen();
}

void showPage(OSystem &system, const Debugger &debugger, const Bytes &pixels, uint32 duration) {
	if (debugger.hasJump())
		return;
	presentApple(system, pixels);
	const uint32 start = system.getMillis();
	while (!debugger.hasJump() && !Engine::shouldQuit()) {
		Common::Event event;
		while (system.getEventManager()->pollEvent(event)) {
		}
		const uint32 elapsed = system.getMillis() - start;
		if (elapsed >= duration)
			break;
		system.updateScreen();
		system.delayMillis(MIN<uint32>(10, duration - elapsed));
	}
}

} // namespace

bool LabyrinthEngine::drawAppleText(const Bytes &font, const WordWheels *wheel, Bytes &pixels, uint rows) {
	enum {
		kGlyphHeight = 8,
		kFontPlane = 256 * kGlyphHeight,
		kTextRows = AppleDisplay::kLines / kGlyphHeight,
		kWheelTop = kTextRows - kWheelRows,
		kHalfGlyph = 7,
		kDots = 2 * kHalfGlyph,
		kWhite = 255
	};
	if (font.size() != 2 * kFontPlane)
		return false;

	for (uint row = 0; row < rows; ++row) {
		const bool menu = wheel && row >= kWheelTop;
		const byte *cells = menu ? wheel->cells() + (row - kWheelTop) * kScreenColumns : _video.screen + row * kScreenColumns;
		for (uint col = 0; col < kScreenColumns; ++col) {
			const bool inverse = menu ? row == kWheelTop + 1 : rows == kTextRows && _video.cellColors[row * kScreenColumns + col] == ResidentVideo::kAnswerCursorInk;
			const uint glyph = (cells[col] ? cells[col] : ' ') * kGlyphHeight;
			for (uint line = 0; line < kGlyphHeight; ++line) {
				byte *dest = pixels.data() + (row * kGlyphHeight + line) * 2 * AppleDisplay::kPitch + col * kDots * AppleDisplay::kPixelBytes;
				const uint bits = (font[glyph + line] & ((1 << kHalfGlyph) - 1)) | (font[kFontPlane + glyph + line] << kHalfGlyph);
				for (uint dot = 0; dot < kDots; ++dot) {
					byte *pixel = dest + dot * AppleDisplay::kPixelBytes;
					pixel[0] = pixel[1] = pixel[2] = ((bits >> dot) & 1) != inverse ? kWhite : 0;
					pixel[3] = 255;
				}
				memcpy(dest + AppleDisplay::kPitch, dest, kDots * AppleDisplay::kPixelBytes);
			}
		}
	}
	return true;
}

bool LabyrinthEngine::showAppleTown(const WordWheels *wheel) {
	Bytes pixels;
	pixels.resize(AppleDisplay::kPitch * AppleDisplay::kHeight);
	if (!drawAppleText(_appleFont, wheel, pixels, AppleDisplay::kLines / kGlyphHeight))
		return false;
	presentApple(*_system, pixels);
	return true;
}

bool LabyrinthEngine::showAppleScene(const AppleStartup &data, const SceneController &game) {
	Bytes pixels;
	if (game.cardVisible()) {
		ApplePage card;
		if (!AppleDisplay::drawSceneCard(data, game.scene(), card) ||
			!AppleDisplay::renderPage(card.main, card.auxiliary, pixels))
			return false;
	} else if (game.messageVisible() || game.hasOutcome()) {
		pixels.resize(AppleDisplay::kPitch * AppleDisplay::kHeight);
		if (!drawAppleText(data.font, nullptr, pixels, AppleDisplay::kLines / kGlyphHeight))
			return false;
	} else {
		Bytes frame;
		if (!game.render(_renderer, frame))
			return false;
		pixels.resize(AppleDisplay::kPitch * AppleDisplay::kHeight);
		const WordWheels *wheel = game.usesRoomWheel() ? &game.wheel() : nullptr;
		if (!drawAppleText(data.font, wheel, pixels, AppleDisplay::kLines / kGlyphHeight))
			return false;
		Bytes playfield;
		if (!AppleDisplay::drawPlayfield(data, frame, playfield, &_video))
			return false;
		const uint start = 2 * AppleDisplay::kFieldTop * AppleDisplay::kPitch;
		const uint lines = AppleDisplay::kLines - AppleDisplay::kFieldTop - (wheel ? kWheelRows * kGlyphHeight : 0);
		memcpy(pixels.data() + start, playfield.data() + start, 2 * lines * AppleDisplay::kPitch);
	}
	presentApple(*_system, pixels);
	return true;
}

int LabyrinthEngine::chooseAppleSlot(const AppleStartup &data, bool &restart, bool inRoom, bool writing) {
	AppleStartup view = data;
	for (int slot = 0; slot < kSlotCount; ++slot) {
		Common::ScopedPtr<Common::InSaveFile> file(_saveFileMan->openForLoading(getSaveStateName(slot)));
		GameState page;
		if (file && page.readSave(*file)) {
			page.restorePage();
			view.roster[slot] = page;
		}
	}
	ApplePage slots;
	Bytes pixels;
	if (!AppleDisplay::drawSlots(view, slots, inRoom ? _currentSlot : -1, writing) ||
		!AppleDisplay::renderPage(slots.main, slots.auxiliary, pixels))
		return -1;
	presentApple(*_system, pixels);
	if (!inRoom && !_speaker.playScore(data.slots, 0x2d6, true))
		return -1;
	Common::Keymap *map = _system->getEventManager()->getKeymapper()->getKeymap("labyrinth");
	map->setEnabled(true);
	debug(1, "Labyrinth: Apple II slot selection");
	int choice = -1;
	while (choice == -1 && !shouldQuit() && _pendingSlot < 0 && !_console->hasJump()) {
		Common::Event event;
		while (_system->getEventManager()->pollEvent(event)) {
			if (event.type != Common::EVENT_CUSTOM_ENGINE_ACTION_START)
				continue;
			if (inRoom && event.customType == kCancelSlot) {
				choice = kCancelledSlot;
				break;
			}
			if (event.customType >= kSelectSlotOne && event.customType <= kRestartSlotThree) {
				restart = event.customType >= kRestartSlotOne;
				choice = (event.customType - kSelectSlotOne) % kSlotCount;
				break;
			}
		}
		_system->updateScreen();
		_system->delayMillis(10);
	}
	map->setEnabled(false);
	if (!inRoom)
		_speaker.stopSong();
	return _console->hasJump() ? kCancelledSlot : choice;
}

Common::Error LabyrinthEngine::runAppleIntro() {
	AppleStartup data;
	AppleLoader loader(_media, &_speaker);
	ApplePage title;
	if (!mountAppleFiles(Common::FSNode(ConfMan.getPath("path")), _media) ||
		!loader.loadStartup(data))
		return Common::kNoGameDataFoundError;

	if (!data.prepareTown(_startup.resident, _startup.text) || !data.prepareScenes(_startup.resident))
		return Common::kReadingFailed;
	if (!_speaker.open(_mixer, data.resident))
		return Common::kReadingFailed;
	_sceneState.sound = &_speaker;
	_console->setWorld(loader, _startup.resident);
	Bytes publisherPixels, titlePixels;
	if (!AppleDisplay::renderPage(data.publisher, Bytes(), publisherPixels) ||
		!AppleDisplay::drawTitle(data, title) ||
		!AppleDisplay::renderPage(title.main, title.auxiliary, titlePixels))
		return Common::kReadingFailed;

	initGraphics(AppleDisplay::kWidth, AppleDisplay::kHeight, nullptr);
	if (_system->getScreenFormat().bytesPerPixel < 2)
		return Common::kUnsupportedColorMode;
	const int launcherSlot = ConfMan.hasKey("save_slot") ? ConfMan.getInt("save_slot") : -1;
	if (launcherSlot >= 0) {
		Common::Error result = loadGameState(launcherSlot);
		if (result.getCode() != Common::kNoError)
			return result;
	} else {
		debug(1, "Labyrinth: Apple II publisher");
		showPage(*_system, *_console, publisherPixels, appleMillis(kPublisherWait));
		if (shouldQuit())
			return Common::kNoError;
		debug(1, "Labyrinth: Apple II title");
		showPage(*_system, *_console, titlePixels, appleMillis(kTitleWait));
		if (shouldQuit())
			return Common::kNoError;
	}

	_canLoadSlot = true;
	while (!shouldQuit()) {
		bool restart = false;
		int slot = _pendingSlot;
		if (slot < 0 && !_console->hasJump())
			slot = chooseAppleSlot(data, restart, false, false);
		if (shouldQuit())
			break;
		_debugStart = _console->hasJump();
		if (_debugStart) {
			initDebugPlayer();
		} else {
			if (_pendingSlot < 0) {
				if (slot < 0)
					return Common::kReadingFailed;
				if (!restart && _saveFileMan->exists(getSaveStateName(slot))) {
					Common::Error result = loadGameState(slot);
					if (result.getCode() != Common::kNoError)
						return result;
				} else if (!data.selectSlot(slot, restart, _state)) {
					return Common::kReadingFailed;
				}
			}
			if (_pendingSlot >= 0) {
				slot = _pendingSlot;
				_state = _pendingRestore;
				_pendingSlot = -1;
			}
			_currentSlot = slot;
			if (restart) {
				_state.sealScene();
				Common::Error result = saveCurrentSlot();
				if (result.getCode() != Common::kNoError)
					return result;
			}
			debug(1, "Labyrinth: selected slot %d%s", _currentSlot + 1, restart ? " for restart" : "");
		}
		_sceneState.bindGame(_startup.resident, _state);
		byte scene = _state.requestedScene;
		if (!(_state.townIntroComplete & 0x80)) {
			_state.townIntroComplete = 0;
			debug(1, "Labyrinth: Apple II town startup");
			_appleFont.swap(data.font);
			IntroResult result = runQuestionnaire();
			_appleFont.swap(data.font);
			if (_console->hasJump() && result != kIntroMovie) {
				initDebugPlayer();
				result = kIntroMovie;
			}
			if (result == kIntroSaveError)
				return Common::kWritingFailed;
			if (result == kIntroRestart)
				continue;
			if (result == kIntroError)
				return Common::kReadingFailed;
			if (result != kIntroMovie || shouldQuit())
				break;
			scene = kMovieBeginsScene;
		}
		if (!data.prepareScenes(_startup.resident) || !_video.prepareDisplay(_startup.resident))
			return Common::kReadingFailed;
		_video.enableRasterIrq(_startup.resident);
		SceneController game(_state, _startup.resident, _video, loader, &_speaker);
		if (!_console->startGame(game, scene)) {
			warning("Labyrinth: cannot load Apple II scene %u from slot %u", scene, _currentSlot + 1);
			GUI::MessageDialog(_("This game location could not be loaded. Please choose another slot or restart.")).runModal();
			continue;
		}
		_displayClock.resume(_system->getMillis());
		debug(1, "Labyrinth: Apple II starting scene %u", game.scene());
		_console->setGame(&game);
		const IntroResult result = runScenes(game, &data);
		_console->setGame(nullptr);
		if (result == kIntroSaveError)
			return Common::kWritingFailed;
		if (result == kIntroError)
			return Common::kReadingFailed;
		if (result != kIntroRestart)
			break;
	}
	return Common::kNoError;
}

} // namespace Labyrinth
