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
#include "common/memstream.h"
#include "common/serializer.h"

#include "labyrinth/shared/game/state.h"

namespace Labyrinth {

namespace {

enum SaveFormat {
	kSaveMagic = MKTAG('L', 'A', 'B', 'Y'),
	kSaveVersion = 2,
	kPageSize = 512,
	kChecksumSeed = 0x55,
	kChecksumStride = (kPageSize - 4) / 2,
	kAppleSlotSize = 508,
	kAppleChecksum = kAppleSlotSize - 2
};

uint16 slotChecksum(const byte *page, uint stride) {
	byte low = kChecksumSeed;
	byte high = kChecksumSeed;
	uint carry = 0;
	for (int i = stride - 1; i >= 0; --i) {
		for (uint offset : {uint(i), uint(i + stride)}) {
			const uint sum = low + page[offset] + carry;
			low = byte(sum);
			carry = sum >> 8;
			high += carry;
		}
	}
	return high << 8 | low;
}

} // namespace

void SavedMovement::sync(Common::Serializer &s) {
	s.syncAsByte(fraction);
	s.syncAsByte(column);
	s.syncAsByte(node);
	s.syncAsByte(progress);
	s.syncAsByte(direction);
	s.syncAsByte(turn);
	s.syncAsByte(facing);
}

void GameState::syncSave(Common::Serializer &s) {
	for (TileChange &change : _changes)
		s.syncAsByte(change.scene);
	s.syncAsByte(_spareChange.scene);
	for (TileChange &change : _changes)
		s.syncAsByte(change.cell);
	s.syncAsByte(_spareChange.cell);
	for (TileChange &change : _changes)
		s.syncAsByte(change.tile);
	s.syncAsByte(_spareChange.tile);
	s.syncAsByte(saveChangeFlag);
	s.syncAsByte(nameSum);
	s.syncAsByte(gameVariant);
	s.syncAsUint16LE(randomSeed);
	s.syncBytes(playerName, sizeof(playerName));
	s.syncAsByte(playerSex);
	s.syncAsByte(playerColor);
	s.syncBytes(avatarMember, sizeof(avatarMember));
	s.syncAsByte(requestedScene);
	s.syncAsByte(currentScene);
	s.syncAsByte(entryMode);
	s.syncAsByte(townIntroComplete);
	for (ActorPosition &actor : actors)
		s.syncAsByte(actor.xFraction);
	for (ActorPosition &actor : actors)
		s.syncAsByte(actor.xLow);
	for (ActorPosition &actor : actors)
		s.syncAsByte(actor.xHigh);
	for (ActorPosition &actor : actors)
		s.syncAsByte(actor.depthFraction);
	for (ActorPosition &actor : actors)
		s.syncAsByte(actor.depth);
	for (ActorPosition &actor : actors)
		s.syncAsByte(actor.depthHigh);
	s.syncBytes(itemCounts, sizeof(itemCounts));
	s.syncAsByte(hoggleGiftStatus);
	s.syncAsByte(bogNpcState);
	s.syncAsByte(elephantDrawn);
	s.syncAsByte(wallDrawing);
	s.syncAsByte(donationScore);
	s.syncAsByte(openDoorCount);
	s.syncAsByte(guardPassCount);
	s.syncAsByte(doorThanks);
	s.syncAsByte(damagedShears);
	s.syncAsByte(popcornEaten);
	s.syncAsByte(actorUpdateGate);
	s.syncAsByte(beggarHint);
	s.syncAsByte(cupStatus);
	s.syncAsByte(clockSeconds);
	s.syncAsByte(clockMinutes);
	s.syncAsByte(clockHours);
	s.syncAsByte(paymentDue);
	s.syncAsByte(nickelStatus);
	s.syncAsByte(ruleBookTaken);
	s.syncAsByte(farDispenserUsed);
	s.syncAsByte(knockerRingStatus);
	s.syncAsByte(knockerKeyStatus);
	s.syncAsByte(avatarInkOverride);
	s.syncAsByte(bogCounter);
	s.syncAsByte(newGamePreset);
	s.syncAsByte(camcorderState);
	s.syncAsByte(didymusState);
	s.syncAsByte(pianoUnlocked);
	s.syncAsByte(gameOutcome);
	s.syncAsByte(fireyExchangeStage);
	s.syncAsByte(cupScore);
	s.syncAsByte(theaterScore);
	s.syncAsByte(donations);
	s.syncAsByte(farDispenserJam);
	s.syncAsByte(nearDispenserJam);
	s.syncAsByte(pitDispenserJam);
	s.syncBytes(_reservedFlags, sizeof(_reservedFlags));
	s.syncAsByte(restorePosition);
	s.syncAsByte(firstKnockerMuffled);
	s.syncAsByte(otherKnockerMuffled);
	s.syncBytes(_reservedData, sizeof(_reservedData));
	s.syncAsUint16LE(_savedChecksum);
	s.syncBytes(_trailer, sizeof(_trailer));
	assert(s.bytesSynced() == kPageSize);
}

void GameState::writePage(byte *page) const {
	Common::MemoryWriteStream stream(page, kPageSize);
	Common::Serializer serializer(nullptr, &stream);
	GameState copy = *this;
	copy.syncSave(serializer);
}

uint16 GameState::checksum() const {
	byte page[kPageSize];
	writePage(page);
	return slotChecksum(page, kChecksumStride);
}

void GameState::sealScene(bool keepPosition) {
	if (!keepPosition)
		movement = SavedMovement();
	restorePosition = keepPosition ? 0xff : 0;
	saveChangeFlag = 0;
	_savedChecksum = checksum();
}

void GameState::restorePage() {
	applySlot(_savedChecksum == checksum());
}

bool GameState::restoreAppleSlot(const Bytes &status) {
	if (status.size() != kAppleSlotSize)
		return false;
	byte page[kPageSize] = {};
	memcpy(page, status.data(), status.size());
	readPage(page);
	applySlot(READ_LE_UINT16(page + kAppleChecksum) == slotChecksum(page, kAppleChecksum / 2));
	return true;
}

void GameState::restartAppleSlot() {
	initialize();
	byte page[kPageSize];
	writePage(page);
	applySlot(READ_LE_UINT16(page + kAppleChecksum) == slotChecksum(page, kAppleChecksum / 2));
}

void GameState::applySlot(bool valid) {
	if (!valid)
		initialize();
	if (requestedScene & 0x80)
		requestedScene = currentScene;
	currentScene = 0;
	if (entryMode == kNoEntryTile) {
		const byte entry = byte(actors[kPlayerActor].x() >> 6);
		entryMode = entry ? entry : 1;
	}
	const byte first = avatarMember[0];
	if (first != 'A') {
		memcpy(avatarMember, "AV", kMemberNameSize);
		saveChangeFlag = 1;
	}
	uint sum = 0;
	uint carry = 'A' >= first;
	for (int i = kNameCapacity - 1; i >= 0; --i) {
		sum = byte(sum) + playerName[i] + carry;
		carry = sum >> 8;
	}
	nameSum = byte(sum);
}

bool GameState::readSave(Common::SeekableReadStream &stream) {
	if (stream.readUint32BE() != kSaveMagic || stream.readByte() != kSaveVersion)
		return false;
	byte page[kPageSize];
	if (stream.read(page, sizeof(page)) != sizeof(page) || stream.err())
		return false;
	Common::Serializer serializer(&stream, nullptr);
	SavedMovement saved;
	saved.sync(serializer);
	if (stream.err() || stream.eos())
		return false;
	readPage(page);
	movement = saved;
	resuming = (restorePosition & 0x80) != 0;
	return true;
}

void GameState::readPage(const byte *page) {
	resuming = false;
	Common::MemoryReadStream data(page, kPageSize);
	Common::Serializer serializer(&data, nullptr);
	syncSave(serializer);
}

bool GameState::writeSave(Common::WriteStream &stream) const {
	byte page[kPageSize];
	writePage(page);
	stream.writeUint32BE(kSaveMagic);
	stream.writeByte(kSaveVersion);
	if (stream.write(page, sizeof(page)) != sizeof(page))
		return false;
	Common::Serializer serializer(nullptr, &stream);
	SavedMovement saved = movement;
	saved.sync(serializer);
	return !stream.err();
}

} // namespace Labyrinth
