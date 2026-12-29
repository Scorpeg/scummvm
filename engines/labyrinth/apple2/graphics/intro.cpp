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

#include "backends/keymapper/keymap.h"
#include "backends/keymapper/keymapper.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/events.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/translation.h"
#include "engines/util.h"
#include "graphics/blit.h"
#include "gui/message.h"

#include "labyrinth/shared/debugger.h"
#include "labyrinth/shared/game/scene_controller.h"
#include "labyrinth/shared/game/wheel.h"
#include "labyrinth/apple2/graphics/display.h"
#include "labyrinth/apple2/graphics/timing.h"
#include "labyrinth/shared/labyrinth.h"
#include "labyrinth/apple2/loaders/apple2.h"
#include "labyrinth/shared/loaders/media.h"

namespace Labyrinth {

namespace {

enum {
	kWheelRows = 3,
	kGlyphWidth = 7,
	kTextRows = AppleDisplay::kLines / kGlyphHeight,
	kWheelTop = kTextRows - kWheelRows,
	kPublisherWait = 4951220,
	kTitleWait = 9970265
};

const byte kTextGlyphs[][8] = {
	{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
	{0x08, 0x08, 0x08, 0x08, 0x08, 0x00, 0x08, 0x00},
	{0x14, 0x14, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00},
	{0x14, 0x14, 0x3e, 0x14, 0x3e, 0x14, 0x14, 0x00},
	{0x08, 0x3c, 0x0a, 0x1c, 0x28, 0x1e, 0x08, 0x00},
	{0x06, 0x26, 0x10, 0x08, 0x04, 0x32, 0x30, 0x00},
	{0x04, 0x0a, 0x0a, 0x04, 0x2a, 0x12, 0x2c, 0x00},
	{0x08, 0x08, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00},
	{0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08, 0x00},
	{0x08, 0x10, 0x20, 0x20, 0x20, 0x10, 0x08, 0x00},
	{0x08, 0x2a, 0x1c, 0x08, 0x1c, 0x2a, 0x08, 0x00},
	{0x00, 0x08, 0x08, 0x3e, 0x08, 0x08, 0x00, 0x00},
	{0x00, 0x00, 0x00, 0x00, 0x08, 0x08, 0x04, 0x00},
	{0x00, 0x00, 0x00, 0x3e, 0x00, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x00},
	{0x00, 0x20, 0x10, 0x08, 0x04, 0x02, 0x00, 0x00},
	{0x1c, 0x22, 0x32, 0x2a, 0x26, 0x22, 0x1c, 0x00},
	{0x08, 0x0c, 0x08, 0x08, 0x08, 0x08, 0x1c, 0x00},
	{0x1c, 0x22, 0x20, 0x18, 0x04, 0x02, 0x3e, 0x00},
	{0x3e, 0x20, 0x10, 0x18, 0x20, 0x22, 0x1c, 0x00},
	{0x10, 0x18, 0x14, 0x12, 0x3e, 0x10, 0x10, 0x00},
	{0x3e, 0x02, 0x1e, 0x20, 0x20, 0x22, 0x1c, 0x00},
	{0x38, 0x04, 0x02, 0x1e, 0x22, 0x22, 0x1c, 0x00},
	{0x3e, 0x20, 0x10, 0x08, 0x04, 0x04, 0x04, 0x00},
	{0x1c, 0x22, 0x22, 0x1c, 0x22, 0x22, 0x1c, 0x00},
	{0x1c, 0x22, 0x22, 0x3c, 0x20, 0x10, 0x0e, 0x00},
	{0x00, 0x00, 0x08, 0x00, 0x08, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x08, 0x00, 0x08, 0x08, 0x04, 0x00},
	{0x10, 0x08, 0x04, 0x02, 0x04, 0x08, 0x10, 0x00},
	{0x00, 0x00, 0x3e, 0x00, 0x3e, 0x00, 0x00, 0x00},
	{0x04, 0x08, 0x10, 0x20, 0x10, 0x08, 0x04, 0x00},
	{0x1c, 0x22, 0x10, 0x08, 0x08, 0x00, 0x08, 0x00},
	{0x1c, 0x22, 0x2a, 0x3a, 0x1a, 0x02, 0x3c, 0x00},
	{0x08, 0x14, 0x22, 0x22, 0x3e, 0x22, 0x22, 0x00},
	{0x1e, 0x22, 0x22, 0x1e, 0x22, 0x22, 0x1e, 0x00},
	{0x1c, 0x22, 0x02, 0x02, 0x02, 0x22, 0x1c, 0x00},
	{0x1e, 0x22, 0x22, 0x22, 0x22, 0x22, 0x1e, 0x00},
	{0x3e, 0x02, 0x02, 0x1e, 0x02, 0x02, 0x3e, 0x00},
	{0x3e, 0x02, 0x02, 0x1e, 0x02, 0x02, 0x02, 0x00},
	{0x3c, 0x02, 0x02, 0x02, 0x32, 0x22, 0x3c, 0x00},
	{0x22, 0x22, 0x22, 0x3e, 0x22, 0x22, 0x22, 0x00},
	{0x1c, 0x08, 0x08, 0x08, 0x08, 0x08, 0x1c, 0x00},
	{0x20, 0x20, 0x20, 0x20, 0x20, 0x22, 0x1c, 0x00},
	{0x22, 0x12, 0x0a, 0x06, 0x0a, 0x12, 0x22, 0x00},
	{0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x3e, 0x00},
	{0x22, 0x36, 0x2a, 0x2a, 0x22, 0x22, 0x22, 0x00},
	{0x22, 0x22, 0x26, 0x2a, 0x32, 0x22, 0x22, 0x00},
	{0x1c, 0x22, 0x22, 0x22, 0x22, 0x22, 0x1c, 0x00},
	{0x1e, 0x22, 0x22, 0x1e, 0x02, 0x02, 0x02, 0x00},
	{0x1c, 0x22, 0x22, 0x22, 0x2a, 0x12, 0x2c, 0x00},
	{0x1e, 0x22, 0x22, 0x1e, 0x0a, 0x12, 0x22, 0x00},
	{0x1c, 0x22, 0x02, 0x1c, 0x20, 0x22, 0x1c, 0x00},
	{0x3e, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x00},
	{0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0x1c, 0x00},
	{0x22, 0x22, 0x22, 0x22, 0x22, 0x14, 0x08, 0x00},
	{0x22, 0x22, 0x22, 0x2a, 0x2a, 0x36, 0x22, 0x00},
	{0x22, 0x22, 0x14, 0x08, 0x14, 0x22, 0x22, 0x00},
	{0x22, 0x22, 0x14, 0x08, 0x08, 0x08, 0x08, 0x00},
	{0x3e, 0x20, 0x10, 0x08, 0x04, 0x02, 0x3e, 0x00},
	{0x3e, 0x06, 0x06, 0x06, 0x06, 0x06, 0x3e, 0x00},
	{0x00, 0x02, 0x04, 0x08, 0x10, 0x20, 0x00, 0x00},
	{0x3e, 0x30, 0x30, 0x30, 0x30, 0x30, 0x3e, 0x00},
	{0x00, 0x00, 0x08, 0x14, 0x22, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7f},
	{0x04, 0x08, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x1c, 0x20, 0x3c, 0x22, 0x3c, 0x00},
	{0x02, 0x02, 0x1e, 0x22, 0x22, 0x22, 0x1e, 0x00},
	{0x00, 0x00, 0x3c, 0x02, 0x02, 0x02, 0x3c, 0x00},
	{0x20, 0x20, 0x3c, 0x22, 0x22, 0x22, 0x3c, 0x00},
	{0x00, 0x00, 0x1c, 0x22, 0x3e, 0x02, 0x3c, 0x00},
	{0x18, 0x24, 0x04, 0x1e, 0x04, 0x04, 0x04, 0x00},
	{0x00, 0x00, 0x1c, 0x22, 0x22, 0x3c, 0x20, 0x1c},
	{0x02, 0x02, 0x1e, 0x22, 0x22, 0x22, 0x22, 0x00},
	{0x08, 0x00, 0x0c, 0x08, 0x08, 0x08, 0x1c, 0x00},
	{0x10, 0x00, 0x18, 0x10, 0x10, 0x10, 0x12, 0x0c},
	{0x02, 0x02, 0x22, 0x12, 0x0e, 0x12, 0x22, 0x00},
	{0x0c, 0x08, 0x08, 0x08, 0x08, 0x08, 0x1c, 0x00},
	{0x00, 0x00, 0x36, 0x2a, 0x2a, 0x2a, 0x22, 0x00},
	{0x00, 0x00, 0x1e, 0x22, 0x22, 0x22, 0x22, 0x00},
	{0x00, 0x00, 0x1c, 0x22, 0x22, 0x22, 0x1c, 0x00},
	{0x00, 0x00, 0x1e, 0x22, 0x22, 0x1e, 0x02, 0x02},
	{0x00, 0x00, 0x3c, 0x22, 0x22, 0x3c, 0x20, 0x20},
	{0x00, 0x00, 0x3a, 0x06, 0x02, 0x02, 0x02, 0x00},
	{0x00, 0x00, 0x3c, 0x02, 0x1c, 0x20, 0x1e, 0x00},
	{0x04, 0x04, 0x1e, 0x04, 0x04, 0x24, 0x18, 0x00},
	{0x00, 0x00, 0x22, 0x22, 0x22, 0x32, 0x2c, 0x00},
	{0x00, 0x00, 0x22, 0x22, 0x22, 0x14, 0x08, 0x00},
	{0x00, 0x00, 0x22, 0x22, 0x2a, 0x2a, 0x36, 0x00},
	{0x00, 0x00, 0x22, 0x14, 0x08, 0x14, 0x22, 0x00},
	{0x00, 0x00, 0x22, 0x22, 0x22, 0x3c, 0x20, 0x1c},
	{0x00, 0x00, 0x3e, 0x10, 0x08, 0x04, 0x3e, 0x00},
	{0x38, 0x0c, 0x0c, 0x06, 0x0c, 0x0c, 0x38, 0x00},
	{0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08},
	{0x0e, 0x18, 0x18, 0x30, 0x18, 0x18, 0x0e, 0x00},
	{0x2c, 0x1a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
	{0x00, 0x2a, 0x14, 0x2a, 0x14, 0x2a, 0x00, 0x00}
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

bool LabyrinthEngine::showAppleTown(const WordWheels *wheel) {
	Bytes pixels;
	pixels.resize(AppleDisplay::kPitch * AppleDisplay::kHeight);
	for (uint row = 0; row < kTextRows; ++row) {
		const bool inWheel = wheel && row >= kWheelTop;
		for (uint col = 0; col < kScreenColumns; ++col) {
			const uint cell = row * kScreenColumns + col;
			const byte ch = inWheel ? wheel->cells()[cell - kWheelTop * kScreenColumns] : _video.screen[cell];
			const bool inverse = inWheel ? row == kWheelTop + 1 && ch != 0 :
				_video.cellColors[cell] == ResidentVideo::kAnswerCursorInk;
			const byte *glyph = kTextGlyphs[ch >= ' ' && ch < 128 ? ch - ' ' : 0];
			for (uint line = 0; line < kGlyphHeight; ++line) {
				byte *dest = pixels.data() + (row * kGlyphHeight + line) * 2 * AppleDisplay::kPitch +
					col * kGlyphWidth * 2 * AppleDisplay::kPixelBytes;
				for (uint dot = 0; dot < kGlyphWidth; ++dot) {
					const byte ink = bool(glyph[line] & (1 << dot)) != inverse ? 255 : 0;
					for (uint half = 0; half < 2; ++half) {
						dest[0] = dest[1] = dest[2] = ink;
						dest[3] = 255;
						dest += AppleDisplay::kPixelBytes;
					}
				}
			}
		}
	}
	for (uint y = 0; y < AppleDisplay::kHeight; y += 2) {
		byte *line = pixels.data() + y * AppleDisplay::kPitch;
		memcpy(line + AppleDisplay::kPitch, line, AppleDisplay::kPitch);
	}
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
		ApplePage card;
		if (!AppleDisplay::drawMessage(data, _video.messageRecord, card) ||
			!AppleDisplay::renderPage(card.main, card.auxiliary, pixels))
			return false;
	} else {
		Bytes frame;
		if (!game.render(_renderer, frame))
			return false;
		ApplePage page;
		const WordWheels *wheel = game.visibleWheel();
		if (!AppleDisplay::buildPlayfield(data, frame, page, &_video) ||
		    !AppleDisplay::drawSpeech(data, page, _video.screen, _video.cellColors) ||
		    !AppleDisplay::drawMapStrip(data, page, _video) ||
		    (wheel && !AppleDisplay::drawWheels(data, page, wheel->cells(), wheel->colors())) ||
		    !AppleDisplay::renderPage(page.main, page.auxiliary, pixels))
			return false;
	}
	presentApple(*_system, pixels);
	return true;
}

int LabyrinthEngine::chooseAppleSlot(const AppleStartup &data, bool &restart, bool inRoom, bool writing) {
	if (inRoom) {
		_sceneState.workRam[kKeyQueueLength] = 0;
		_sceneState.input.latchAppleKey(0);
	}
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
	if (!inRoom && !_speaker.resumeSlotSong(data.slots))
		return -1;
	Common::Keymapper *mapper = _system->getEventManager()->getKeymapper();
	Common::Keymap *map = mapper->getKeymap("labyrinth");
	Common::Keymap *speaker = mapper->getKeymap("speaker");
	Common::Keymap *music = mapper->getKeymap("slotmusic");
	const bool wasEnabled = speaker->isEnabled();
	speaker->setEnabled(true);
	music->setEnabled(!inRoom);
	map->setEnabled(true);
	debug(1, "Labyrinth: Apple II slot selection");
	int choice = -1;
	enum { kOtherKey = -1, kNoKey = 0 };
	int pending = kNoKey;
	byte buttons = 0;
	while (choice == -1 && !shouldQuit() && _pendingSlot < 0 && !_console->hasJump()) {
		Common::Event event;
		while (_system->getEventManager()->pollEvent(event)) {
			if (!inRoom && (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START ||
			                event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_END) &&
			    (event.customType == kPauseSlotMusic || event.customType == kPauseSlotAlt)) {
				const byte mask = 1 << (event.customType - kPauseSlotMusic);
				if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START)
					buttons |= mask;
				else
					buttons &= ~mask;
				_speaker.setSlotButton(buttons != 0);
				continue;
			}
			if (!inRoom && event.type == Common::EVENT_KEYDOWN && event.kbd.ascii)
				pending = kOtherKey;
			else if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START)
				pending = event.customType;
			else
				continue;
			if (!inRoom)
				_speaker.interruptSong();
			break;
		}
		_system->updateScreen();
		_system->delayMillis(10);
		if (pending != kNoKey && (inRoom || _speaker.songState() == kSongFinished)) {
			if (inRoom && pending == kCancelSlot) {
				choice = kCancelledSlot;
			} else if (pending >= kSelectSlotOne && pending <= kRestartSlotThree) {
				restart = pending >= kRestartSlotOne;
				choice = (pending - kSelectSlotOne) % kSlotCount;
			} else {
				if (pending == kToggleSpeaker) {
					_speaker.toggleMute();
					debug(1, "Labyrinth: Apple II speaker %s", _speaker.muted() ? "muted" : "enabled");
				}
				if (!inRoom && !buttons && !_speaker.resumeSlotSong(data.slots))
					break;
			}
			pending = kNoKey;
		}
	}
	music->setEnabled(false);
	speaker->setEnabled(wasEnabled);
	map->setEnabled(false);
	if (!inRoom) {
		_speaker.stopSong();
		if (choice >= 0 && restart && !view.selectSlot(choice, true, _state))
			return -1;
	}
	return _console->hasJump() ? kCancelledSlot : choice;
}

Common::Error LabyrinthEngine::runAppleIntro() {
	AppleStartup data;
	AppleLoader loader(_media, &_speaker);
	ApplePage title;
	if (!mountAppleFiles(Common::FSNode(ConfMan.getPath("path")), _media) ||
		!loader.loadStartup(data))
		return Common::kNoGameDataFoundError;

	if (!_appleKeys.loadApple(data.resident) || !data.prepareTown(_startup.resident, _startup.text) ||
	    !data.prepareScenes(_startup.resident))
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
	bool restoreFromRoom = false;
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
				} else if (!restart && !data.selectSlot(slot, false, _state)) {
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
		const bool playTownIntro = !(_state.townIntroComplete & 0x80);
		if (playTownIntro) {
			_state.townIntroComplete = 0;
			debug(1, "Labyrinth: Apple II town startup");
			IntroResult result = runQuestionnaire();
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
		const bool keepInput = playTownIntro || restoreFromRoom;
		const byte depthBands = _sceneState.workRam[SceneState::kDepthBands];
		byte *queue = _sceneState.workRam + kKeyQueue;
		const byte pendingCount = _sceneState.workRam[kKeyQueueLength];
		byte pending[kAppleKeyCapacity];
		if (keepInput) {
			if (pendingCount > sizeof(pending))
				return Common::kReadingFailed;
			memcpy(pending, queue, pendingCount);
		}
		if (!data.prepareScenes(_startup.resident) || !_video.prepareDisplay(_startup.resident))
			return Common::kReadingFailed;
		if (restoreFromRoom && !playTownIntro)
			_sceneState.workRam[SceneState::kDepthBands] = depthBands;
		restoreFromRoom = false;
		if (keepInput) {
			_sceneState.workRam[kKeyQueueLength] = pendingCount;
			memcpy(queue, pending, pendingCount);
		}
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
		restoreFromRoom = _pendingSlot >= 0;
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
