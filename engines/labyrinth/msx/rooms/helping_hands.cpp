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

#include "labyrinth/msx/rooms/passage.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kHandsStream = 0xfd8,
	kMargin = 10,
	kEmpty = 100,
	kTalkingHand = 0x107,
	kFirstMouth = 4,
	kSecondMouth = 7,
	kSpeechFrames = 8,
	kWallReply = 0xac12,
	kWallCall = 0xacfc,
	kPraiseStart = 0xad11,
	kPraiseMiddle = 0xad24,
	kPraiseEnd = 0xad53
};

enum Hand { kUpper, kLower, kMiddle };
const Hand kHands[][5] = {
	{kUpper, kMiddle, kLower, kMiddle, kUpper},
	{kLower, kUpper, kMiddle, kUpper, kLower},
	{kMiddle, kLower, kUpper, kLower, kMiddle}
};

const byte kInnerOrder[] = {2, 1, 0, 1, 2};
const byte kHandRows[][5] = {
	{0, 3, 6, 9, 12}, {1, 4, 7, 10, 13}, {0, 3, 7, 10, 13}, {1, 4, 7, 10, 13}
};

const byte kLegend[][2] = {
	{152, 56}, {56, 64}, {32, 72}, {176, 88}, {0, 96}, {88, 104}, {88, 112},
	{112, 128}, {40, 136}, {56, 152}, {0, 160}, {104, 168}, {24, 176}, {144, 184}
};

} // namespace

void PassageRoom::poseHands(Pose pose) {
	for (uint pair = 0; pair < ARRAYSIZE(kHandRows); ++pair) {
		const Hand *hands = kHands[pose];
		const byte side = pair < 2 ? 0 : 2;
		for (uint col = 0; col < 2; ++col) {
			byte *dest = _tiles + (12 + pair * 2 + col) * kRows;
			memset(dest, kEmpty, kRows);
			for (uint hand = 0; hand < 5; ++hand) {
				const Hand type = hands[pair == 2 ? kInnerOrder[hand] : hand];
				byte *tile = dest + kHandRows[pair][hand];
				const byte base = side + col;
				if (type == kUpper) {
					tile[0] = base;
					tile[1] = base + kColumns;
				} else if (type == kLower) {
					tile[1] = base + 3 * kColumns;
					tile[2] = base + 4 * kColumns;
				} else {
					tile[1] = base + 2 * kColumns;
				}
			}
			if (!pair && pose != kLowered)
				dest[14] = kEmpty;
		}
	}
}

bool PassageRoom::enterHands(Bytes assets) {
	_pose = kRaised;
	memset(_tiles, kMargin, sizeof(_tiles));
	poseHands(_pose);
	_room.pages.selectPages(0, kPatternPage);
	if (assets.size() <= kHandsStream || !_room.pages.unpackTiles(assets.subspan(kHandsStream), 0))
		return false;
	byte sourceY = 0;
	for (const auto &tile : kLegend)
		_room.pages.copyStripTile(tile[0], tile[1], sourceY);
	handleCommand();
	return true;
}

void PassageRoom::animateHands() {
	const Pose next = _pose == kCentered ? kRaised : Pose(_pose + 1);
	poseHands(next);
	draw();
	draw();
	_pose = next;
}

void PassageRoom::speakHands(uint16 message) {
	say(message);
	for (uint frame = 0; frame < kSpeechFrames; ++frame) {
		memset(_tiles + kTalkingHand, kEmpty, 3);
		putBlock(kTalkingHand + kRows, frame & 1 ? kSecondMouth : kFirstMouth, 3, 3);
		draw();
		draw();
	}
}

bool PassageRoom::handsCommand() {
	const byte *flags = _room.game.command.flags;
	if (!flags[kWall])
		return false;
	if (flags[kAsk]) {
		speakHands(kWallReply);
	} else if (flags[kCall]) {
		speakHands(kWallCall);
	} else if (flags[kClose] || flags[kInsult] || flags[kHit]) {
		_room.motion.descending = true;
		speakHands(kWallReply);
	} else if (flags[kPraise]) {
		_room.motion.ascending = true;
		speakHands(kPraiseStart);
		_room.input.waitOrSkip();
		speakHands(kPraiseMiddle);
		_room.input.waitOrSkip();
		speakHands(kPraiseEnd);
	} else {
		return false;
	}
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
