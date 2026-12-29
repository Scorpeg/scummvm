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

#include "labyrinth/msx/game/commands.h"

namespace Labyrinth {

namespace MSX2 {

enum Reply : uint16 {
	kNoReply = 0,
	kNoDoor = 0xa18a,
	kNobodyHere = 0xa19f,
	kRockCannotHear = 0xa1b3,
	kTalkToWall = 0xa1d7,
	kHoggleCounts = 0xa1ea,
	kJarethMocks = 0xa20c,
	kRockSilent = 0xa226,
	kWallHabit = 0xa250,
	kCannotDrop = 0xa26c,
	kCannotEat = 0xa29d,
	kStalePopcorn = 0xa2b3,
	kEmptyBox = 0xa2e3,
	kAteTicket = 0xa2f6,
	kPeachSleep = 0xa313,
	kHourPassed = 0xa331,
	kGiftAccepted = 0xa360,
	kGiftRefused = 0xa375,
	kNotHungry = 0xa37e,
	kCannotHit = 0xa38a,
	kHurtHand = 0xa393,
	kJarethTaunts = 0xa3b1,
	kNowhereToPut = 0xa3db,
	kLudoMissedInsult = 0xa40c,
	kJarethWarns = 0xa454,
	kBrokenScissors = 0xa481,
	kNothingToTake = 0xa4c8,
	kWearingHelmet = 0xa4e5,
	kSweetScent = 0xa4f9,
	kJarethRetort = 0xab51,
	kCannotThrow = 0xb2cc,
	kOdorGone = 0xb83e
};

enum {
	kCommandBank = 0x11,
	kNothingPtr = 0x9b51,
	kThanksPtr = 0x98b8,
	kColognePtr = 0x9af5,
	kSaveRequest = 1,
	kLoadRequest = 2
};

static const uint16 kCallReplies[] = {kJarethMocks, kJarethWarns, kJarethRetort};
static const WheelWord kGifts[] = {kCamera, kCent, kQuarter, kDollar};

static bool doorAbsent(byte scene) {
	return scene == kBrickHallway || scene == kAlphAndRalph || scene == kStoneCorridor ||
		   scene == kDoorKnockers || scene == kGoblinCastle;
}

void Commands::say(uint16 message) {
	const Scene scene = Scene(_game.selector);
	_messages.clear(scene);
	_messages.show(scene, message);
}

uint16 Commands::eat() {
	CommandState &command = _game.command;
	if (command.flags[kTicket]) {
		if (!command.stock(kTicket))
			return _nothingHappens;
		--command.stock(kTicket);
		return kAteTicket;
	}
	if (command.flags[kPopcorn]) {
		if (command.stock(kPopcorn) == 1)
			return kEmptyBox;
		--command.stock(kPopcorn);
		return kStalePopcorn;
	}
	if (!command.flags[kPeach])
		return kCannotEat;
	if (!command.stock(kPeach))
		return _nothingHappens;
	--command.stock(kPeach);
	say(kPeachSleep);
	command.clearFlags();
	_input.delayPeach();
	_game.clock.subtractHour();
	return kHourPassed;
}

uint16 Commands::give() {
	CommandState &command = _game.command;
	if (command.flags[kPopcorn])
		return command.stock(kPopcorn) ? uint16(kNotHungry) : _nothingHappens;
	for (WheelWord gift : kGifts) {
		if (command.flags[gift]) {
			if (!command.stock(gift))
				return _nothingHappens;
			--command.stock(gift);
			return kGiftAccepted;
		}
	}
	return kGiftRefused;
}

uint16 Commands::use() {
	CommandState &command = _game.command;
	if (command.flags[kHelmet])
		return command.stock(kHelmet) ? uint16(kWearingHelmet) : _nothingHappens;
	if (command.flags[kCologne]) {
		if (_motion.odor) {
			_game.wearingCologne = false;
			_pages.restoreGray(_motion.odor);
			return kOdorGone;
		}
		if (!command.stock(kCologne))
			return _nothingHappens;
		if (_game.wearingCologne)
			return _tooMuchCologne;
		_game.wearingCologne = true;
		return kSweetScent;
	}
	if (command.flags[kScissors])
		return kBrokenScissors;
	if (!command.flags[kRuleBook] || !command.stock(kRuleBook))
		return _nothingHappens;
	command.clearFlags();
	_game.clock.subtractHour();
	_input.waitOrSkip();
	return kHourPassed;
}

uint16 Commands::chooseReply() {
	const byte *flags = _game.command.flags;
	const bool missingDoor = flags[kDoor] && doorAbsent(_game.selector);
	if (flags[kAsk]) {
		if (missingDoor)
			return kNoDoor;
		if (flags[kRock])
			return kRockCannotHear;
		return flags[kWall] ? uint16(kTalkToWall) : _nothingHappens;
	}
	if (flags[kCall]) {
		if (flags[kHoggle])
			return kHoggleCounts;
		if (flags[kJareth]) {
			if (_game.jarethCalls >= ARRAYSIZE(kCallReplies))
				_game.jarethCalls = 0;
			return kCallReplies[_game.jarethCalls++];
		}
		if (flags[kRock])
			return kRockSilent;
		return flags[kWall] ? uint16(kTalkToWall) : _nothingHappens;
	}
	if (flags[kClose])
		return _nothingHappens;
	if (flags[kPraise]) {
		if (missingDoor)
			return kNoDoor;
		if (flags[kJareth])
			return _jarethThanks;
		if (flags[kWall])
			return kWallHabit;
		return flags[kRock] ? uint16(kRockCannotHear) : _nothingHappens;
	}
	if (flags[kDrop])
		return kCannotDrop;
	if (flags[kEat])
		return eat();
	if (flags[kGive])
		return give();
	if (flags[kHit]) {
		if (missingDoor || flags[kWall])
			return kHurtHand;
		if (flags[kJareth])
			return kJarethTaunts;
		return flags[kRock] ? kCannotHit : kNobodyHere;
	}
	if (flags[kPut])
		return kNowhereToPut;
	if (flags[kInsult]) {
		if (flags[kLudo])
			return kLudoMissedInsult;
		if (missingDoor)
			return kNoDoor;
		if (flags[kWall])
			return kWallHabit;
		if (flags[kJareth])
			return kJarethWarns;
		return flags[kRock] ? uint16(kRockCannotHear) : _nothingHappens;
	}
	if (flags[kTime]) {
		_messages.showClock(Scene(_game.selector), _game.clock);
		return kNoReply;
	}
	if (flags[kTake])
		return kNothingToTake;
	if (flags[kOpen])
		return _nothingHappens;
	if (flags[kUse])
		return use();
	if (flags[kThrow])
		return kCannotThrow;
	if (flags[kSave])
		_game.slotRequest = kSaveRequest;
	else if (flags[kLoad])
		_game.slotRequest = kLoadRequest;
	return kNoReply;
}

uint16 Commands::runShared(BankMap &banks) {
	banks.select(kMiddleWindow, kCommandBank);
	_nothingHappens = banks.view(kNothingPtr).getUint16LEAt(0);
	_jarethThanks = banks.view(kThanksPtr).getUint16LEAt(0);
	_tooMuchCologne = banks.view(kColognePtr).getUint16LEAt(0);
	CommandState &command = _game.command;
	if (command.flags[kUse] && command.flags[kHelmet] && command.stock(kHelmet))
		_motion.waitForInput = true;
	const uint16 reply = chooseReply();
	if (reply)
		say(reply);
	command.clearFlags();
	return reply;
}

} // namespace MSX2

} // namespace Labyrinth
