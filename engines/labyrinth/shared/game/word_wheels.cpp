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

#include "labyrinth/shared/game/word_wheels.h"

#include "labyrinth/metaengine.h"

namespace Labyrinth {

namespace Scripts {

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
	case ScriptKey::kReturn:
	case ScriptKey::kSpace:
	case ScriptKey::kCancel:
		_saved = _focus;
		_focus = kNone;
		return key == ScriptKey::kCancel ? kCancelled : kConfirmed;
	case ScriptKey::kDown:
	case ScriptKey::kPageDown:
		return scroll(1) ? kBrowsing : kEmpty;
	case ScriptKey::kUp:
	case ScriptKey::kPageUp:
		return scroll(-1) ? kBrowsing : kEmpty;
	case ScriptKey::kLeft:
		_focus = kLeft;
		break;
	case ScriptKey::kRight:
		_focus = kRight;
		break;
	default:
		if (key >= ScriptKey::kFirstShortcut && key <= ScriptKey::kLastShortcut) {
			bool reverse = key >= ScriptKey::kPrevVerb;
			_focus = ((reverse ? ~key : key) & 1) ? kRight : kLeft;
			return scroll(reverse ? -1 : 1) ? kBrowsing : kEmpty;
		}
	}
	return kBrowsing;
}

} // namespace Scripts

} // namespace Labyrinth
