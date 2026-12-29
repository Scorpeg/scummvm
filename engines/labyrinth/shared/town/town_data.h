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

#ifndef LABYRINTH_TOWN_DATA_H
#define LABYRINTH_TOWN_DATA_H

#include "labyrinth/shared/resources.h"

namespace Labyrinth {

namespace TownData {

inline uint fileOffset(uint16 address) {
	return kPrgHeaderSize + address - kTownLoadBase;
}

enum {
	kMovieStartHour = 4,
	kAppleMovieHour = 10
};

enum TownText {
	kTeenageGirlSpeech = 0x79db,
	kNeighborLeaves = 0x7d02,
	kEnterDuringPopcornAd = 0x7d77,
	kSitBesideMoviegoer = 0x7e50,
	kSeatedBesideMoviegoer = 0x7ee3,
	kWatchPopcornAd = 0x7f1a,
	kAgreeTheaterCrowded = 0x7f84,
	kTeenagerApologizes = 0x7fbb,
	kNeighborThanksPlayer = 0x8032,
	kMovieBegins = 0x806e,
	kTeenagerTakesBox = 0x80a7,
	kTeenagerTakesHandful = 0x80f6,
	kCashierThanksPlayer = 0x81b3,
	kKeepItem = 0x821b,
	kCannotEatItem = 0x823b,
	kNoFoodHere = 0x824c,
	kNoTelevisionHere = 0x8267,
	kAlreadyOutside = 0x828b,
	kNoTheaterInSight = 0x829e,
	kNoStoreHere = 0x82b6,
	kNoBeggarHere = 0x82c2,
	kAlreadyInTheater = 0x82dd,
	kOnlyPopcornSold = 0x82f7,
	kNothingToEat = 0x830b,
	kEnterYourName = 0x8323,
	kCommandEcho = 0x8340,
	kAskName = 0x968e,
	kAskSex = 0x969f,
	kAskFavoriteColor = 0x96af,
	kDoubtAnswer = 0x96ca,
	kAskMaleOrFemale = 0x96e5,
	kStoreClosed = 0x9859,
	kCannotGoThatWay = 0x9b14,
	kMovieCommercial = 0x9d80,
	kElephantDocumentary = 0x9dd6,
	kGameCommercial = 0x9e09,
	kNoOwlHere = 0x9e66,
	kFaceInDinner = 0x9e7a,
	kNothingToTake = 0x9ef9,
	kTicketRequired = 0x9f52,
	kNoRecipient = 0x9f8a,
	kGiftDeclined = 0x9fa6,
	kPopcornDeclined = 0x9fb4,
	kTicketPurchased = 0xa00d,
	kPopcornPurchased = 0xa148,
	kNoChangeGiven = 0xa1f0,
	kNickelOnFloor = 0xa21f,
	kMovieAboutToBegin = 0xa23a,
	kChangeAndNickel = 0xa257,
	kQuarterAndNickel = 0xa29d,
	kDollarBlowsAway = 0xa2dc,
	kNickelFallsInCrack = 0xa30a,
	kCupGluedInPocket = 0xa338,
	kBeggarWinks = 0xa371,
	kBeggarNods = 0xa3a6,
	kBePatient = 0xa3d7,
	kBeggarLeaves = 0xa3fd,
	kNoTimeToCook = 0xa438,
	kDinnerWasYourChoice = 0xa460,
	kKeepYourMoney = 0xa481,
	kCashierSaysRestart = 0xa4de,
	kTicketIsExpensive = 0xa548,
	kEatTvDinner = 0xa5a7,
	kCashierObjects = 0xa5db,
	kChilledPopcorn = 0xa614,
	kReceiveOtherQuarter = 0xa64d,
	kQuarterHere = 0xa68c,
	kTooManyComplaints = 0xa69f,
	kSeeLabyrinthInstead = 0xa6b1,
	kBuyPopcornAlready = 0xa6e7,
	kTasteBadPopcorn = 0xa6ff,
	kUsherSweepsPopcorn = 0xa738,
	kPopcornSpills = 0xa783,
	kRainAndCigarStore = 0xa7a5,
	kCupStuckInPocket = 0xa7d6,
	kListFavoriteColors = 0xa83b,
	kInsufficientFunds = 0xa886,
	kMoviePosterIntro = 0xa8a3,
	kMoviePosterCredits = 0xa915,
	kWelcomeToLabyrinth = 0xa966
};

enum TheaterWord {
	kBoy = 0x10,
	kGirl = 0x11,
	kShe = 0x13
};

struct TheaterWordSlot {
	TownText speech;
	byte operandOffset;
	TheaterWord word;
	uint fileOffset() const { return TownData::fileOffset(speech) + operandOffset; }
};

const TheaterWordSlot kFemaleCasting[] = {
	{kTeenagerApologizes, 13, kGirl},
	{kPopcornDeclined, 10, kBoy},
	{kNeighborLeaves, 24, kBoy},
	{kNeighborLeaves, 89, kBoy},
	{kSitBesideMoviegoer, 95, kBoy},
	{kAgreeTheaterCrowded, 10, kBoy},
	{kNeighborThanksPlayer, 10, kBoy},
	{kSeatedBesideMoviegoer, 33, kBoy},
	{kNeighborLeaves, 33, kShe},
	{kTeenagerApologizes, 31, kShe},
};

enum TownField {
	kEchoWords = 0x8342,
	kCommandWords = 0x8b00,
	kTownLocation = 0x8c80,
	kSpeechBonuses = 0x8dd1,
	kPosterIndex = 0x9081,
	kCommercialIndex = 0x9686,
	kDinnerUneaten = 0x9687,
	kTakeItems = 0xaaac,
	kHintValues = 0xaaf3,
	kIntroWheel = 0xab07,
	kMovieWheel = 0xabe5,
	kColorMatch = 0x8c83,
	kColorWordOperand = 0x8f4f,
	kColorResult = 0x8f94,
	kColorTokens = 0x8f8b
};

enum TownPlace {
	kEastSidewalk = 1,
	kNorthSidewalk = 2,
	kWestSidewalk = 3,
	kSouthSidewalk = 4,
	kLivingRoom = 5,
	kTicketCounter = 6,
	kPopcornStand = 7,
	kEmptyTheater = 8,
	kPackedTheater = 9,
	kTelevision = 10,
	kElephantShow = 11,
	kGameAd = 12,
	kTheaterLobby = 13
};

struct PointerTable {
	uint16 highBytes;
	uint16 lowBytes;

	bool contains(const Bytes &prg, byte index) const {
		return fileOffset(lowBytes) + index < prg.size() && fileOffset(highBytes) + index < prg.size();
	}

	uint16 read(const Bytes &prg, byte index) const {
		return prg[fileOffset(lowBytes) + index] | (prg[fileOffset(highBytes) + index] << 8);
	}

	void write(Bytes &prg, byte index, uint16 address) const {
		prg[fileOffset(lowBytes) + index] = byte(address);
		prg[fileOffset(highBytes) + index] = byte(address >> 8);
	}
};

const PointerTable kNorthExits = {0xa9e8, 0xa9f6};
const PointerTable kSouthExits = {0xaa04, 0xaa12};
const PointerTable kEastExits = {0xaa20, 0xaa2e};
const PointerTable kWestExits = {0xaa3c, 0xaa4a};
const PointerTable kHomeExits = {0xaa58, 0xaa66};
const PointerTable kPlaceText = {0xaa74, 0xaa82};
const PointerTable kPlaceDetails = {0xaa90, 0xaa9e};
const PointerTable kPickupText = {0xaad3, 0xaabb};
const PointerTable kBeggarHints = {0xaaef, 0xaaeb};
const PointerTable kMoviePosters = {0xaaff, 0xaaf7};
const PointerTable kTheaterSpeeches = {0x790b, 0x7906};
const PointerTable kCommandTargets = {0x8bc1, 0x8bc0};

enum TownAddress {
	kSpeechIndex = 0x8c81,
	kHeardLastSpeech = 0x8c82,
	kBoughtPopcorn = 0x9688,
	kReturnedNickel = 0x9689,
	kTookNickel = 0x968a,
	kTheaterLooks = 0x968b,
	kStandComplaint = 0x968c,
	kQuartersDue = 0x968d,
	kPopcornReady = 0x94b9,
	kSharedPopcorn = 0x94ba
};

enum TownItem {
	kCamcorder = 3,
	kCup = 5,
	kDollarBill = 6,
	kNickel = 12,
	kPopcorn = 16,
	kQuarter = 17,
	kTicket = 23,
	kLastTownItem = kTicket
};

enum CommandTarget {
	kGoNorth = 0x90ba,
	kGoSouth = 0x90d6,
	kGoEast = 0x90f4,
	kGoWest = 0x90e5,
	kGoHome = 0x9114,
	kGoOutside = 0x9123,
	kGoTheater = 0x9155,
	kGoDinner = 0x91b9,
	kGoTv = 0x91f4,
	kGoStore = 0x9186,
	kGoOwl = 0x91b1,
	kGoBeggar = 0x919f,
	kLook = 0x9004,
	kTake = 0x927c,
	kGive = 0x9327,
	kDropCup = 0x953d,
	kDropDollar = 0x94fe,
	kDropNickel = 0x94da,
	kDropPopcorn = 0x951b,
	kDropOther = 0x94d2,
	kComplain = 0x954a,
	kEatDinner = 0x923b,
	kEatOther = 0x9274
};

} // namespace TownData

} // namespace Labyrinth

#endif
