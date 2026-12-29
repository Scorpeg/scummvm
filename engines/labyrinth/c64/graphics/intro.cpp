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

#include "labyrinth/c64/graphics/intro.h"

#include "audio/mixer.h"

#include "common/events.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "engines/engine.h"

#include "labyrinth/c64/graphics/renderer.h"
#include "labyrinth/c64/graphics/startup_clock.h"
#include "labyrinth/c64/sound/logo_audio.h"
#include "labyrinth/shared/debugger.h"
#include "labyrinth/shared/startup.h"

namespace Labyrinth {

namespace {

enum LogoFrame {
	kBlackFrame = -3,
	kBrownFrame,
	kLogoFrame
};

} // namespace

bool C64Intro::showLogo() const {
	Bytes bitmap;
	Bytes background;
	Bytes pixels;
	uint32 bitmapReadCycles;
	if (!decodeLogoBitmap(_startup.logo, bitmap, &bitmapReadCycles) || !C64Renderer::renderLogoBitmap(bitmap, background))
		return false;
	C64Renderer::setupScreen(_system);
	if (!_startup.publisher.empty()) {
		if (!C64Renderer::renderPublisher(_startup.publisher, pixels))
			return false;
		C64Renderer::copyToScreen(_system, pixels);
		_system.updateScreen();
		const uint32 start = _system.getMillis();
		const uint32 duration = cyclesToMillis(kPublisherCycles);
		while (!_debugger.hasJump() && !Engine::shouldQuit()) {
			Common::Event event;
			while (_system.getEventManager()->pollEvent(event)) {
			}
			const uint32 elapsed = _system.getMillis() - start;
			if (elapsed >= duration)
				break;
			_system.delayMillis(MIN<uint32>(5, duration - elapsed));
		}
		if (_debugger.hasJump() || Engine::shouldQuit())
			return true;
	}
	LogoScore score;
	const uint phase = _startup.publisher.empty() ? kLogoEntryPhase : kRetailLogoPhase;
	if (!score.load(_startup.logo, phase, bitmapReadCycles))
		return false;
	const uint32 duration = cyclesToMillis(score.duration());
	LogoSound sound(score);
	if (!sound.start(_mixer.getOutputRate()))
		warning("Labyrinth: could not start logo sound");
	const uint32 start = _system.getMillis();
	int previous = kBlackFrame;
	_system.fillScreen(0);
	_system.updateScreen();
	while (!_debugger.hasJump() && !Engine::shouldQuit()) {
		const uint32 elapsed = _system.getMillis() - start;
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
				_system.fillScreen(kLogoGroundColor);
			} else {
				pixels = background;
				if (sprite >= 0 && !C64Renderer::overlayLogoSprite(_startup.logo, (byte)sprite, pixels))
					return false;
				C64Renderer::copyToScreen(_system, pixels);
			}
			_system.updateScreen();
			previous = sprite;
		}
		Common::Event event;
		while (_system.getEventManager()->pollEvent(event)) {
		}
		_system.updateScreen();
		const uint32 now = _system.getMillis() - start;
		if (now < next)
			_system.delayMillis(MIN<uint32>(5, next - now));
	}
	_system.fillScreen(0);
	_system.updateScreen();
	return true;
}

bool C64Intro::showTitle() const {
	Bytes screen;
	Bytes font;
	Bytes pixels;
	uint32 readCycles;
	if (!decodeTitle(_startup.title, screen, font, &readCycles) || !C64Renderer::renderTitle(screen, font, pixels))
		return false;
	C64Renderer::setupScreen(_system);
	_system.fillScreen(0);
	_system.updateScreen();
	const uint32 prepCycles = titleSetupCycles(readCycles);
	const uint phase = _startup.publisher.empty() ? kTitleEntryPhase : kRetailTitlePhase;
	const uint32 displayPhase = (phase + prepCycles) % kNtscFrameCycles;
	const uint32 enable = cyclesToMillis(prepCycles);
	const uint32 duration = cyclesToMillis(prepCycles + titleDuration(displayPhase));
	const uint32 start = _system.getMillis();
	bool displayed = false;
	while (!_debugger.hasJump() && !Engine::shouldQuit() && _system.getMillis() - start < duration) {
		if (!displayed && _system.getMillis() - start >= enable) {
			C64Renderer::copyToScreen(_system, pixels);
			displayed = true;
		}
		Common::Event event;
		while (_system.getEventManager()->pollEvent(event)) {
		}
		_system.updateScreen();
		const uint32 elapsed = _system.getMillis() - start;
		const uint32 next = displayed ? duration : enable;
		if (elapsed < next) {
			const uint32 left = next - elapsed;
			_system.delayMillis(left < 10 ? left : 10);
		}
	}
	_system.fillScreen(0);
	_system.updateScreen();
	return true;
}

} // namespace Labyrinth
