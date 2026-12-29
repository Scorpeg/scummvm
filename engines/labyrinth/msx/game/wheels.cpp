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

#include "labyrinth/msx/game/wheels.h"

namespace Labyrinth {

namespace MSX2 {

enum {
	kReturnKey = 13,
	kSpaceKey = 32,
	kActive = 0xff,
	kFirstItemVerb = kGive,
	kOpenDoor = (kOpen << 8) | kDoor,
	kThrowStone = (kThrow << 8) | kStone,
	kThrowCrystal = (kThrow << 8) | kCrystalBall,
	kRepeatLimit = 5,
	kRepeatOddPtr = 0x1e6e,
	kRepeatEven = 0xb9bb,
	kDefaultWords = 0x68,
	kVerbMask = 0xc0,
	kOperandMask = 0x30
};

int rangeSide(byte value, byte first, byte last, bool inclusive) {
	if (value <= first)
		return inclusive && value == first ? 0 : int(first) - last;
	if (value >= last)
		return inclusive && value == last ? 0 : int(last) - first;
	return 0;
}

byte cursorDirection(const ControlSample &input) {
	static const byte directions[] = {0, 7, 1, 8, 5, 6, 0, 0, 3, 0, 2, 0, 4, 0, 0, 0};
	return directions[input.left | input.up << 1 | input.down << 2 | input.right << 3];
}

void Controls::poll(const ControlSample &input) {
	const byte direction = input.stick ? input.stick : cursorDirection(input);
	const bool active[] = {
		direction == 1 || direction == 2 || direction == 8,
		direction >= 4 && direction <= 6,
		direction >= 2 && direction <= 4,
		direction >= 6,
		input.space || input.primary,
		input.secondary
	};
	for (uint i = 0; i < kConfirm; ++i) {
		pressed[i] = active[i] && !held[i] ? kHeld : 0;
		held[i] = active[i] ? kHeld : 0;
	}
	byte key = 0;
	if (input.enter)
		key = kReturnKey;
	else if (input.space)
		key = kSpaceKey;
	pressed[kConfirm] = held[kConfirm] == key ? 0 : key;
	held[kConfirm] = key;
}

byte Controls::skipKey() const {
	if (held[kConfirm])
		return held[kConfirm];
	return held[kPrimary] ? held[kPrimary] : held[kSecondary];
}

void CommandState::loadDefaults(Bytes room) {
	verb = room[kDefaultWords];
	target = room[kDefaultWords + 1];
	item = room[kDefaultWords + 2];
	memcpy(inventory, room.data() + kDefaultWords + 3, sizeof(inventory));
}

void CommandState::clearFlags() {
	memset(flags + kFirstVerb, 0, kLastItem);
}

bool CommandState::usesItem() const {
	return !rangeSide(verb, kFirstItemVerb, kTake - 1, true);
}

byte CommandState::operand() const {
	if (verb < kFirstItemVerb)
		return target;
	return verb < kTake ? item : 0;
}

byte CommandState::neighbor(byte word, int step) const {
	if (rangeSide(word, kFirstItem, kLastItem, true))
		return word ? word + step : 0;
	for (int next = word + step; next >= kFirstItem && next <= kLastItem; next += step)
		if (inventory[next - kFirstItem])
			return next;
	return 0;
}

bool CommandState::submit() {
	flags[verb] = kActive;
	const byte object = operand();
	if (verb < kTake)
		flags[object] = kActive;
	const uint16 command = (verb << 8) | (verb < kTake ? object : verb);
	if (lastCommand != command) {
		lastCommand = command;
		repeats = 0;
		return false;
	}
	if (command == kOpenDoor || command == kThrowStone || command == kThrowCrystal || verb == kTake)
		return false;
	return ++repeats >= kRepeatLimit;
}

Wheels::Wheels(Pages &pages, Messages &messages, Bytes text, Bytes fixed, CommandState &state)
	: _pages(pages), _messages(messages), _text(text), _repeatOdd(fixed.getUint16LEAt(kRepeatOddPtr)), _state(state) {
}

void Wheels::reset() {
	_open = 0;
	_column = kVerb;
	draw(0);
}

bool Wheels::update(Controls &controls, Scene scene, byte seconds, bool descending, bool ascending) {
	if (!_open) {
		if (descending || ascending)
			return false;
		_messages.tick(scene);
	}
	if (controls.pressed[kPrimary]) {
		reset();
		if (_state.submit()) {
			_messages.clear(scene);
			const uint16 message = (seconds & 1) ? _repeatOdd : (uint16)kRepeatEven;
			_messages.show(scene, message);
			_state.clearFlags();
		}
	}
	if (_open)
		navigate(controls);
	if (controls.pressed[kSecondary] || controls.pressed[kConfirm] == kReturnKey) {
		_open = controls.pressed[kSecondary] ? controls.pressed[kSecondary] : controls.pressed[kConfirm];
		_column = kVerb;
		draw(kVerbMask);
	}
	if (_open)
		return true;
	_pages.resetMode();
	drawCount();
	publish();
	return false;
}

void Wheels::navigate(Controls &controls) {
	if (controls.pressed[kSecondary] || controls.pressed[kConfirm] == kReturnKey) {
		_open = 0;
		controls.pressed[kSecondary] = controls.pressed[kConfirm] = 0;
		draw(0);
	} else if (controls.held[kUp]) {
		move(-1);
	} else if (controls.held[kDown]) {
		move(1);
	} else if (controls.pressed[kRight]) {
		if (_column == kVerb) {
			if (_state.verb < kTake)
				_column = _state.verb < kFirstItemVerb ? kTarget : kItem;
			draw(_column == kVerb ? kVerbMask : kOperandMask);
		}
	} else if (controls.pressed[kLeft] && _column != kVerb) {
		_column = kVerb;
		draw(kVerbMask);
	}
}

void Wheels::move(int step) {
	static const byte first[] = {kFirstVerb, kFirstTarget, kFirstItem};
	static const byte last[] = {kLastVerb, kLastTarget, kLastItem};
	byte *const columns[] = {&_state.verb, &_state.target, &_state.item};
	byte &word = *columns[_column];
	const int side = rangeSide(word, first[_column], last[_column], false);
	if (step < 0 ? side < 0 : side > 0)
		return;
	const byte next = _state.neighbor(word, step);
	if (next) {
		word = next;
		draw(_column == kVerb ? kVerbMask : kOperandMask);
	}
}

} // namespace MSX2

} // namespace Labyrinth
