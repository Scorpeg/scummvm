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

#include "labyrinth/shared/game/state.h"

#include "labyrinth/shared/town/text.h"
#include "labyrinth/shared/town/town_data.h"

namespace Labyrinth {

namespace {

enum {
	kTileSlotMask = 127
};

static const uint16 kSeedMultiplier = 37;

static const uint16 kSeedIncrement = 17;

static const byte kStartingOpenDoors = 3;

static const byte kStartingBogCount = 40;

static const byte kStartingPreset = 5;

static const byte kInactiveState = 0xff;

} // namespace

byte stepRandom(uint16 &seed) {
	seed = uint16(seed * kSeedMultiplier + kSeedIncrement);
	return (byte)(seed >> 8);
}

byte GameState::nameByte(byte index) const {
	return index < kNameCapacity ? playerName[index] : 0;
}

Common::String GameState::avatarName() const {
	return Common::String(reinterpret_cast<const char *>(avatarMember), kMemberNameSize);
}

void GameState::setItemCount(byte item, byte count) {
	assert(item <= kItemCount);
	itemCounts[item] = count;
}

void GameState::rememberSceneTile(byte cell, byte tile) {
	for (TileChange &change : _changes) {
		if (change.scene && change.scene == currentScene && change.cell == cell) {
			change.tile = tile;
			return;
		}
	}
	byte slot = 0;
	while (slot < kTileChangeCount && _changes[slot].scene)
		++slot;
	if (slot == kTileChangeCount) {
		do {
			slot = stepSeed() & kTileSlotMask;
		} while (slot >= kTileChangeCount || _changes[slot].scene == currentScene);
	}
	_changes[slot].scene = currentScene;
	_changes[slot].cell = cell;
	_changes[slot].tile = tile;
}

void GameState::restoreSceneTiles(Bytes &map) {
	for (TileChange &change : _changes) {
		if (change.scene != currentScene)
			continue;
		if (map[change.cell] == change.tile) {
			change = TileChange();
			saveChangeFlag = 1;
		} else {
			map[change.cell] = change.tile;
		}
	}
}

void GameState::requestScene(byte entry, byte scene) {
	entryMode = entry;
	requestedScene = scene;
}

void GameState::initialize() {
	const uint16 seed = randomSeed;
	*this = GameState();
	randomSeed = seed;
	entryMode = 1;
	saveChangeFlag = 1;
	guardPassCount = 1;
	gameVariant = stepSeed();
	openDoorCount = kStartingOpenDoors;
	bogCounter = kStartingBogCount;
	newGamePreset = kStartingPreset;
	cupStatus = knockerRingStatus = actorUpdateGate = gameOutcome = kInactiveState;
	fireyExchangeStage = hoggleGiftStatus = firstKnockerMuffled = otherKnockerMuffled = kInactiveState;
}

Common::String GameState::slotName() const {
	Common::String name;
	for (byte i = 0; i < kSlotNameLimit && nameByte(i); ++i)
		name += char(nameByte(i));
	return name;
}

bool GameState::seedWrapped() const {
	return randomSeed < kSeedIncrement;
}

byte GameState::stepSeed() {
	return stepRandom(randomSeed);
}

void GameState::setName(const TextEntry &input) {
	memset(playerName, 0, kPlayerNameSize);
	for (uint pos = 0; pos < input.size() && pos < kPlayerNameSize; ++pos)
		playerName[pos] = input.at(pos);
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
	playerSex = sex;
	memcpy(avatarMember, member, kMemberNameSize);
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
