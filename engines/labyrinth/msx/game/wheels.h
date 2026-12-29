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

#ifndef LABYRINTH_MSX_WHEELS_H
#define LABYRINTH_MSX_WHEELS_H

#include "labyrinth/msx/graphics/messages.h"

namespace Labyrinth {

namespace MSX2 {

int rangeSide(byte value, byte first, byte last, bool inclusive);

enum Control {
	kUp, kDown, kRight, kLeft, kPrimary, kSecondary, kConfirm, kControlCount
};

struct ControlSample {
	byte stick = 0;
	bool anyKey = false;
	bool left = false;
	bool up = false;
	bool down = false;
	bool right = false;
	bool primary = false;
	bool secondary = false;
	bool space = false;
	bool enter = false;
};

byte cursorDirection(const ControlSample &input);

struct Controls {
	enum { kHeld = 0xff };
	byte held[kControlCount] = {};
	byte pressed[kControlCount] = {};

	void poll(const ControlSample &input);
	byte skipKey() const;
};

enum WheelWord : byte {
	kOpen = 1, kAsk, kHit, kClose, kInsult, kPraise, kCall, kGive, kPut,
	kDrop, kEat, kThrow, kUse, kInventory, kTake, kTime, kSave, kLoad,
	kAlph = 20, kRock, kWall, kGoblin, kSirDidymus, kDoor, kKnocker,
	kJareth, kFirey, kHoggle, kRalph, kLudo, kWiseMan,
	kLeg = 34, kHead, kStone, kPlank, kKey, kCrystalBall, kCologne, kCent,
	kQuarter, kDollar, kTicket, kHand, kScissors, kCamera, kBracelet,
	kHelmet, kPopcorn, kLog, kPeach, kRing, kRuleBook
};

enum {
	kFirstVerb = kOpen,
	kLastVerb = kLoad,
	kFirstTarget = kAlph,
	kLastTarget = kWiseMan,
	kFirstItem = kLeg,
	kLastItem = kRuleBook,
	kItemCount = kLastItem - kFirstItem + 1
};

struct CommandState {
	byte verb = 0;
	byte target = 0;
	byte item = 0;
	byte inventory[kItemCount] = {};
	byte flags[kLastItem + 1] = {};
	uint16 lastCommand = 0;
	byte repeats = 0;

	byte &stock(WheelWord word) {
		assert(word >= kLeg && word <= kRuleBook);
		return inventory[word - kFirstItem];
	}

	void loadDefaults(Bytes room);
	void clearFlags();
	bool usesItem() const;
	byte operand() const;
	byte neighbor(byte word, int step) const;
	bool submit();
};

class Wheels {
public:
	Wheels(Pages &pages, Messages &messages, Bytes text, Bytes fixed, CommandState &state);
	void reset();
	bool update(Controls &controls, Scene scene, byte seconds, bool descending, bool ascending);
	byte openCode() const { return _open; }

private:
	enum Column { kVerb, kTarget, kItem };
	void navigate(Controls &controls);
	void move(int step);
	void draw(byte mask);
	void drawBox(uint box, byte color, bool label);
	void drawCount();
	void publish();

	Pages &_pages;
	Messages &_messages;
	Bytes _text;
	uint16 _repeatOdd;
	CommandState &_state;
	Column _column = kVerb;
	byte _open = 0;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
