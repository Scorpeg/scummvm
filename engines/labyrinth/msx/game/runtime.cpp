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

#include "common/system.h"
#include "graphics/paletteman.h"
#include "labyrinth/msx/game/runtime.h"

namespace Labyrinth {

namespace MSX2 {

static const uint kUpdateMillis = 100;

uint FrameClock::advance(uint cycles) {
	assert(cycles <= untilFrame());
	_phase = (_phase + cycles) % kCyclesPerFrame;
	_elapsed += cycles;
	if (_elapsed >= kCyclesPerSecond) {
		_elapsed -= kCyclesPerSecond;
		_seconds = (_seconds + 1) % 10;
	}
	_remainder += cycles * 1000;
	const uint milliseconds = _remainder / kCyclesPerSecond;
	_remainder %= kCyclesPerSecond;
	return milliseconds;
}

Runtime::Runtime(OSystem &system, Pages &pages, Adventure &game, Music &music, PsgOutput &sound) :
	_system(system), _pages(pages), _game(game), _music(music), _sound(sound), _deadline(system.getMillis()) {
	_pixels.resize(kScreenWidth * kVisibleRows);
}

void Runtime::pump() {
	Common::EventManager *events = _system.getEventManager();
	Common::Event event;
	while (events->pollEvent(event))
		_input.handleEvent(event);
	_stopped = _stopped || events->shouldQuit() || events->shouldReturnToLauncher();
}

void Runtime::readControls(ControlSample &sample) {
	pump();
	sample = _input.sample();
}

void Runtime::resume() {
	_interrupted = false;
	_deadline = _system.getMillis();
	_lastUpdate = _deadline - kUpdateMillis;
	_input = Input();
	_controls = Controls();
}

void Runtime::showFrame() {
	waitCycles(_clock.untilFrame());
}

void Runtime::waitForUpdate() {
	showFrame();
	const uint32 elapsed = _deadline - _lastUpdate;
	if (elapsed < kUpdateMillis)
		waitCycles(_clock.cyclesForMillis(kUpdateMillis - elapsed));
	_lastUpdate = _deadline;
}

void Runtime::present() {
	if (_game.slotRequest)
		return;
	byte rgb[kPaletteSize / 2 * 3];
	_pages.getPalette(rgb);
	_pages.compose(_pixels.data(), kScreenWidth);
	_system.getPaletteManager()->setPalette(rgb, 0, kPaletteSize / 2);
	_system.copyRectToScreen(_pixels.data(), kScreenWidth, 0, 0, kScreenWidth, kVisibleRows);
	_system.updateScreen();
}

void Runtime::waitCycles(uint cycles) {
	while (cycles && !stopped()) {
		const uint remaining = _clock.untilFrame();
		const uint step = MIN(cycles, remaining);
		cycles -= step;
		_deadline += _clock.advance(step);
		const int32 wait = int32(_deadline - _system.getMillis());
		if (wait > 0)
			_system.delayMillis(wait);
		if (step == remaining) {
			pump();
			if (stopped())
				break;
			_valid = _music.tick(_game.clock, _sound);
			if (!_valid) {
				_stopped = true;
				break;
			}
			present();
		}
	}
}

} // namespace MSX2

} // namespace Labyrinth
