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

#include "labyrinth/shared/input.h"

#include "common/keyboard.h"

namespace Labyrinth {

namespace {

const byte kAppleDirections[] = {
	kStickLeft, kStickUp, kStickRight, kStickDown,
	kStickUp | kStickLeft, kStickUp | kStickRight,
	kStickDown | kStickLeft, kStickDown | kStickRight
};

enum {
	kShiftedKey = 0x40,
	kNoKeysPressed = 0xff
};

enum {
	kLeftShift = 7 * 8 + 1,
	kRightShift = 4 * 8 + 6
};

enum {
	kShiftOffset = 0x1858,
	kExtraRows = 0x1859,
	kRowPins = 0x185a,
	kExtraCols = 0x185b,
	kColumnPins = 0x185c,
	kLastBit = 0x185d,
	kRowBit = 0x185e,
	kHeldKey = 0x185f,
	kCpuPort = 1,
	kTableBank = 0x24,
	kGameBank = 0x25
};

static const Common::KeyCode kKeyMatrix[8][8] = {
	{Common::KEYCODE_BACKSPACE, Common::KEYCODE_RETURN, Common::KEYCODE_RIGHT, Common::KEYCODE_F7,
	 Common::KEYCODE_F1, Common::KEYCODE_F3, Common::KEYCODE_F5, Common::KEYCODE_DOWN},
	{Common::KEYCODE_3, Common::KEYCODE_w, Common::KEYCODE_a, Common::KEYCODE_4,
	 Common::KEYCODE_z, Common::KEYCODE_s, Common::KEYCODE_e, Common::KEYCODE_INVALID},
	{Common::KEYCODE_5, Common::KEYCODE_r, Common::KEYCODE_d, Common::KEYCODE_6,
	 Common::KEYCODE_c, Common::KEYCODE_f, Common::KEYCODE_t, Common::KEYCODE_x},
	{Common::KEYCODE_7, Common::KEYCODE_y, Common::KEYCODE_g, Common::KEYCODE_8,
	 Common::KEYCODE_b, Common::KEYCODE_h, Common::KEYCODE_u, Common::KEYCODE_v},
	{Common::KEYCODE_9, Common::KEYCODE_i, Common::KEYCODE_j, Common::KEYCODE_0,
	 Common::KEYCODE_m, Common::KEYCODE_k, Common::KEYCODE_o, Common::KEYCODE_n},
	{Common::KEYCODE_PLUS, Common::KEYCODE_p, Common::KEYCODE_l, Common::KEYCODE_MINUS,
	 Common::KEYCODE_PERIOD, Common::KEYCODE_SEMICOLON, Common::KEYCODE_LEFTBRACKET, Common::KEYCODE_COMMA},
	{Common::KEYCODE_INVALID, Common::KEYCODE_RIGHTBRACKET, Common::KEYCODE_QUOTE, Common::KEYCODE_HOME,
	 Common::KEYCODE_INVALID, Common::KEYCODE_EQUALS, Common::KEYCODE_INVALID, Common::KEYCODE_SLASH},
	{Common::KEYCODE_1, Common::KEYCODE_BACKQUOTE, Common::KEYCODE_INVALID, Common::KEYCODE_2,
	 Common::KEYCODE_SPACE, Common::KEYCODE_INVALID, Common::KEYCODE_q, Common::KEYCODE_ESCAPE}};

} // namespace

void enqueueKey(byte *workRam, byte key) {
	workRam[kKeyQueueReady] = 0;
	const byte count = workRam[kKeyQueueLength];
	if (count != kKeyCapacity) {
		workRam[kKeyQueue + count] = key;
		++workRam[kKeyQueueLength];
	}
	workRam[kKeyQueueReady] = 0xff;
}

void enqueueAppleKey(byte *workRam, byte key) {
	const byte count = workRam[kKeyQueueLength];
	if (count < kAppleKeyCapacity) {
		workRam[kKeyQueue + count] = key;
		++workRam[kKeyQueueLength];
	}
	workRam[kKeyQueueReady] = 0xff;
}

bool readQueuedKey(byte *workRam, byte &key) {
	if (!(workRam[kKeyQueueReady] & 0x80))
		return false;
	key = workRam[kKeyQueue];
	byte offset = 0;
	do {
		workRam[kKeyQueue + offset] = workRam[kKeyQueue + 1 + offset];
		++offset;
	} while (offset != workRam[kKeyQueueLength]);
	--workRam[kKeyQueueLength];
	return true;
}

void InputState::sampleJoystick(byte *workRam) {
	portDirectionA = 0xff;
	portA = 0xff;
	portDirectionB = 0;
	workRam[kSampledButtons] = ~portPins & kStickButtons;
	accumulatedButtons |= workRam[kSampledButtons];
}

byte InputState::pollAppleKey(byte *workRam) {
	const byte key = _appleKey;
	_appleKey = 0;
	if (key && key != kKeyIgnored && key != kAppleMuteKey) {
		const byte index = kAppleLeftKey - key;
		if (index < ARRAYSIZE(kAppleDirections))
			setAppleDirection(index);
		else
			enqueueAppleKey(workRam, key);
	}
	return key;
}

void InputState::setAppleDirection(uint index) {
	if (index < ARRAYSIZE(kAppleDirections))
		_pendingDirection = kAppleDirections[index];
}

void InputState::clearAppleStick(byte *workRam) {
	accumulatedButtons = 0;
	workRam[kSampledButtons] = workRam[kJoystickFire] = workRam[kFireLatch] = 0;
	workRam[kHorizontalInput] = workRam[kVerticalInput] = 0;
}

void InputState::sampleAppleStick(byte *workRam) {
	byte sample = ~portPins & kStickButtons;
	const bool fire = (sample & kStickFire) != 0;
	if (_fireDown)
		sample &= ~kStickFire;
	_fireDown = fire;
	workRam[kSampledButtons] = sample;
	accumulatedButtons |= sample;
}

void InputState::consumeAppleStick(byte *workRam) {
	const byte previous = _keyDirection;
	_keyDirection = _pendingDirection;
	_pendingDirection = 0;
	if (_keyDirection || previous)
		accumulatedButtons = _keyDirection ? _keyDirection : previous;
	decodeButtons(workRam);
	if (workRam[kJoystickFire]) {
		workRam[kFireLatch] = 0xff;
		enqueueAppleKey(workRam, kKeyReturn);
	}
}

void InputState::decodeButtons(byte *workRam) {
	if (accumulatedButtons != previousButtons) {
		previousButtons = accumulatedButtons;
		byte horizontal = 0;
		byte vertical = 0;
		if (accumulatedButtons & kStickUp) {
			++directionActivity;
			++vertical;
		}
		if (accumulatedButtons & kStickDown) {
			++directionActivity;
			--vertical;
		}
		if (accumulatedButtons & kStickLeft) {
			++directionActivity;
			--horizontal;
		}
		if (accumulatedButtons & kStickRight) {
			++directionActivity;
			++horizontal;
		}
		workRam[kJoystickFire] = (accumulatedButtons & kStickFire) != 0;
		workRam[kHorizontalInput] = horizontal;
		workRam[kVerticalInput] = vertical;
	}
	accumulatedButtons = 0;
	if (!(directionActivity & 0x80))
		directionActivity = 0;
}

void InputState::consumeJoystick(byte *workRam) {
	decodeButtons(workRam);
	if (!(workRam[kSampledButtons] & kStickFire)) {
		workRam[kFireLatch] = 0;
	} else if (!workRam[kFireLatch]) {
		workRam[kFireLatch] = 0xff;
		enqueueKey(workRam, kKeyReturn);
	}
}

bool KeyTable::loadApple(const Bytes &resident) {
	const uint kTranslationOffset = 0x869;
	if (resident.size() < kTranslationOffset + sizeof(_codes))
		return false;
	memcpy(_codes, resident.data() + kTranslationOffset, sizeof(_codes));
	return true;
}

bool KeyTable::load(const Bytes &bank) {
	if (bank.size() < kKeyTableOffset + 128)
		return false;
	for (uint i = 0; i < 128; ++i)
		_codes[i] = bank[kKeyTableOffset + i];
	return true;
}

static int matrixPosition(Common::KeyCode key) {

	if (key == Common::KEYCODE_KP_ENTER)
		key = Common::KEYCODE_RETURN;
	if (key == Common::KEYCODE_LEFT)
		return 2 * 8 + 0;
	if (key == Common::KEYCODE_UP)
		return 7 * 8 + 0;
	for (uint portABit = 0; portABit < 8; ++portABit)
		for (uint portBBit = 0; portBBit < 8; ++portBBit)
			if (kKeyMatrix[portABit][portBBit] == key && key != Common::KEYCODE_INVALID)
				return (int)(portBBit * 8 + portABit);
	return -1;
}

void InputState::resetKeyboard() {
	_matrix = _sampledMatrix = 0;
	_keyChanges.clear();
}

void InputState::setWheelKey(byte key, bool pressed) {
	switch (key) {
	case kKeyWheelUp:
		setMatrixKey(Common::KEYCODE_UP, pressed);
		break;
	case kKeyWheelDown:
		setMatrixKey(Common::KEYCODE_DOWN, pressed);
		break;
	case kKeyWheelSwitch:
		setMatrixKey(Common::KEYCODE_RIGHT, pressed);
		break;
	case kKeyDelete:
		setMatrixKey(Common::KEYCODE_BACKSPACE, pressed);
		break;
	case kKeyReturn:
		setMatrixKey(Common::KEYCODE_RETURN, pressed);
		break;
	case kKeyRestart:
		setMatrixKey(Common::KeyState(Common::KEYCODE_BACKQUOTE, 0, Common::KBD_SHIFT), pressed);
		break;
	}
}

void InputState::setMatrixKey(const Common::KeyState &key, bool down) {
	int index;
	if (key.keycode == Common::KEYCODE_LSHIFT)
		index = kLeftShift;
	else if (key.keycode == Common::KEYCODE_RSHIFT)
		index = kRightShift;
	else
		index = matrixPosition(key.keycode);
	if (index < 0)
		return;
	const uint64 mask = uint64(1) << index;
	if (down)
		_matrix |= mask;
	else
		_matrix &= ~mask;
	const uint64 shifts = (uint64(1) << kLeftShift) | (uint64(1) << kRightShift);
	const bool shifted = down && index != kLeftShift && index != kRightShift &&
						 ((key.flags & Common::KBD_SHIFT) || key.keycode == Common::KEYCODE_LEFT || key.keycode == Common::KEYCODE_UP);
	const uint64 pins = shifted && !(_matrix & shifts) ? _matrix | (uint64(1) << kLeftShift) : _matrix;
	if (pins != (_keyChanges.empty() ? _sampledMatrix : _keyChanges.back()))
		_keyChanges.push_back(pins);
}

static byte countMatrixPins(byte pins, byte &lastBit) {
	byte extra = 0xff;
	for (int bit = 7; bit >= 0; --bit) {
		if (!(pins & (1 << bit))) {
			++extra;
			lastBit = bit;
		}
	}
	return extra;
}

void InputState::scanKeyboard(byte *workRam, ResidentImage &resident, bool enabled) {
	if (!enabled) {
		if (!_keyChanges.empty())
			_sampledMatrix = _keyChanges.back();
		_keyChanges.clear();
		return;
	}
	if (!_keyChanges.empty()) {
		_sampledMatrix = _keyChanges.front();
		_keyChanges.remove_at(0);
	}
	byte *scan = resident.program.data() + kShiftOffset - kResidentBase;
	byte rows = byte(portPins);
	byte cols = 0xff;
	for (uint row = 0; row < 8; ++row) {
		const byte keys = _sampledMatrix >> (row * 8);
		cols &= ~keys;
		if (keys)
			rows &= ~(1 << row);
	}
	portDirectionB = 0xff;
	portDirectionA = 0;
	portB = 0;
	scan[0] = 0;
	if (cols == kNoKeysPressed) {
		scan[kHeldKey - kShiftOffset] = kKeyIgnored;
		return;
	}
	portDirectionA = 0xff;
	portDirectionB = 0;
	portA = 0;
	scan[kColumnPins - kShiftOffset] = cols;
	scan[kRowPins - kShiftOffset] = rows;
	byte &last = scan[kLastBit - kShiftOffset];
	for (;;) {
		const byte extraRows = countMatrixPins(rows, last);
		scan[kExtraRows - kShiftOffset] = extraRows;
		scan[kRowBit - kShiftOffset] = last;
		const byte extraCols = countMatrixPins(cols, last);
		scan[kExtraCols - kShiftOffset] = extraCols;
		if (!(extraCols | extraRows))
			break;
		byte rowMask = 0x10;
		byte colMask = 0x40;
		if ((rows & rowMask) || (cols & colMask)) {
			rowMask = 0x80;
			colMask = 0x02;
			if ((rows & rowMask) || (cols & colMask))
				return;
		}
		scan[0] = 64;
		if (extraRows)
			rows |= rowMask;
		if (extraCols)
			cols |= colMask;
		scan[kRowPins - kShiftOffset] = rows;
		scan[kColumnPins - kShiftOffset] = cols;
	}
	const byte key = (scan[kRowBit - kShiftOffset] << 3) + last;
	if (key == scan[kHeldKey - kShiftOffset])
		return;
	scan[kHeldKey - kShiftOffset] = key;
	workRam[kCpuPort] = kTableBank;
	const byte code = resident.bank[kKeyTableOffset + key + scan[0]];
	if (code != kKeyIgnored) {
		enqueueKey(workRam, code);
		workRam[kCpuPort] = kGameBank;
	}
}

int keyMatrixIndex(const Common::KeyState &key) {
	const int position = matrixPosition(key.keycode);
	if (position < 0)
		return -1;
	const bool shift = (key.flags & Common::KBD_SHIFT) || key.keycode == Common::KEYCODE_LEFT ||
					   key.keycode == Common::KEYCODE_UP;
	return position + (shift ? kShiftedKey : 0);
}

byte KeyTable::translate(const Common::KeyState &key) const {
	const int index = keyMatrixIndex(key);
	return index < 0 ? (byte)kKeyIgnored : _codes[index];
}

} // namespace Labyrinth
