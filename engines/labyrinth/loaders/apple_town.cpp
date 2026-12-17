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

#include "labyrinth/loaders/apple2.h"
#include "labyrinth/town/text.h"
#include "labyrinth/town/town_data.h"

namespace Labyrinth {

namespace {

using namespace TownData;

enum {
	kTextBase = 0x2000,
	kSpeeches = 0x0c,
	kStoryStart = 0x16,
	kStoryEnd = 0x780,
	kStoryTarget = 0x7910,
	kMenuState = 0x7a7,
	kBonuses = 0x98e,
	kColors = 0xbe9,
	kTheaterFlags = 0x1220,
	kTownFlags = 0x1425,
	kQuestions = 0x142d,
	kTables = 0x218e,
	kWheels = 0x22ad,
	kWheelEnd = 0x2450,
	kCommands = 0x2605,
	kWordOffsets = 0x4134,
	kWordStart = 0x4145,
	kWordEnd = 0x4174,
	kShortWord = 0x80,
	kSpaceAfter = 0x10,
	kLetterSpace = 0xa0,
	kWordMask = 15,
	kDictionaryBase = 0xd200,
	kDictionarySize = 1238,
	kTokenCount = 256,
	kColorCount = 9,
	kExitCount = 14
};

const uint16 kHandlers[] = {
	kGoNorth, kGoSouth, kGoEast, kGoWest, kGoHome, kGoOutside, kGoTheater, kGoDinner,
	kGoTv, kGoStore, kGoOwl, kGoBeggar, kGoDinner, kLook, kTake, kGive, kDropCup,
	kDropDollar, kDropNickel, kDropPopcorn, kDropOther, kComplain, kEatDinner, kEatDinner, kEatOther
};

bool expandRecords(const AppleStartup &data, uint first, uint end, uint target, uint limit, Bytes &out, Common::Array<uint16> &addresses) {
	const Bytes &lb = data.resident;
	for (uint pos = first; pos < end;) {
		addresses[pos] = target;
		byte code;
		do {
			if (pos >= end || target >= limit)
				return false;
			code = data.text[pos++];
			if (code >= kWord && code <= kSpacedTitle) {
				if (pos >= end || target + 1 >= limit)
					return false;
				out[fileOffset(target++)] = code;
				out[fileOffset(target++)] = data.text[pos++];
			} else if (code < kShortWord || code == kTextLineEnd) {
				out[fileOffset(target++)] = code;
			} else {
				if (code < kLetterSpace) {
					const uint word = kWordOffsets + (code & kWordMask);
					const uint stop = kWordStart + lb[word + 1];
					if (stop > kWordEnd || lb[word] >= lb[word + 1])
						return false;
					for (uint i = kWordStart + lb[word]; i < stop; ++i) {
						if (target >= limit)
							return false;
						out[fileOffset(target++)] = lb[i];
					}
					if (!(code & kSpaceAfter))
						continue;
				} else {
					out[fileOffset(target++)] = code & ~kShortWord;
				}
				if (target >= limit)
					return false;
				out[fileOffset(target++)] = ' ';
			}
		} while (code);
	}
	return target == limit;
}

} // namespace

bool AppleStartup::prepareTown(ResidentImage &image, Bytes &out) const {
	using namespace TownData;
	if (text.size() < kCommands + 2 * ARRAYSIZE(kHandlers) || resident.size() < kWordEnd ||
		dictionary.size() != kDictionarySize)
		return false;

	image.hasWallOfHands = false;
	image.bank.resize(kRelocatedSize);
	memcpy(image.bank.data() + kWordHighOffset, dictionary.data(), dictionary.size());
	for (uint i = 0; i < kTokenCount; ++i) {
		const uint addr = dictionary[i] * kTokenCount + dictionary[kTokenCount + i];
		if (addr < kDictionaryBase || addr >= kDictionaryBase + dictionary.size())
			return false;
		const uint translated = addr - kDictionaryBase + kRelocatedBase + kWordHighOffset;
		image.bank[kWordHighOffset + i] = translated >> 8;
		image.bank[kWordLowOffset + i] = byte(translated);
	}

	out.clear();
	out.resize(fileOffset(kIntroWheel) + kWheelEnd - kWheels);
	Common::Array<uint16> addresses;
	addresses.resize(kTables);
	if (!expandRecords(*this, kStoryStart, kStoryEnd, kStoryTarget, kCommandEcho, out, addresses) ||
		!expandRecords(*this, kQuestions, kTables, kAskName, kNorthExits.highBytes, out, addresses))
		return false;

	auto copy = [&](uint target, uint source, uint count) {
		memcpy(out.data() + fileOffset(target), text.data() + source, count);
	};
	copy(kCommandEcho, kStoryEnd, kMenuState - kStoryEnd);
	copy(kTownLocation, kMenuState, 4);
	copy(kSpeechBonuses, kBonuses, 5);
	copy(kColorTokens, kColors, kColorCount);
	copy(kPopcornReady, kTheaterFlags, 2);
	copy(kCommercialIndex, kTownFlags, kQuestions - kTownFlags);
	copy(kNorthExits.highBytes, kTables, kWheelEnd - kTables);
	copy(kCommandWords, kCommands, 2 * ARRAYSIZE(kHandlers));

	for (uint i = 0; i < ARRAYSIZE(kHandlers); ++i)
		kCommandTargets.write(out, i * 2, kHandlers[i]);
	out[fileOffset(kCommandWords) + 2 * ARRAYSIZE(kHandlers)] = kTextLineEnd;

	auto relocate = [&](const PointerTable &table, uint count) {
		for (uint i = 0; i < count; ++i) {
			const uint ptr = table.read(out, i);
			if (ptr < kTokenCount)
				continue;
			if (ptr < kTextBase || ptr - kTextBase >= addresses.size() || !addresses[ptr - kTextBase])
				return false;
			table.write(out, i, addresses[ptr - kTextBase]);
		}
		return true;
	};
	copy(kTheaterSpeeches.lowBytes, kSpeeches, kStoryStart - kSpeeches);
	for (const PointerTable &table : {kNorthExits, kSouthExits, kEastExits, kWestExits, kHomeExits, kPlaceText, kPlaceDetails})
		if (!relocate(table, kExitCount))
			return false;
	return relocate(kPickupText, kLastTownItem + 1) && relocate(kBeggarHints, 4) &&
		   relocate(kMoviePosters, 8) && relocate(kTheaterSpeeches, 5);
}

} // namespace Labyrinth
