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

#include "labyrinth/msx/graphics/pages.h"

#include "labyrinth/msx/game/clock.h"

namespace Labyrinth {

namespace MSX2 {

enum {
	kFadePasses = 21,
	kFadeDelay = 2,
	kRedStep = 16,
	kLocalPalette = 0xbd9,
	kGrayIndex = 14,
	kGrayLevel = 5,
	kTextIndex = 15,
	kWhiteLevel = 7
};

void Pages::setFinalColor(bool bright) {
	_palette[4] = bright ? 0x11 : 0x33;
	_palette[5] = bright ? 7 : 5;
}

void Pages::applyOdor() {
	_palette[kGrayIndex * 2] = 0x41;
	_palette[kGrayIndex * 2 + 1] = 4;
}

void Pages::restoreGray(bool &odor) {
	_palette[kGrayIndex * 2] = kGrayLevel * 17;
	_palette[kGrayIndex * 2 + 1] = kGrayLevel;
	odor = false;
}

void Pages::loadPalette(Bytes fixed) {
	rewindColors();
	for (uint i = 0; i < kPaletteSize; ++i)
		sendColor(fixed[kLocalPalette + i]);
}

void Pages::setTextInk(bool visible) {
	_palette[kTextIndex * 2] = visible ? kWhiteLevel * 17 : 0;
	_palette[kTextIndex * 2 + 1] = visible ? kWhiteLevel : 0;
}

void Pages::blankPalette() {
	for (uint i = 0; i <= kPaletteSize; ++i)
		sendColor(0);
}

bool Pages::dimEntry(uint index) {
	byte &pair = _palette[index * 2];
	byte &green = _palette[index * 2 + 1];
	const byte red = pair >> 4;
	const byte blue = pair & 15;
	if (!pair && !green)
		return false;
	if (red >= blue && red >= green)
		pair -= kRedStep;
	else if (blue >= green)
		--pair;
	else
		--green;
	return true;
}

bool Pages::raiseEntry(uint index, Bytes target) {
	byte &pair = _palette[index * 2];
	byte &green = _palette[index * 2 + 1];
	const byte goal = target[index * 2];
	if ((pair & 15) < (goal & 15))
		++pair;
	else if (green < (target[index * 2 + 1] & 15))
		++green;
	else if ((pair >> 4) < (goal >> 4))
		pair += kRedStep;
	else
		return false;
	return true;
}

void Pages::fade(Polling &events, Bytes target) {
	for (uint pass = 0; pass < kFadePasses; ++pass) {
		for (uint index = 0; index < kPaletteSize / 2; ++index) {
			if (!target.size() ? dimEntry(index) : raiseEntry(index, target))
				events.delayMiddle(kFadeDelay);
		}
	}
}

} // namespace MSX2

} // namespace Labyrinth
