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

#include "labyrinth/msx/game/opening.h"

#include "labyrinth/msx/game/dispatch.h"
#include "labyrinth/msx/sound/fm.h"

namespace Labyrinth {

namespace MSX2 {

enum {
	kCreditEnd = 0xff,
	kSpeechTrack = 0,
	kTitleTrack = 1,
	kOutcomeTrack = 5,
	kTitleTheme = 0,
	kSpeechTheme = 6,
	kExtraIntro = 20,
	kDefeatWait = 60,
	kOutcomePulses = 48,
	kGameOver = 0x1f22,
	kTimeOver = 0x1f2c,
	kTitleColors = 0x03c0,
	kLastTitleByte = 0x0a20,
	kSpeechFadeIn = 0x0b85,
	kSpeechFadeOut = 0x0c85,
	kLastFadeByte = 0x0d85,
	kCreditText = 0x1e00,
	kTrademark = 0x1ed8,
	kVictoryMessage = 0xb96c,
	kFirstLinePointer = 0x02f1,
	kLineStride = 7,
	kSpeechLines = 9,
	kInputPolls = 6,
	kPoseDelays = 24,
	kScrollSteps = 48,
	kTitleCycles = 3,
	kCreditCycles = 5,
	kSpeechPoses = 5
};

bool StoryEvents::pollOpeningInput() {
	ControlSample sample;
	_input.readControls(sample);
	if (_input.stopped() || sample.anyKey || sample.space || sample.enter)
		return true;
	_input._controls.poll(sample);
	return _input._controls.held[kPrimary] || _input._controls.held[kSecondary];
}

Opening::Opening(Pages &pages, Bytes resources, OpeningEvents &events)
	: _pages(pages), _resources(resources), _art(resources), _events(events),
	  _skipTitle(false), _skipSpeech(false) {
}

bool Opening::runOpening(Adventure &game, Music &music, PsgOutput &output) {
	_skipTitle = _skipSpeech = false;
	do {
		if (music.available())
			music.playTrack(kTitleTrack);
		const byte sequence = music.available() ? kExtraIntro : kTitleTheme;
		if (!music.playTheme(game.clock, sequence, sequence))
			return false;
		showTitle();
		music.silence(output);
		if (music.available()) {
			music.playTrack(kSpeechTrack);
			music.selectTrack(kTitleTrack);
		} else if (!music.playTheme(game.clock, kSpeechTheme)) {
			return false;
		}
		showSpeech();
		music.silence(output);
	} while (!_skipTitle);
	_art.loadLettering(_pages);
	game.selector = kOuterWall;
	return true;
}

bool Opening::runDefeat(Adventure &game, Music &music, PsgOutput &output, Messages &messages, bool timedOut) {
	_skipSpeech = false;
	_pages.resetMode();
	memset(_pages.active(), 0, kVisibleSize);
	if (music.available())
		music.playTrack(kOutcomeTrack);
	else if (!music.playTheme(game.clock, kSpeechTheme))
		return false;
	showDefeat(messages, timedOut);
	music.silence(output);
	game.selector = kOpening;
	return true;
}

bool Opening::runVictory(Adventure &game, Music &music, PsgOutput &output, Polling &input) {
	music.silence(output);
	if (music.available())
		music.playTrack(kOutcomeTrack);
	else if (!music.playTheme(game.clock, kTitleTheme))
		return false;
	_pages.fade(input);
	_pages.clearRoom(0);
	showVictory();
	return true;
}

void Opening::pollDelay() {
	for (uint i = 0; i < kInputPolls; ++i) {
		if (_events.pollOpeningInput()) {
			_skipSpeech = _skipTitle = true;
			return;
		}
	}
}

void Opening::waitPose() {
	for (uint i = 0; i < kPoseDelays; ++i) {
		pollDelay();
		if (_skipSpeech)
			return;
	}
}

void Opening::printCredits(uint offset, uint16 x, uint16 y) {
	_pages.setInk(kWhiteInk);
	for (;;) {
		pollDelay();
		const byte code = _resources[offset++];
		if (code == kCreditEnd)
			return;
		_art.printCharacter(_pages, code, x, y);
	}
}

void Opening::cycleColors(uint start, uint last) {
	for (uint i = start; i <= last; ++i) {
		if ((i - start) % kPaletteSize == 0)
			_pages.rewindColors();
		if (start != kSpeechFadeOut && _events.pollOpeningInput()) {
			_skipTitle = true;
			if (start == kSpeechFadeIn)
				_skipSpeech = true;
			return;
		}
		pollDelay();
		_pages.sendColor(_resources[i]);
	}
}

void Opening::scrollTitle() {
	if (_skipTitle)
		return;
	for (uint i = 0; i < kScrollSteps; ++i) {
		if (_events.pollOpeningInput()) {
			_skipTitle = true;
			return;
		}
		_art.scrollTitle(_pages);
		_events.titleScrolled();
	}
	_pages.copyVisible();
}

void Opening::showTitle() {
	_pages.resetOpening(false);
	_pages.clearColors();
	_art.drawBackdrop(_pages);
	_art.loadLettering(_pages);
	printCredits(kTrademark, 208, 64);
	for (uint i = 0; i < kTitleCycles; ++i)
		cycleColors(kTitleColors, kLastTitleByte);
	scrollTitle();
	if (!_skipTitle)
		printCredits(kCreditText, 8, 96);
	if (!_skipTitle) {
		for (uint i = 0; i < kCreditCycles; ++i)
			cycleColors(kTitleColors, kLastTitleByte);
	}
	_pages.clearColors();
}

void Opening::animateSpeech() {
	uint offset = _art.drawPose(_pages);
	for (uint i = 1; i < kSpeechPoses; ++i) {
		offset = _art.drawPose(_pages, offset);
		waitPose();
	}
	_art.drawPose(_pages);
}

void Opening::beginSpeech() {
	_pages.resetOpening(true);
	_skipSpeech = false;
	_art.startSpeech(_pages);
	cycleColors(kSpeechFadeIn, kSpeechFadeOut);
}

void Opening::endSpeech() {
	_skipSpeech = false;
	cycleColors(kSpeechFadeOut, kLastFadeByte);
}

void Opening::showSpeech() {
	beginSpeech();
	for (uint i = 0; !_skipSpeech; ++i) {
		_events.clearMessage();
		if (i == kSpeechLines) {
			_events.clearMessage();
			break;
		}
		_events.showMessage(_resources.getUint16LEAt(kFirstLinePointer + i * kLineStride));
		animateSpeech();
		animateSpeech();
	}
	endSpeech();
}

void Opening::cycleOutcome(uint start, uint last) {
	for (uint i = start; i <= last; ++i) {
		if ((i - start) % kPaletteSize == 0)
			_pages.rewindColors();
		if (_events.pollOpeningInput())
			_skipSpeech = _skipTitle = true;
		_pages.sendColor(_resources[i]);
	}
}

void Opening::showDefeat(Messages &messages, bool timedOut) {
	messages.printDefeat();
	_pages.rewindColors();
	for (uint i = 0; i < kPaletteSize - 2; ++i)
		_pages.sendColor(0);
	_pages.sendColor(0x77);
	_pages.sendColor(7);
	for (uint wait = 0; wait < kDefeatWait; ++wait) {
		waitPose();
		if (_skipSpeech)
			break;
	}
	_pages.clearColors();
	_skipSpeech = false;
	memset(_pages.active(), 0, kVisibleSize);
	_art.loadLettering(_pages);
	printCredits(timedOut ? kTimeOver : kGameOver, 96, 88);
	for (uint pulse = 0; pulse < kOutcomePulses; ++pulse) {
		cycleOutcome(kSpeechFadeIn, kSpeechFadeOut);
		waitPose();
		waitPose();
		cycleOutcome(kSpeechFadeOut, kLastFadeByte);
		if (_skipSpeech)
			break;
	}
}

void Opening::showVictory() {
	beginSpeech();
	_events.clearMessage();
	_events.showMessage(kVictoryMessage);
	animateSpeech();
	animateSpeech();
	_events.clearMessage();
	_events.waitOrSkip();
	endSpeech();
}

} // namespace MSX2

} // namespace Labyrinth
