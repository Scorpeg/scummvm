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

#include "labyrinth/resources.h"

namespace Common {
class SeekableReadStream;
class WriteStream;
} // namespace Common

namespace Labyrinth {

class TextEntry;

enum {
	kStateBase = 0x0400,
	kStateSize = 512,
	kPlayerNameSize = 12
};

enum {
	kMinDonationScore = 0x80,
	kMaxDonationScore = 0x7f
};

enum StateField {
	kChangedScenes = 0x0400,
	kChangedCells = 0x0455,
	kChangedTiles = 0x04aa,
	kSaveChangeFlag = 0x04ff,
	kNameSum = 0x0500,
	kGameVariant = 0x0501,
	kRandomSeedLow = 0x0502,
	kRandomSeedHigh = 0x0503,
	kPlayerName = 0x0504,
	kPlayerSex = 0x052c,
	kPlayerColor = 0x052d,
	kAvatarMemberName = 0x052e,
	kAvatarSuffix = 0x052f,
	kRequestedScene = 0x0530,
	kCurrentScene = 0x0531,
	kEntryMode = 0x0532,
	kTownIntroComplete = 0x0533,
	kPlayerXFraction = 0x0534,
	kNpcXFraction = 0x0536,
	kPlayerXLow = 0x0538,
	kNpcXLow = 0x053a,
	kSplashXLow = 0x053b,
	kPlayerXHigh = 0x053c,
	kNpcXHigh = 0x053e,
	kSplashXHigh = 0x053f,
	kDepthFraction = 0x0540,
	kDepthHigh = 0x0548,
	kPlayerDepth = 0x0544,
	kNpcDepth = 0x0546,
	kSplashDepth = 0x0547,
	kItemCounts = 0x054c,
	kHoggleGiftStatus = 0x0564,
	kBogNpcState = 0x0565,
	kElephantDrawn = 0x0566,
	kWallDrawing = 0x0567,
	kDamagedShears = 0x056c,
	kPopcornEaten = 0x056d,
	kCamcorderState = 0x057d,
	kDonationScore = 0x0568,
	kOpenDoorCount = 0x0569,
	kGuardPassCount = 0x056a,
	kDoorThanks = 0x056b,
	kActorUpdateGate = 0x056e,
	kBeggarHint = 0x056f,
	kCupStatus = 0x0570,
	kClockSeconds = 0x0571,
	kClockMinutes = 0x0572,
	kClockHours = 0x0573,
	kPaymentDue = 0x0574,
	kNickelStatus = 0x0575,
	kRuleBookTaken = 0x0576,
	kFarDispenserUsed = 0x0577,
	kKnockerRingStatus = 0x0578,
	kKnockerKeyStatus = 0x0579,
	kAvatarInkOverride = 0x057a,
	kBogCounter = 0x057b,
	kNewGamePreset = 0x057c,
	kDidymusState = 0x057e,
	kGameOutcome = 0x0580,
	kFireyExchangeStage = 0x0581,
	kCupScore = 0x0582,
	kTheaterScore = 0x0583,
	kDonations = 0x0584,
	kFarDispenserJam = 0x0585,
	kNearDispenserJam = 0x0586,
	kPitDispenserJam = 0x0587,
	kRestorePosition = 0x058c,
	kFirstKnockerMuffled = 0x058d,
	kOtherKnockerMuffled = 0x058e,
	kChecksumLow = 0x05fc,
	kChecksumHigh = 0x05fd
};

enum AvatarSex {
	kMaleAvatar,
	kFemaleAvatar
};
bool parseAvatarSex(byte initial, AvatarSex &sex);
byte stepRandom(uint16 &seed);
class GameState {
public:
	GameState();
	byte get(StateField field) const;
	void set(StateField field, byte value);
	byte actorByte(StateField plane, byte actor) const {
		assert(actor < 4);
		return _page[plane - kStateBase + actor];
	}
	void setActorByte(StateField plane, byte actor, byte value) {
		assert(actor < 4);
		_page[plane - kStateBase + actor] = value;
	}
	byte nameByte(byte index) const;
	Common::String avatarName() const;
	void setItemCount(byte item, byte count);
	void requestScene(byte entry, byte scene);
	void rememberSceneTile(byte cell, byte tile);
	void restoreSceneTiles(Bytes &map);
	const byte *page() const { return _page; }
	void initialize();
	Common::String slotName() const;
	void sealScene(bool keepPosition = false);
	bool readSave(Common::SeekableReadStream &stream);
	bool writeSave(Common::WriteStream &stream) const;
	void restorePage();
	void raiseScore() {
		if (get(kDonationScore) != kMaxDonationScore)
			set(kDonationScore, get(kDonationScore) + 1);
	}
	void lowerScore() {
		if (get(kDonationScore) != kMinDonationScore)
			set(kDonationScore, get(kDonationScore) - 1);
	}
	byte stepSeed();
	bool seedWrapped() const;
	void setName(const TextEntry &input);
	void setSex(AvatarSex sex);
	void setColor(byte color) { set(kPlayerColor, color); }

private:
	uint16 checksum() const;
	uint16 readSeed() const;
	void writeSeed(uint16 seed);
	byte _page[kStateSize];
};
bool copyWheelTemplate(const Bytes &source, uint offset, Bytes &wheel);
bool loadIntroWheel(const Bytes &textPrg, Bytes &wheel);

} // namespace Labyrinth

#endif
