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

#ifndef LABYRINTH_MSX_OPENING_H
#define LABYRINTH_MSX_OPENING_H

#include "labyrinth/msx/game/clock.h"
#include "labyrinth/msx/graphics/intro.h"

namespace Labyrinth {

namespace MSX2 {

struct Adventure;
class Music;
class PsgOutput;

class OpeningEvents {
public:
	virtual ~OpeningEvents() {}
	virtual bool pollOpeningInput() = 0;
	virtual void titleScrolled() = 0;
	virtual void waitOrSkip() = 0;
	virtual void clearMessage() = 0;
	virtual void showMessage(uint16 address) = 0;
};

class StoryEvents : public OpeningEvents {
public:
	StoryEvents(Polling &input, Messages &messages, Scene scene)
		: _input(input), _messages(messages), _scene(scene) {}
	bool pollOpeningInput() override;
	void waitOrSkip() override { _input.waitOrSkip(); }

	void clearMessage() override { _messages.clear(_scene); }

	void showMessage(uint16 address) override { _messages.show(_scene, address); }

private:
	Polling &_input;
	Messages &_messages;
	Scene _scene;
};

class Opening {
public:
	Opening(Pages &pages, Bytes resources, OpeningEvents &events);
	bool runOpening(Adventure &game, Music &music, PsgOutput &output);
	bool runDefeat(Adventure &game, Music &music, PsgOutput &output, Messages &messages, bool timedOut);
	bool runVictory(Adventure &game, Music &music, PsgOutput &output, Polling &input);
	void showTitle();
	void showSpeech();
	void showVictory();
	bool startGame() const { return _skipTitle; }

private:
	void showDefeat(Messages &messages, bool timedOut);
	void pollDelay();
	void waitPose();
	void animateSpeech();
	void printCredits(uint offset, uint16 x, uint16 y);
	void cycleOutcome(uint start, uint last);
	void cycleColors(uint start, uint last);
	void scrollTitle();
	void beginSpeech();
	void endSpeech();

	Pages &_pages;
	Bytes _resources;
	IntroArt _art;
	OpeningEvents &_events;
	bool _skipTitle;
	bool _skipSpeech;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
