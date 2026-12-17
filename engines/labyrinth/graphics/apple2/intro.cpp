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
#include "labyrinth/debugger.h"

#include "backends/keymapper/keymap.h"
#include "backends/keymapper/keymapper.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/events.h"
#include "common/system.h"

#include "engines/util.h"

#include "graphics/paletteman.h"

#include "labyrinth/graphics/apple2/display.h"
#include "labyrinth/loaders/apple2.h"
#include "labyrinth/loaders/media.h"
#include "labyrinth/game/scene_controller.h"
#include "labyrinth/game/wheel.h"

namespace Labyrinth {

namespace {

enum {
	kClockTwice = 2040969,
	kPublisherWait = 4951220,
	kTitleWait = 9970265,
	kPaletteSize = 16
};

uint32 appleMillis(uint32 cycles) {
	return (uint64(cycles) * 2000 + kClockTwice - 1) / kClockTwice;
}

void showPage(OSystem &system, const Bytes &pixels, uint32 duration) {
	system.copyRectToScreen(pixels.data(), AppleDisplay::kWidth, 0, 0, AppleDisplay::kWidth, AppleDisplay::kHeight);
	system.updateScreen();
	const uint32 start = system.getMillis();
	while (!Engine::shouldQuit()) {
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
		kWheelRows = 3,
		kWheelTop = kTextRows - kWheelRows,
		kHalfGlyph = 7,
		kDots = 2 * kHalfGlyph,
		kWhite = 15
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
				byte *dest = pixels.data() + (row * kGlyphHeight + line) * 2 * AppleDisplay::kWidth + col * kDots;
				const uint bits = (font[glyph + line] & ((1 << kHalfGlyph) - 1)) | (font[kFontPlane + glyph + line] << kHalfGlyph);
				for (uint dot = 0; dot < kDots; ++dot)
					dest[dot] = dest[dot + AppleDisplay::kWidth] = ((bits >> dot) & 1) != inverse ? kWhite : 0;
			}
		}
	}
	return true;
}

bool LabyrinthEngine::showAppleTown(const WordWheels *wheel) {
	Bytes pixels;
	pixels.resize(AppleDisplay::kWidth * AppleDisplay::kHeight);
	if (!drawAppleText(_appleFont, wheel, pixels, AppleDisplay::kLines / kGlyphHeight))
		return false;
	_system->copyRectToScreen(pixels.data(), AppleDisplay::kWidth, 0, 0, AppleDisplay::kWidth, AppleDisplay::kHeight);
	_system->updateScreen();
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
		pixels.resize(AppleDisplay::kWidth * AppleDisplay::kHeight);
		if (!drawAppleText(data.font, nullptr, pixels, AppleDisplay::kLines / kGlyphHeight))
			return false;
	} else {
		Bytes frame;
		if (!game.render(_renderer, frame))
			return false;
		pixels.resize(AppleDisplay::kWidth * AppleDisplay::kHeight);
		const WordWheels *wheel = game.usesRoomWheel() ? &game.wheel() : nullptr;
		if (!drawAppleText(data.font, wheel, pixels, AppleDisplay::kLines / kGlyphHeight))
			return false;
		for (uint y = kPlayfieldTop; y < (wheel ? kPlayfieldTop + SpritePixels::kHeight : AppleDisplay::kLines); ++y) {
			byte *dest = pixels.data() + 2 * y * AppleDisplay::kWidth;
			for (uint x = 0; x < AppleDisplay::kWidth; ++x)
				dest[x] = frame[y * kScreenWidth + x * kScreenWidth / AppleDisplay::kWidth];
			memcpy(dest + AppleDisplay::kWidth, dest, AppleDisplay::kWidth);
		}
	}
	_system->copyRectToScreen(pixels.data(), AppleDisplay::kWidth, 0, 0, AppleDisplay::kWidth, AppleDisplay::kHeight);
	_system->updateScreen();
	return true;
}

Common::Error LabyrinthEngine::runAppleIntro() {
	AppleStartup data;
	AppleLoader loader(_media);
	ApplePage title;
	if (!mountAppleFiles(Common::FSNode(ConfMan.getPath("path")), _media) ||
		!loader.loadStartup(data))
		return Common::kNoGameDataFoundError;

	Bytes publisherPixels, titlePixels;
	if (!AppleDisplay::renderPage(data.publisher, Bytes(), publisherPixels) ||
		!AppleDisplay::drawTitle(data, title) ||
		!AppleDisplay::renderPage(title.main, title.auxiliary, titlePixels))
		return Common::kReadingFailed;

	initGraphics(AppleDisplay::kWidth, AppleDisplay::kHeight);
	_system->getPaletteManager()->setPalette(AppleDisplay::palette(), 0, kPaletteSize);
	debug(1, "Labyrinth: Apple II publisher");
	showPage(*_system, publisherPixels, appleMillis(kPublisherWait));
	if (shouldQuit())
		return Common::kNoError;
	debug(1, "Labyrinth: Apple II title");
	showPage(*_system, titlePixels, appleMillis(kTitleWait));
	if (shouldQuit())
		return Common::kNoError;

	ApplePage slots;
	Bytes slotPixels;
	if (!AppleDisplay::drawSlots(data, slots) || !AppleDisplay::renderPage(slots.main, slots.auxiliary, slotPixels))
		return Common::kReadingFailed;

	debug(1, "Labyrinth: Apple II slot selection");
	_system->copyRectToScreen(slotPixels.data(), AppleDisplay::kWidth, 0, 0, AppleDisplay::kWidth, AppleDisplay::kHeight);
	while (!shouldQuit()) {
		Common::Event event;
		while (_system->getEventManager()->pollEvent(event)) {
			if (event.type != Common::EVENT_CUSTOM_ENGINE_ACTION_START ||
				event.customType < kSelectSlotOne || event.customType > kRestartSlotThree)
				continue;
			const bool restart = event.customType >= kRestartSlotOne;
			_currentSlot = (event.customType - kSelectSlotOne) % kSlotCount;
			if (!data.selectSlot(_currentSlot, restart, _state))
				return Common::kReadingFailed;
			debug(1, "Labyrinth: selected slot %d%s", _currentSlot + 1, restart ? " for restart" : "");
			if (!(_state.requestedScene & 0x80) && !(_state.townIntroComplete & 0x80)) {
				_state.townIntroComplete = 0;
				debug(1, "Labyrinth: Apple II town startup");
				if (!data.prepareTown(_startup.resident, _startup.text))
					return Common::kReadingFailed;
				_appleFont.swap(data.font);
				_sceneState.bindGame(_startup.resident, _state);
				IntroResult result;
				do {
					result = runQuestionnaire();
				} while (result == kIntroRestart && !shouldQuit());
				_appleFont.swap(data.font);
				if (result == kIntroMovie && !shouldQuit()) {
					if (!data.prepareScenes(_startup.resident) || !_video.prepareDisplay(_startup.resident))
						return Common::kReadingFailed;
					_video.enableRasterIrq(_startup.resident);
					SceneController game(_state, _startup.resident, _video, loader);
					if (!game.load())
						return Common::kReadingFailed;
					_displayClock.resume(_system->getMillis());
					debug(1, "Labyrinth: Apple II movie begins");
					Debugger *debugger = static_cast<Debugger *>(getDebugger());
					debugger->setGame(&game);
					result = runScenes(game, &data);
					debugger->setGame(nullptr);
				}
				if (result == kIntroRestart && !shouldQuit()) {
					_system->copyRectToScreen(slotPixels.data(), AppleDisplay::kWidth, 0, 0, AppleDisplay::kWidth, AppleDisplay::kHeight);
					break;
				}
				if (result == kIntroError)
					return Common::kReadingFailed;
			}
			return Common::kNoError;
		}
		_system->updateScreen();
		_system->delayMillis(10);
	}
	return Common::kNoError;
}

} // namespace Labyrinth
