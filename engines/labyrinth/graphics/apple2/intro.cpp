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

void showPage(OSystem &system, const Bytes &pixels, uint32 duration, bool skippable = false) {
	system.copyRectToScreen(pixels.data(), AppleDisplay::kWidth, 0, 0, AppleDisplay::kWidth, AppleDisplay::kHeight);
	system.updateScreen();
	const uint32 start = system.getMillis();
	while (!Engine::shouldQuit()) {
		Common::Event event;
		while (system.getEventManager()->pollEvent(event)) {
			if (skippable && event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && event.customType == kSkipCardOrSpeech)
				return;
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
	enum {
		kGlyphHeight = 8,
		kFontPlane = 256 * kGlyphHeight,
		kTextRows = AppleDisplay::kLines / kGlyphHeight,
		kWheelRows = 3,
		kWheelTop = kTextRows - kWheelRows,
		kWhite = 15
	};
	if (_appleFont.size() != 2 * kFontPlane)
		return false;

	Bytes pixels;
	pixels.resize(AppleDisplay::kWidth * AppleDisplay::kHeight);
	for (uint row = 0; row < kTextRows; ++row) {
		const bool menu = wheel && row >= kWheelTop;
		const byte *cells = menu ? wheel->cells() + (row - kWheelTop) * kScreenColumns : _video.screen + row * kScreenColumns;
		for (uint col = 0; col < kScreenColumns; ++col) {
			const bool inverse = menu ? row == kWheelTop + 1 : _video.cellColors[row * kScreenColumns + col] == ResidentVideo::kAnswerCursorInk;
			const uint glyph = (cells[col] ? cells[col] : ' ') * kGlyphHeight;
			for (uint line = 0; line < kGlyphHeight; ++line) {
				byte *dest = pixels.data() + (row * kGlyphHeight + line) * 2 * AppleDisplay::kWidth + col * 14;
				const uint bits = (_appleFont[glyph + line] & 127) | (_appleFont[kFontPlane + glyph + line] << 7);
				for (uint dot = 0; dot < 14; ++dot)
					dest[dot] = dest[dot + AppleDisplay::kWidth] = ((bits >> dot) & 1) != inverse ? kWhite : 0;
			}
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
					ApplePage card;
					Bytes pixels;
					if (!AppleDisplay::drawSceneCard(data, kMovieBeginsScene, card) ||
						!AppleDisplay::renderPage(card.main, card.auxiliary, pixels))
						return Common::kReadingFailed;
					Common::Keymap *gate = _system->getEventManager()->getKeymapper()->getKeymap("castlegate");
					gate->setEnabled(true);
					debug(1, "Labyrinth: Apple II movie begins");
					showPage(*_system, pixels, cyclesToMillis(kSceneCardCycles), true);
					gate->setEnabled(false);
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
