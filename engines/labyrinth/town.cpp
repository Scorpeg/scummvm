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

#include "labyrinth/town.h"

#include "common/textconsole.h"

namespace Labyrinth {

namespace {

enum TheaterRule {
	kPosterCount = 8,
	kBeggarHintCount = 4,
	kLastSpeech = 4,
	kChangeComplaint = 3,
	kNoDonationPoints = 5,
	kGenerousDonation = 40,
	kPopcornPoints = 10,
	kReturnedNickelPoints = 10,
	kKeptNickelPoints = 20
};

enum TownPrice {
	kTicketDollars = 5,
	kPopcornDollars = 2,
	kNickelsPerQuarter = 5,
	kNickelsPerDollar = 20
};

} // namespace

using namespace TownData;

static const byte kClearedRooms[] = {kLivingRoom, kTelevision, kElephantShow, kGameAd};

static const byte kWheelColumns[] = {kVerbColumn, kObjectColumn};

TownResult Town::queueText(uint16 address) {
	_queuedText.push_back(address);
	return kTownReady;
}

TownResult Town::start() {
	_queuedText.clear();
	if (_townOverlay.size() < fileOffset(kIntroWheel) || _wheelRecord.size() < kIntroWheelSize)
		return kTownError;
	return enterLocation(kEastSidewalk);
}

TownResult Town::enterLocation(byte location) {
	if (location == 0 || location > kTheaterLobby)
		return kTownError;
	townByte(kTownLocation) = location;
	if (location == kSouthSidewalk || location == kPopcornStand || location == kEmptyTheater || location == kTelevision)
		return queueText(kPlaceText.read(_townOverlay, location));
	return look();
}

TownResult Town::watchTelevision() {
	byte &visit = townByte(kCommercialIndex);
	TownText text = kMovieCommercial;
	if (visit == 1)
		text = kElephantDocumentary;
	else if (visit != 0) {
		text = kGameCommercial;
		visit = 0xff;
	}
	++visit;
	return queueText(text);
}

TownResult Town::look() {
	const byte location = townByte(kTownLocation);
	if (location == kSouthSidewalk) {
		const byte poster = townByte(kPosterIndex);
		if (poster >= kPosterCount)
			return kTownError;
		queueText(kMoviePosterIntro);
		queueText(kMoviePosters.read(_townOverlay, poster));
		townByte(kPosterIndex) = (poster + 1) % kPosterCount;
		return queueText(kMoviePosterCredits);
	}
	if (location == kTelevision)
		return watchTelevision();
	if (location == kPackedTheater) {
		const bool first = townByte(kTheaterLooks)++ == 0;
		if (townByte(kPopcornReady) & 0x80)
			return queueText(first ? kEnterDuringPopcornAd : kWatchPopcornAd);
		return queueText(first ? kSitBesideMoviegoer : kSeatedBesideMoviegoer);
	}
	if (location != kEmptyTheater)
		queueText(kPlaceText.read(_townOverlay, location));
	if (townByte(kPlaceDetails.highBytes + location))
		queueText(kPlaceDetails.read(_townOverlay, location));
	if (location == kEastSidewalk)
		kPlaceDetails.write(_townOverlay, location, kRainAndCigarStore);
	return kTownReady;
}

TownResult Town::travel(const PointerTable &exits) {
	const uint16 destination = exits.read(_townOverlay, townByte(kTownLocation));
	if ((destination >> 8) == 0)
		return enterLocation((byte)destination);
	return queueText(destination);
}

TownResult Town::goEast() {
	if (townByte(kTownLocation) == kTicketCounter && (itemCount(kTicket) & 0x80))
		return queueText(kTicketRequired);
	return travel(kEastExits);
}

TownResult Town::take() {
	const byte location = townByte(kTownLocation);
	const byte item = townByte(kTakeItems + location);
	if (!item)
		return queueText(kNothingToTake);
	if (uint(kInventoryOffset + item) >= _wheelRecord.size())
		return kTownError;
	townByte(kTakeItems + location) = 0;
	townByte(kPlaceDetails.highBytes + location) = 0;
	if (item == kCup) {
		kSouthExits.write(_townOverlay, kNorthSidewalk, kCannotGoThatWay);
		_state.set(kCupStatus, 0);
	}
	if (item == kCamcorder) {
		for (uint i = 0; i < ARRAYSIZE(kClearedRooms); ++i) {
			townByte(kPlaceDetails.highBytes + kClearedRooms[i]) = 0;
			townByte(kTakeItems + kClearedRooms[i]) = 0;
		}
	}
	if (item == kNickel) {
		townByte(kTookNickel) = 1;
		_state.set(kNickelStatus, 1);
	}
	if (item == kQuarter && !townByte(kTookNickel)) {
		kPlaceDetails.write(_townOverlay, kPopcornStand, kNickelOnFloor);
		townByte(kTakeItems + kPopcornStand) = kNickel;
		itemCount(item) += townByte(kQuartersDue);
		townByte(kQuartersDue) = 0;
	} else {
		if (item == kNickel || item == kQuarter) {
			kPlaceDetails.write(_townOverlay, kPopcornStand, kMovieAboutToBegin);
			townByte(kTakeItems + kPopcornStand) = 0;
		}
		++itemCount(item);
	}
	return queueText(kPickupText.read(_townOverlay, item));
}

TownResult Town::give(WordWheels &menu) {
	const byte item = menu.inventorySlot();
	const byte location = townByte(kTownLocation);
	uint16 reply = kNoRecipient;
	if (item == kCup)
		return queueText(kCupStuckInPocket);
	switch (location) {
	case kTicketCounter:
		if (item != kDollarBill)
			return queueText(kGiftDeclined);
		if (itemCount(kDollarBill) < kTicketDollars - 1)
			return queueText(kInsufficientFunds);
		itemCount(kDollarBill) -= kTicketDollars - 1;
		itemCount(kTicket) = 0;
		reply = kTicketPurchased;
		break;
	case kNorthSidewalk:
		if (townByte(kPlaceDetails.highBytes + location)) {
			byte amount;
			switch (item) {
			case kNickel:
				amount = 1;
				break;
			case kQuarter:
				amount = kNickelsPerQuarter;
				break;
			case kDollarBill:
				amount = kNickelsPerDollar;
				break;
			default:
				return queueText(kGiftDeclined);
			}
			const byte donated = _state.get(kDonations);
			_state.set(kDonationScore, _state.get(kDonationScore) + amount);
			_state.set(kDonations, donated + amount);
			reply = kBeggarNods;
			if (!donated) {
				queueText(kBeggarWinks);
				const byte hint = _state.stepSeed() % kBeggarHintCount;
				reply = kBeggarHints.read(_townOverlay, hint);
				_state.set(kBeggarHint, townByte(kHintValues + hint));
			}
		}
		break;
	case kPopcornStand:
		if (item == kDollarBill) {
			if (townByte(kBoughtPopcorn))
				return queueText(kNoChangeGiven);
			if (itemCount(kDollarBill) < kPopcornDollars - 1)
				return queueText(kInsufficientFunds);
			itemCount(kDollarBill) -= kPopcornDollars - 1;
			townByte(kTakeItems + location) = kQuarter;
			itemCount(kPopcorn) = 0;
			kPlaceDetails.write(_townOverlay, location, kChangeAndNickel);
			townByte(kStandComplaint) = 1;
			townByte(kPopcornReady) = 1;
			townByte(kTheaterLooks) = 0;
			townByte(kQuartersDue) = 2;
			++townByte(kBoughtPopcorn);
			reply = kPopcornPurchased;
		} else if (item == kNickel && townByte(kTookNickel) && !townByte(kReturnedNickel)) {
			++townByte(kReturnedNickel);
			_state.set(kNickelStatus, 0xff);
			reply = kCashierThanksPlayer;
		} else {
			return queueText(item == kNickel || item == kQuarter ? kNoChangeGiven : kGiftDeclined);
		}
		break;
	case kPackedTheater:
		if (item != kPopcorn)
			return kTownReady;
		if (townByte(kSpeechIndex) & 0x80)
			return queueText(kPopcornDeclined);
		++townByte(kSharedPopcorn);
		if (_state.get(kNickelStatus) != 1)
			return queueText(kTeenagerTakesHandful);
		if (!menu.removeItem())
			return kTownError;
		return queueText(kTeenagerTakesBox);
	}
	queueText(reply);
	if (reply != kNoRecipient && !menu.removeItem())
		return kTownError;
	return kTownReady;
}

TownResult Town::complainAtStand() {
	switch (townByte(kStandComplaint)) {
	case 0:
		return queueText(kCashierObjects);
	case 1:
		++townByte(kStandComplaint);
		return queueText(kChilledPopcorn);
	case 2:
		if (!townByte(kQuartersDue)) {
			townByte(kTakeItems + kPopcornStand) = kQuarter;
			kPlaceDetails.write(_townOverlay, kPopcornStand, kQuarterHere);
		}
		++townByte(kStandComplaint);
		++townByte(kQuartersDue);
		if (!townByte(kTookNickel)) {
			kPlaceDetails.write(_townOverlay, kPopcornStand, townByte(kQuartersDue) < 2 ? kQuarterAndNickel : kChangeAndNickel);
		}
		return queueText(kReceiveOtherQuarter);
	default:
		return queueText(kTooManyComplaints);
	}
}

TownResult Town::complain() {
	switch (townByte(kTownLocation)) {
	case kNorthSidewalk:
		if (townByte(kPlaceDetails.highBytes + kNorthSidewalk)) {
			kSouthExits.write(_townOverlay, kNorthSidewalk, kCannotGoThatWay);
			townByte(kPlaceDetails.highBytes + kNorthSidewalk) = 0;
			return queueText(kBeggarLeaves);
		}
		break;
	case kLivingRoom:
	case kTelevision:
		return queueText(townByte(kDinnerUneaten) & 0x80 ? kNoTimeToCook : kDinnerWasYourChoice);
	case kTicketCounter:
		return queueText(itemCount(kDollarBill) < kTicketDollars - 1 && (itemCount(kTicket) & 0x80) ? kCashierSaysRestart : kTicketIsExpensive);
	case kPopcornStand:
		return complainAtStand();
	case kEmptyTheater:
		return queueText(kSeeLabyrinthInstead);
	case kPackedTheater:
		if (townByte(kPopcornReady) & 0x80)
			return queueText(kBuyPopcornAlready);
		if (townByte(kSpeechIndex) & 0x80)
			return queueText(kAgreeTheaterCrowded);
		queueText(kTeenagerApologizes);
		if (!(townByte(kHeardLastSpeech) & 0x80))
			queueText(kNeighborThanksPlayer);
		return dimLights();
	}
	return queueText(kBePatient);
}

TownResult Town::advanceTheater() {
	if (townByte(kTownLocation) != kPackedTheater)
		return kTownReady;
	byte &speech = townByte(kSpeechIndex);
	if ((speech & townByte(kPopcornReady) & 0x80) != 0)
		return kTownReady;
	++speech;
	if ((speech | townByte(kPopcornReady)) & 0x80)
		return kTownReady;
	queueText(kTheaterSpeeches.read(_townOverlay, speech));
	if (speech < kLastSpeech)
		return kTownReady;
	townByte(kHeardLastSpeech) = 0xff;
	return dimLights();
}

TownResult Town::dimLights() {
	queueText(kMovieBegins);
	return kTownCurtain;
}

bool Town::startMovie(WordWheels &menu, const ResidentImage &resident) {
	const uint start = fileOffset(kMovieWheel);
	if (!copyWheelTemplate(_townOverlay, start, _wheelRecord))
		return false;
	if (!menu.open(_wheelRecord, resident))
		return false;
	townByte(kTownLocation) = 0xff;
	const byte donated = _state.get(kDonations);
	if (_state.get(kCupStatus) & 0x80) {
		if (!donated)
			_state.set(kCupScore, kNoDonationPoints);
		if (donated >= kGenerousDonation)
			_state.set(kTheaterScore, _state.get(kTheaterScore) + 1);
	} else {
		_state.set(kCupScore, donated);
	}
	const StateField bonus = townByte(kSharedPopcorn) & 0x80 ? kCupScore : kDonationScore;
	_state.set(bonus, _state.get(bonus) + kPopcornPoints);
	if (townByte(kHeardLastSpeech) & 0x80)
		_state.set(kTheaterScore, _state.get(kTheaterScore) + 1);
	if (townByte(kStandComplaint) != kChangeComplaint)
		_state.set(kTheaterScore, _state.get(kTheaterScore) + 1);
	_state.set(kDonationScore, _state.get(kDonationScore) + townByte(kSpeechBonuses + townByte(kSpeechIndex)));
	const byte change = _state.get(kNickelStatus);
	if (change & 0x80)
		_state.set(kDonationScore, _state.get(kDonationScore) + kReturnedNickelPoints);
	else if (change)
		_state.set(kCupScore, _state.get(kCupScore) + kKeptNickelPoints);
	for (byte item = kLastTownItem; item > 0; --item)
		_state.setItemCount(item, itemCount(item));
	_state.set(kClockHours, kMovieStartHour);
	return true;
}

TownResult Town::runCommand(uint16 target, WordWheels &menu) {
	const byte location = townByte(kTownLocation);
	switch (target) {
	case kGoNorth:
		return travel(kNorthExits);
	case kGoSouth:
		return travel(kSouthExits);
	case kGoWest:
		return travel(kWestExits);
	case kGoTheater:
		if (location != kWestSidewalk && location != kTicketCounter)
			return queueText(location == kPopcornStand || location == kEmptyTheater || location == kPackedTheater || location == kTheaterLobby ? kAlreadyInTheater : kNoTheaterInSight);
		return goEast();
	case kGoEast:
		return goEast();
	case kGoHome:
		return travel(kHomeExits);
	case kGoOutside:
		if (location == kLivingRoom || location == kTelevision)
			return enterLocation(kEastSidewalk);
		if (location == kTheaterLobby || location == kTicketCounter)
			return travel(kWestExits);
		return queueText(location < kTicketCounter ? kAlreadyOutside : kCannotGoThatWay);
	case kGoStore:
		return queueText(location < kTicketCounter ? kStoreClosed : kNoStoreHere);
	case kGoBeggar:
		if (location == kNorthSidewalk)
			return travel(kSouthExits);
		return queueText(kNoBeggarHere);
	case kGoOwl:
		return queueText(kNoOwlHere);
	case kGoDinner:
		if (location == kTelevision || location == kLivingRoom) {
			townByte(kTownLocation) = kLivingRoom;
			return queueText(kFaceInDinner);
		}
		if (location == kTheaterLobby)
			return enterLocation(kPopcornStand);
		return queueText(location == kPopcornStand ? kOnlyPopcornSold : kNoFoodHere);
	case kGoTv:
		if (location != kLivingRoom && location != kTelevision)
			return queueText(kNoTelevisionHere);
		townByte(kTownLocation) = kTelevision;
		return watchTelevision();
	case kEatDinner:
		if (location == kLivingRoom || location == kTelevision) {
			townByte(kTownLocation) = kLivingRoom;
			townByte(kDinnerUneaten) = 0;
			return queueText(kEatTvDinner);
		}
		return queueText(townByte(kPopcornReady) & 0x80 ? kNothingToEat : kTasteBadPopcorn);
	case kEatOther:
		return queueText(kCannotEatItem);
	case kComplain:
		return complain();
	case kGive:
		return give(menu);
	case kDropOther:
		return queueText(kKeepItem);
	case kDropCup:
		return itemCount(kCup) & 0x80 ? kTownReady : queueText(kCupGluedInPocket);
	case kDropDollar:
	case kDropNickel:
		if (location >= kLivingRoom)
			return queueText(kKeepYourMoney);
		queueText(target == kDropDollar ? kDollarBlowsAway : kNickelFallsInCrack);
		return menu.removeItem() ? kTownReady : kTownError;
	case kDropPopcorn:
		queueText(location == kTheaterLobby || (location >= kTicketCounter && location < kTelevision) ? kUsherSweepsPopcorn : kPopcornSpills);
		return menu.removeItem() ? kTownReady : kTownError;
	case kLook:
		return look();
	case kTake:
		return take();
	default:
		warning("Labyrinth: unsupported TX command target $%04x", target);
		return kTownError;
	}
}

bool Town::echoCommand(const byte *row) {
	byte length = 0;
	for (uint field = 0; field < ARRAYSIZE(kWheelColumns); ++field) {
		uint index = kWheelColumns[field];
		do {
			if (index >= kScreenColumns)
				return false;
			townByte(kEchoWords + length++) = row[index++];
		} while (row[index - 1] != ' ');
	}
	townByte(kEchoWords + length) = 0;
	queueText(kCommandEcho);
	return true;
}

TownResult Town::submit(WordWheels &menu) {
	_queuedText.clear();
	byte verb, object;
	if (!menu.accept(verb, object))
		return kTownError;
	for (uint16 offset = 0; offset < kCommandTargets.lowBytes - kCommandWords; offset += 2) {
		const byte first = townByte(kCommandWords + offset);
		if (first & 0x80)
			break;
		if (first && first != verb)
			continue;
		const byte second = townByte(kCommandWords + 1 + offset);
		if (second && second != object)
			continue;
		if (!echoCommand(menu.cells() + kScreenColumns))
			return kTownError;
		const uint16 target = kCommandTargets.read(_townOverlay, offset);
		const TownResult result = runCommand(target, menu);
		if (result != kTownReady)
			return result;
		break;
	}
	return advanceTheater();
}

} // namespace Labyrinth
