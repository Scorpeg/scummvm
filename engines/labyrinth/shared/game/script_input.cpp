#include "labyrinth/shared/game/script_input.h"

namespace Labyrinth {
namespace Scripts {

void ScriptInput::handle(const Common::Event &event) {
	if (event.type != Common::EVENT_CUSTOM_ENGINE_ACTION_START && event.type != Common::EVENT_CUSTOM_ENGINE_ACTION_END)
		return;
	const uint code = event.customType;
	if (code >= ARRAYSIZE(_held))
		return;
	_held[code] = event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START;
	if (_held[code] && latches(code))
		_command = code;
}

bool ScriptInput::latches(byte code) {
	return code == kStop || code == kSpace || code == kReturn || (code >= kFirstShortcut && code <= kLastShortcut);
}

byte ScriptInput::motionKey(bool sharp) {
	const byte pending = _command;
	clearLatch();
	return !sharp && pending ? pending : sample(sharp);
}

bool ScriptInput::skipTitle(bool sharp) const {
	if (_held[kReturn] || _held[kSpace])
		return true;
	if (sharp)
		return false;
	for (uint key = kFirstShortcut; key <= kLastShortcut; ++key)
		if (_held[key])
			return true;
	return _held[8] || _held[9] || _held[kPause] || _held[kStop] || _held[kSkipTitle];
}

bool ScriptInput::waitIntro(bool sharp) {
	if (_release) {
		if (_held[kPause])
			return true;
		if (sharp)
			for (uint key = 1; key <= kLastShortcut; ++key)
				if ((key < kStickUp || key > kBack) && _held[key])
					return true;
		_release = 0;
		return !_resuming;
	}
	if (_held[kPause]) {
		_release = kPause;
		_resuming = true;
	}
	return true;
}

bool ScriptInput::beginPause() {
	_resuming = false;
	_release = kPause;
	return _held[kPause];
}

bool ScriptInput::waitPause(bool sharp) {
	if (_release) {
		if (_held[_release])
			return true;
		if (_resuming)
			return false;
		_release = 0;
	}
	if (!_held[kSpace] && !_held[kPause])
		return true;
	_resuming = true;
	_release = _held[kSpace] ? kSpace : kPause;
	return sharp;
}

byte ScriptInput::joystick(bool sharp) const {
	if (!sharp || _held[kFire] != _held[kBack]) {
		if (_held[kFire])
			return kReturn;
		if (_held[kBack])
			return 5;
	}
	static const byte direction[] = {0, 8, 2, 0, 4, 7, 1, 0, 6, 9, 3, 0, 0, 0, 0, 0};
	const uint mask = _held[kStickUp] | (_held[kStickDown] << 1) |
	                  (_held[kStickLeft] << 2) | (_held[kStickRight] << 3);
	return direction[mask];
}

byte ScriptInput::sample(bool sharp, bool finale) {
	static const byte keys[] = {
		kReturn, kSpace, kFire, kBack, kKeypadZero, 1, 2, 3, 4, 5, 6, 7, 8, 9,
		0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89,
		kCursorUp, kCursorRight, kCursorLeft, kCursorDown, kPageDown, kPageUp
	};
	static const byte arrows[] = {8, 6, 4, 2};
	byte first = 0;
	bool occupied = false;
	for (byte key : keys) {
		if (finale && key == kPageUp)
			continue;
		if (!_held[key] || (sharp && (key >= kPageUp || key == kKeypadZero || key == kFire || key == kBack)))
			continue;
		if (key == kBack && _held[kFire])
			continue;
		byte code = key;
		if (key >= kCursorUp && key <= kCursorDown)
			code = arrows[key - kCursorUp];
		else if (key == kFire || key == kBack)
			code = key == kFire ? kReturn : 5;
		if (key == kKeypadZero)
			code = 0;
		if (!occupied) {
			first = code;
			occupied = true;
		} else {
			if (!sharp && code && _last == first)
				first = code;
			break;
		}
	}
	_translated = first != 0;
	_last = first;
	return first ? first : joystick(sharp);
}

}
}
