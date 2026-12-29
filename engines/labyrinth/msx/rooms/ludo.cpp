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

#include "labyrinth/msx/rooms/ludo.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kLudoY = 96,
	kLudoHeight = 48,
	kLudoWidth = 32,
	kCallY = 104,
	kCallHeight = 40,
	kWalkSource = 72,
	kCallSource = 80,
	kBackdropY = 120,
	kEraseWidth = 40,
	kCallStart = 128,
	kCallEnd = 168,
	kFirstCallPose = 192,
	kNextCallPose = 160,
	kCallLimit = 21,
	kStride = 4
};

} // namespace

void Ludo::saveBackdrop() {
	_services.pages.copyArea({0, kPatternPage, 0, kLudoY, 0, kBackdropY, 255, kLudoHeight, kTransparentCopy});
}

void Ludo::restore(byte x) {
	for (byte page = 0; page < 2; ++page)
		_services.pages.copyArea({kPatternPage, page, x, kBackdropY, x, kLudoY, kEraseWidth, kLudoHeight, kTransparentCopy});
}

void Ludo::drawLudo(byte pose, bool calling) {
	const byte sy = calling ? kCallSource : kWalkSource;
	const byte y = calling ? kCallY : kLudoY;
	const byte height = calling ? kCallHeight : kLudoHeight;
	for (byte page = 0; page < 2; ++page)
		_services.pages.copyArea({kPatternPage, page, pose, sy, _x, y, kLudoWidth, height, kTransparentCopy});
}

void Ludo::chooseStep() {
	const byte player = _services.motion.x;
	if (_x < player)
		_direction = byte(_x + kLudoWidth) < player ? kWalkRight : kStand;
	else
		_direction = _x >= kLudoWidth / 2 && _x - kLudoWidth / 2 >= player ? kWalkLeft : kStand;
}

void Ludo::drawStep(bool odd) {
	if (_mode == kMakeSpace || _direction == kWalkLeft) {
		_x -= kStride;
		drawLudo(odd ? 96 : 128, false);
	} else if (_direction == kWalkRight) {
		_x += kStride;
		drawLudo(odd ? 32 : 0, false);
	} else {
		drawLudo(kStandPose, false);
	}
}

bool Ludo::advanceCall(bool stopWalking) {
	if (!_call)
		return false;
	if (_call == 1) {
		if (_x >= kCallStart && _x < kCallEnd) {
			_mode = kMakeSpace;
			return false;
		}
		_mode = kSummon;
		if (stopWalking)
			_direction = kStand;
		restore(_x);
		_services.music._psg.playEffect(kRockCall);
	}
	const byte tick = _call++;
	if ((tick & 3) == 1) {
		restore(_x);
		drawLudo(tick & 4 ? kNextCallPose : kFirstCallPose, true);
	}
	if (_call < kCallLimit)
		return false;
	_call = 0;
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
