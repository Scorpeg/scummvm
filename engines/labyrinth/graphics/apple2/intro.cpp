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

#include "common/config-manager.h"
#include "common/debug.h"
#include "common/events.h"
#include "common/system.h"

#include "engines/util.h"

#include "graphics/paletteman.h"

#include "labyrinth/graphics/apple2/display.h"
#include "labyrinth/loaders/apple2.h"
#include "labyrinth/loaders/media.h"

namespace Labyrinth {

namespace {

enum {
	kClockTwice = 2040969,
	kPublisherWait = 4951220,
	kTitleWait = 9970265,
	kPaletteSize = 16
};

void showPage(OSystem &system, const Bytes &pixels, uint32 cycles) {
	system.copyRectToScreen(pixels.data(), AppleDisplay::kWidth, 0, 0, AppleDisplay::kWidth, AppleDisplay::kHeight);
	system.updateScreen();
	const uint32 duration = (uint64(cycles) * 2000 + kClockTwice - 1) / kClockTwice;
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

Common::Error LabyrinthEngine::runAppleIntro() {
	AppleStartup data;
	ApplePage title;
	if (!mountAppleFiles(Common::FSNode(ConfMan.getPath("path")), _media) ||
		!AppleLoader(_media).loadStartup(data))
		return Common::kNoGameDataFoundError;

	Bytes publisherPixels, titlePixels;
	if (!AppleDisplay::renderPage(data.publisher, Bytes(), publisherPixels) ||
		!AppleDisplay::drawTitle(data, title) ||
		!AppleDisplay::renderPage(title.main, title.auxiliary, titlePixels))
		return Common::kReadingFailed;

	initGraphics(AppleDisplay::kWidth, AppleDisplay::kHeight);
	_system->getPaletteManager()->setPalette(AppleDisplay::palette(), 0, kPaletteSize);
	debug(1, "Labyrinth: Apple II publisher");
	showPage(*_system, publisherPixels, kPublisherWait);
	if (shouldQuit())
		return Common::kNoError;
	debug(1, "Labyrinth: Apple II title");
	showPage(*_system, titlePixels, kTitleWait);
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
			debug(1, "Labyrinth: selected slot %d%s", _currentSlot + 1, restart ? " for restart" : "");
			return Common::kNoError;
		}
		_system->updateScreen();
		_system->delayMillis(10);
	}
	return Common::kNoError;
}

} // namespace Labyrinth
