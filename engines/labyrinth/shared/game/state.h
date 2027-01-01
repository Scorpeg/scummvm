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

#ifndef LABYRINTH_STATE_H
#define LABYRINTH_STATE_H

#include "labyrinth/shared/resources.h"

namespace Common {

class SeekableReadStream;
class WriteStream;
class Serializer;

} // namespace Common

namespace Labyrinth {

class TextEntry;

enum {
	kPlayerNameSize = 12,
	kNameCapacity = 40,
	kTileChangeCount = 84,
	kActorSlots = 4,
	kMinDonationScore = 0x80,
	kMaxDonationScore = 0x7f
};

enum ActorSlot {
	kPlayerActor = 0,
	kMiddleActor = 1,
	kNpcActor = 2,
	kItemActor = 3
};

struct ActorPosition {
	byte xFraction = 0;
	byte xLow = 0;
	byte xHigh = 0;
	byte depthFraction = 0;
	byte depth = 0;
	byte depthHigh = 0;

	uint16 x() const { return xLow | (xHigh << 8); }
};

struct TileChange {
	byte scene = 0;
	byte cell = 0;
	byte tile = 0;
};

enum AvatarSex {
	kMaleAvatar,
	kFemaleAvatar
};
bool parseAvatarSex(byte initial, AvatarSex &sex);

struct SavedMovement {
	byte fraction = 0;
	byte column = 0;
	byte node = 0;
	byte progress = 0;
	byte direction = 0;
	byte turn = 0;
	byte facing = 0;

	void sync(Common::Serializer &s);
};

struct GameState {
	SavedMovement movement;
	bool resuming = false;
	byte nameSum = 0;
	byte gameVariant = 0;
	uint16 randomSeed = 0;
	byte playerName[kNameCapacity] = {};
	byte playerSex = 0;
	byte playerColor = 0;
	byte avatarMember[kMemberNameSize] = {};
	byte requestedScene = 0;
	byte currentScene = 0;
	byte entryMode = 0;
	byte townIntroComplete = 0;
	ActorPosition actors[kActorSlots];
	byte itemCounts[kItemCount + 1] = {};

	byte hoggleGiftStatus = 0;
	byte bogNpcState = 0;
	byte elephantDrawn = 0;
	byte wallDrawing = 0;
	byte donationScore = 0;
	byte openDoorCount = 0;
	byte guardPassCount = 0;
	byte doorThanks = 0;
	byte damagedShears = 0;
	byte popcornEaten = 0;
	byte actorUpdateGate = 0;
	byte beggarHint = 0;
	byte cupStatus = 0;
	byte clockSeconds = 0;
	byte clockMinutes = 0;
	byte clockHours = 0;
	byte paymentDue = 0;
	byte nickelStatus = 0;
	byte ruleBookTaken = 0;
	byte farDispenserUsed = 0;
	byte knockerRingStatus = 0;
	byte knockerKeyStatus = 0;
	byte avatarInkOverride = 0;
	byte bogCounter = 0;
	byte newGamePreset = 0;
	byte camcorderState = 0;
	byte didymusState = 0;
	byte pianoUnlocked = 0;
	byte gameOutcome = 0;
	byte fireyExchangeStage = 0;
	byte cupScore = 0;
	byte theaterScore = 0;
	byte donations = 0;
	byte farDispenserJam = 0;
	byte nearDispenserJam = 0;
	byte pitDispenserJam = 0;
	byte restorePosition = 0;
	byte firstKnockerMuffled = 0;
	byte otherKnockerMuffled = 0;

	byte saveChangeFlag = 0;

	byte nameByte(byte index) const;
	Common::String avatarName() const;
	void setItemCount(byte item, byte count);
	void requestScene(byte entry, byte scene);
	void rememberSceneTile(byte cell, byte tile);
	void restoreSceneTiles(Bytes &map);
	void initialize();
	Common::String slotName() const;
	void sealScene(bool keepPosition = false);
	bool readSave(Common::SeekableReadStream &stream);
	bool writeSave(Common::WriteStream &stream) const;
	void restorePage();
	bool restoreAppleSlot(const Bytes &status);
	void restartAppleSlot();

	void raiseScore() {
		if (donationScore != kMaxDonationScore)
			++donationScore;
	}

	void lowerScore() {
		if (donationScore != kMinDonationScore)
			--donationScore;
	}
	byte stepSeed();
	bool seedWrapped() const;
	void setName(const TextEntry &input);
	void setSex(AvatarSex sex);
	void setColor(byte color) { playerColor = color; }

private:
	uint16 checksum() const;
	void applySlot(bool valid);
	void readPage(const byte *page);
	void syncSave(Common::Serializer &s);
	void writePage(byte *page) const;
	TileChange _changes[kTileChangeCount];
	TileChange _spareChange;
	byte _reservedFlags[4] = {};
	byte _reservedData[109] = {};
	uint16 _savedChecksum = 0;
	byte _trailer[2] = {};
};
bool copyWheelTemplate(const Bytes &source, uint offset, Bytes &wheel);
bool loadIntroWheel(const Bytes &textPrg, Bytes &wheel);

} // namespace Labyrinth

#endif
