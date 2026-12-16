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

#include "labyrinth/state.h"

#include "common/endian.h"
#include "common/stream.h"

#include "labyrinth/text.h"
#include "labyrinth/town_data.h"

namespace Labyrinth {

namespace {

enum {
	kTileChangeCount = 84,
	kTileSlotMask = 127
};

enum SaveFormat {
	kSaveMagic = MKTAG('L',
					   'A',
					   'B',
					   'Y'),
	kSaveVersion = 1,
	kChecksumSeed = 0x55,
	kChecksumStride = (kChecksumLow - kStateBase) / 2
};

static const uint16 kSeedMultiplier = 37;

static const uint16 kSeedIncrement = 17;

static const byte kStartingOpenDoors = 3;

static const byte kStartingBogCount = 40;

static const byte kStartingPreset = 5;

static const byte kInactiveState = 0xff;

static const StateField kInactiveFields[] = {
	kCupStatus, kKnockerRingStatus, kActorUpdateGate, kGameOutcome,
	kFireyExchangeStage, kHoggleGiftStatus, kFirstKnockerMuffled, kOtherKnockerMuffled};

} // namespace

byte stepRandom(uint16 &seed) {
	seed = uint16(seed * kSeedMultiplier + kSeedIncrement);
	return (byte)(seed >> 8);
}

GameState::GameState() : _page{} {}

byte GameState::get(StateField field) const {
	return _page[field - kStateBase];
}

void GameState::set(StateField field, byte value) {
	_page[field - kStateBase] = value;
}

byte GameState::nameByte(byte index) const {
	const uint offset = kPlayerName - kStateBase + index;
	return offset < sizeof(_page) ? _page[offset] : 0;
}

Common::String GameState::avatarName() const {
	const char *member = reinterpret_cast<const char *>(_page + (kAvatarMemberName - kStateBase));
	return Common::String(member, kMemberNameSize);
}

void GameState::setItemCount(byte item, byte count) {
	assert(item <= TownData::kLastTownItem);
	_page[kItemCounts - kStateBase + item] = count;
}

void GameState::rememberSceneTile(byte cell, byte tile) {
	const byte scene = get(kCurrentScene);
	byte *scenes = _page + (kChangedScenes - kStateBase);
	byte *cells = _page + (kChangedCells - kStateBase);
	byte *tiles = _page + (kChangedTiles - kStateBase);
	for (byte i = 0; i < kTileChangeCount; ++i) {
		if (scenes[i] && scenes[i] == scene && cells[i] == cell) {
			tiles[i] = tile;
			return;
		}
	}
	byte slot = 0;
	while (slot < kTileChangeCount && scenes[slot])
		++slot;
	if (slot == kTileChangeCount) {
		do {
			slot = stepSeed() & kTileSlotMask;
		} while (slot >= kTileChangeCount || scenes[slot] == scene);
	}
	scenes[slot] = scene;
	cells[slot] = cell;
	tiles[slot] = tile;
}

void GameState::restoreSceneTiles(Bytes &map) {
	byte *scenes = _page + (kChangedScenes - kStateBase);
	byte *cells = _page + (kChangedCells - kStateBase);
	byte *tiles = _page + (kChangedTiles - kStateBase);
	for (byte i = 0; i < kTileChangeCount; ++i) {
		if (scenes[i] != get(kCurrentScene))
			continue;
		if (map[cells[i]] == tiles[i]) {
			scenes[i] = cells[i] = tiles[i] = 0;
			set(kSaveChangeFlag, 1);
		} else {
			map[cells[i]] = tiles[i];
		}
	}
}

void GameState::requestScene(byte entry, byte scene) {
	set(kEntryMode, entry);
	set(kRequestedScene, scene);
}

void GameState::initialize() {
	const uint16 seed = readSeed();
	memset(_page, 0, sizeof(_page));
	set(kEntryMode, 1);
	set(kSaveChangeFlag, 1);
	set(kGuardPassCount, 1);
	writeSeed(seed);
	set(kGameVariant, stepSeed());
	set(kOpenDoorCount, kStartingOpenDoors);
	set(kBogCounter, kStartingBogCount);
	set(kNewGamePreset, kStartingPreset);

	for (StateField field : kInactiveFields)
		set(field, kInactiveState);
}

uint16 GameState::readSeed() const {
	return READ_LE_UINT16(_page + (kRandomSeedLow - kStateBase));
}

void GameState::writeSeed(uint16 seed) {
	WRITE_LE_UINT16(_page + (kRandomSeedLow - kStateBase), seed);
}

Common::String GameState::slotName() const {
	Common::String name;
	for (byte i = 0; i < kSlotNameLimit && nameByte(i); ++i)
		name += char(nameByte(i));
	return name;
}

uint16 GameState::checksum() const {
	byte low = kChecksumSeed;
	byte high = kChecksumSeed;
	uint carry = 0;
	for (int i = kChecksumStride - 1; i >= 0; --i) {
		for (uint offset : {uint(i), uint(i + kChecksumStride)}) {
			const uint sum = low + _page[offset] + carry;
			low = byte(sum);
			carry = sum >> 8;
			high += carry;
		}
	}
	return high << 8 | low;
}

void GameState::sealScene(bool keepPosition) {
	set(kRestorePosition, keepPosition ? 0xff : 0);
	set(kSaveChangeFlag, 0);
	WRITE_LE_UINT16(_page + (kChecksumLow - kStateBase), checksum());
}

void GameState::restorePage() {
	if (READ_LE_UINT16(_page + (kChecksumLow - kStateBase)) != checksum())
		initialize();
	if (get(kRequestedScene) & 0x80)
		set(kRequestedScene, get(kCurrentScene));
	set(kCurrentScene, 0);
	if (get(kEntryMode) == kNoEntryTile) {
		byte entry = byte(get(kPlayerXHigh) << 2) | (get(kPlayerXLow) >> 6);
		set(kEntryMode, entry ? entry : 1);
	}
	const byte first = get(kAvatarMemberName);
	if (first != 'A') {
		memcpy(_page + (kAvatarMemberName - kStateBase), "AV", kMemberNameSize);
		set(kSaveChangeFlag, 1);
	}
	uint sum = 0;
	uint carry = 'A' >= first;
	for (int i = kPlayerSex - kPlayerName - 1; i >= 0; --i) {
		sum = byte(sum) + nameByte(i) + carry;
		carry = sum >> 8;
	}
	set(kNameSum, byte(sum));
}

bool GameState::readSave(Common::SeekableReadStream &stream) {
	if (stream.readUint32BE() != kSaveMagic || stream.readByte() != kSaveVersion)
		return false;
	byte page[kStateSize];
	if (stream.read(page, sizeof(page)) != sizeof(page) || stream.err())
		return false;
	memcpy(_page, page, sizeof(page));
	return true;
}

bool GameState::writeSave(Common::WriteStream &stream) const {
	stream.writeUint32BE(kSaveMagic);
	stream.writeByte(kSaveVersion);
	return stream.write(_page, sizeof(_page)) == sizeof(_page) && !stream.err();
}

bool GameState::seedWrapped() const {
	return readSeed() < kSeedIncrement;
}

byte GameState::stepSeed() {
	uint16 seed = readSeed();
	const byte result = stepRandom(seed);
	writeSeed(seed);
	return result;
}

void GameState::setName(const TextEntry &input) {
	byte *name = _page + (kPlayerName - kStateBase);
	memset(name, 0, kPlayerNameSize);
	for (uint pos = 0; pos < input.size() && pos < kPlayerNameSize; ++pos)
		name[pos] = input.at(pos);
}

bool parseAvatarSex(byte initial, AvatarSex &sex) {
	switch (initial) {
	case 'M':
	case 'B':
		sex = kMaleAvatar;
		return true;
	case 'W':
	case 'G':
	case 'F':
		sex = kFemaleAvatar;
		return true;
	default:
		return false;
	}
}

void GameState::setSex(AvatarSex sex) {
	const char *member = sex == kFemaleAvatar ? "AF" : "AV";
	set(kPlayerSex, sex);
	memcpy(_page + (kAvatarMemberName - kStateBase), member, kMemberNameSize);
}

bool copyWheelTemplate(const Bytes &source, uint offset, Bytes &wheel) {
	if (offset >= source.size())
		return false;
	byte count = 0;
	while (count < source.size() - offset && source[offset + count] != kWheelTerminator) {
		if (!++count)
			return false;
	}
	if (count == source.size() - offset)
		return false;
	if (wheel.size() < count)
		wheel.resize(count);
	for (uint i = 0; i < count; ++i)
		wheel[i] = source[offset + i];
	return true;
}

bool loadIntroWheel(const Bytes &textPrg, Bytes &wheel) {
	return copyWheelTemplate(textPrg, TownData::fileOffset(TownData::kIntroWheel), wheel);
}

} // namespace Labyrinth
