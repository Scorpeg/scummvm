#include "labyrinth/shared/game/word_wheels.h"

namespace Labyrinth {
namespace Scripts {

namespace {

enum {
	kForwardKey = 0xf8,
	kBackKey = 0xf2,
	kShortcutStart = 0x80,
	kReverseStart = 0x85,
	kShortcutEnd = 0x8a
};

}

bool WordWheels::seek(Focus side, int start, int delta, byte &index) const {
	const uint mask = side == kLeft ? kLeftMask : kRightMask;
	const int count = _scene.wordCount[side == kLeft];
	for (int n = 0; n < count; ++n) {
		if (start < 0)
			start = count - 1;
		else if (start >= count)
			start = 0;

		if (_state.scene == kSceneCount || (_state.w[mask + start / 8] & (1 << (start % 8)))) {
			index = start;
			return true;
		}
		start += delta;
	}
	return false;
}

bool WordWheels::reset() {
	_focus = kNone;
	_saved = kLeft;
	for (uint i = 0; i < 2; ++i) {
		const Focus side = i ? kRight : kLeft;
		byte *row = _rows[i];
		row[0] = 0;
		if (!seek(side, 1, 1, row[1]) || !seek(side, row[1] + 1, 1, row[2]))
			return false;
	}
	return true;
}

bool WordWheels::scroll(int delta) {
	byte *row = _rows[_focus - 1];
	uint first = delta > 0 ? 0 : 2;
	uint last = 2 - first;
	byte next;
	if (!seek(_focus, row[last] + delta, delta, next))
		return false;
	row[first] = row[1];
	row[1] = row[last];
	row[last] = next;
	return true;
}

WordWheels::Result WordWheels::input(byte key) {
	if (_focus == kNone)
		return kBrowsing;
	switch (key) {
	case 13:
	case 32:
	case 5:
		_saved = _focus;
		_focus = kNone;
		return key == 5 ? kCancelled : kConfirmed;
	case 2:
	case kForwardKey:
		return scroll(1) ? kBrowsing : kEmpty;
	case 8:
	case kBackKey:
		return scroll(-1) ? kBrowsing : kEmpty;
	case 4:
		_focus = kLeft;
		break;
	case 6:
		_focus = kRight;
		break;
	default:
		if (key >= kShortcutStart && key < kShortcutEnd) {
			bool reverse = key >= kReverseStart;
			_focus = ((reverse ? ~key : key) & 1) ? kRight : kLeft;
			return scroll(reverse ? -1 : 1) ? kBrowsing : kEmpty;
		}
	}
	return kBrowsing;
}

}
}
