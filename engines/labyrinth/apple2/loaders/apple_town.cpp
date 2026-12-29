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

#include "common/endian.h"

#include "labyrinth/apple2/loaders/apple2.h"
#include "labyrinth/shared/town/text.h"
#include "labyrinth/shared/town/town_data.h"

namespace Labyrinth {

namespace {

using namespace TownData;

enum {
	kAppleRowUp = 0xdb,
	kAppleBracket = 0xdf,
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

bool expandRecord(const Bytes &lb, const Bytes &source, uint &pos, uint end, Bytes &out, uint limit, bool speech) {
	while (pos < end && out.size() < limit) {
		const byte code = source[pos++];
		if (!code) {
			out.push_back(0);
			return true;
		}
		if (code >= kWord && code <= kSpacedTitle) {
			if (pos == end || out.size() + 1 >= limit)
				return false;
			out.push_back(code);
			out.push_back(source[pos++]);
		} else if (speech && code >= kAppleRowUp && code <= kAppleBracket) {
			out.push_back(kTextRowUp + code - kAppleRowUp);
		} else if (code < kShortWord || code == kTextLineEnd) {
			out.push_back(code);
		} else {
			if (code < kLetterSpace) {
				const uint word = kWordOffsets + (code & kWordMask);
				const uint stop = kWordStart + lb[word + 1];
				if (stop > kWordEnd || lb[word] >= lb[word + 1])
					return false;
				for (uint i = kWordStart + lb[word]; i < stop; ++i) {
					if (out.size() >= limit)
						return false;
					out.push_back(lb[i]);
				}
				if (!(code & kSpaceAfter))
					continue;
			} else {
				out.push_back(code & ~kShortWord);
			}
			if (out.size() >= limit)
				return false;
			out.push_back(' ');
		}
	}
	return false;
}

bool expandRecords(const AppleStartup &data, uint first, uint end, uint target, uint limit, Bytes &out, Common::Array<uint16> &addresses) {
	Bytes records;
	for (uint pos = first; pos < end;) {
		addresses[pos] = target + records.size();
		if (!expandRecord(data.resident, data.text, pos, end, records, limit - target, false))
			return false;
	}
	if (records.size() != limit - target)
		return false;
	memcpy(out.data() + fileOffset(target), records.data(), records.size());
	return true;
}

} // namespace

bool AppleLoader::expandSpeech(const Bytes &lb, const Bytes &source, uint &pos, uint end, Bytes &out, uint limit) {
	return lb.size() >= kWordEnd && expandRecord(lb, source, pos, end, out, limit, true);
}

bool AppleLoader::loadOverlay(const char *name, Bytes &program, RoomTextMap *aliases) const {
	enum {
		kAppleRoomBase = 0xab00,
		kRise = 0x2fd,
		kFace = 0x3b8,
		kPointers = 0x3d9,
		kCounters = 0x3e7,
		kLines = 7,
		kSharedRise = 0x307,
		kSharedFace = 0x3b3,
		kSharedPointers = 0x3d4,
		kSharedCounters = 0x3e2,
		kFirstSpeech = 0x3f5,
		kSpeechEnd = 0x700
	};
	Bytes lb;
	Bytes source;
	if (strcmp(name, "U1"))
		return loadRoomProgram(name, program, aliases);
	if (aliases)
		aliases->clear();
	if (!readMember(name, source) || source.size() < kCounters + kLines + 1 ||
		!readMember("LB", lb) || lb.size() < kWordEnd)
		return false;
	Bytes out(kPrgHeaderSize + kFirstSpeech, 0);
	WRITE_LE_UINT16(out.data(), kRoomLoadBase);
	byte *body = out.data() + kPrgHeaderSize;
	memcpy(body + kSharedRise, source.data() + kRise, 2);
	memcpy(body + kSharedFace, source.data() + kFace, kPointers - kFace);
	memcpy(body + kSharedCounters, source.data() + kCounters, kLines + 1);
	for (uint line = 0; line < kLines; ++line) {
		const uint pointer = source[kPointers + line] | (source[kPointers + kLines + line] << 8);
		if (pointer < kAppleRoomBase || pointer - kAppleRoomBase + 2 >= source.size())
			return false;
		uint pos = pointer - kAppleRoomBase;
		const uint address = kRoomLoadBase + out.size() - kPrgHeaderSize;
		out[kPrgHeaderSize + kSharedPointers + line] = byte(address);
		out[kPrgHeaderSize + kSharedPointers + kLines + line] = address >> 8;
		out.push_back(source[pos++]);
		out.push_back(source[pos++]);
		if (!expandRecord(lb, source, pos, source.size(), out, kPrgHeaderSize + kSpeechEnd, true))
			return false;
	}
	out.resize(kPrgHeaderSize + kSpeechEnd);
	program.swap(out);
	return true;
}

bool AppleStartup::prepareTown(ResidentImage &image, Bytes &out) const {
	using namespace TownData;
	if (text.size() < kCommands + 2 * ARRAYSIZE(kHandlers) || resident.size() < kWordEnd ||
		dictionary.size() != kDictionarySize)
		return false;

	image.appleRules = true;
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
