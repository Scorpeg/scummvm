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

#include "labyrinth/room_script.h"
#include "labyrinth/score.h"

namespace Labyrinth {

namespace {

enum GardenCommand {
	kOfferOther = 0x8d88,
	kEatTicket = 0x8d9e,
	kEatPopcorn = 0x8da9,
	kAskDoor = 0x8dc4,
	kCallJareth = 0x8dd1,
	kCallLudo = 0x8de7,
	kCallRocks = 0x8dfa,
	kCongratulateDoor = 0x8e12,
	kAdumbrateJareth = 0x8e1c,
	kAdumbrateDoor = 0x8e20,
	kCloseDoor = 0x8e3b,
	kHitDoor = 0x8e5a,
	kOpenDoor = 0x8e64,
	kTakeItem = 0x8e83,
	kUseCamcorder = 0x8ecb,
	kManicureDoor = 0x8f16,
	kManicureOther = 0x8f2f,
	kUseShears = 0x8f39,
	kUseHelmet = 0x8f43,
	kUsePlank = 0x8f75,
	kTellTime = 0x8f7e,
	kEatPeach = 0x8f82,
	kApplyPerfume = 0x8f95,
	kLoadGame = 0x8f98,
	kSaveGame = 0x8f9b,
	kUseRuleBook = 0x8f9e,
	kAskHat = 0x8fa1,
	kAskWiseMan = 0x8fc1,
	kCongratulateWiseMan = 0x9002,
	kCongratulateHat = 0x9011,
	kOfferValuable = 0x901b,
	kGiveDollarBill = 0x906e,
	kCallHat = 0x9099,
	kCallWiseMan = 0x90a3,
	kHitHat = 0x90ad,
	kHitWiseMan = 0x90c2,
	kAdumbrateWall = 0x8e23,
	kCutSurface = 0x8f19,
	kManicureHat = 0x90d1
};

enum GardenData {
	kSpeechTicks = 0x8d31,
	kRestPose = 0x8d35,
	kFirstUpdate = 0x8d36,
	kRiddle = 0x8d37,
	kExitScene = 0x8d39,
	kGardenEntry = 0x8d3a,
	kTotalVisits = 0x8d3d,
	kLastExit = 0x8d3f,
	kFilmTicks = 0x8eca,
	kPeachTicks = 0x8f81,
	kGiftReplyHigh = 0x92c5,
	kGiftReplyLow = 0x92c9,
	kWiseManCells = 0x92e4,
	kPronoun = 0x965e,
	kHiddenWords = 0x9ecb,
	kReplyTicks = 0x8d2f,
	kReplyDelay = 0x8d30,
	kDoorTile = 0x8d32,
	kRockReply = 0x8d33,
	kPaymentPrompt = 0x8d38,
	kChangeDue = 0x8d3b,
	kCurrentExit = 0x8d3c,
	kExitDirection = 0x8d3e
};

enum GardenFields {
	kHelmet = 0x264, kFaceItem = 0x3a8, kPlayerCellId = 0x371, kExitTile = 0x372,
	kGapThreshold = 0x377, kDepthThreshold = 0x378, kExitUses = 0x15e,
	kExitScenes = 0x17e, kExitEntries = 0x18e, kOriginalEntries = 0x1ae,
	kRiddleHigh = 0x929d, kRiddleLow = 0x92a5, kRiddleTicks = 0x92ad,
	kReplyHigh = 0x92b5, kReplyLow = 0x92bd
};

enum GardenSpeech {
	kPopcorn = 0x9305, kEmptyBox = 0x9340, kTicket = 0x9361, kNothing = 0x93a0,
	kNotHere = 0x93bb, kAlreadyOpen = 0x93e6, kAlreadyClosed = 0x93fc, kJoking = 0x9411,
	kCannotDraw = 0x9428, kBargain = 0x943d, kTaunt = 0x946c, kWhereLudo = 0x948a,
	kLudoAway = 0x94a5, kHereRocks = 0x94bb, kNameRocks = 0x94f2, kWrongGift = 0x9555,
	kNoEffect = 0x959d, kDoorPraise = 0x96fe, kNoShears = 0x9806, kShearsBroken = 0x9825,
	kAlreadyBroken = 0x9861, kHomeMovie = 0x9879, kHelmetStuck = 0x98a5, kHatAnswer = 0x98bf,
	kRequestPayment = 0x98dd, kUnpaid = 0x990c, kNickelReply = 0x99a1, kTakeChange = 0x99c1,
	kNoPayment = 0x99e7, kPayMore = 0x9a18, kPraiseWise = 0x9a57, kPraiseHat = 0x9a6d,
	kWiseHurt = 0x9a89, kHatHurt = 0x9ac2, kHatTrim = 0x9ae3, kBillReply = 0x9b09,
	kTakeBook = 0x9b36, kTooFar = 0x9e4b, kCallHatReply = 0x9e84, kCallWiseReply = 0x9ea6
};

enum GardenRules {
	kExitCount = 9, kChangeItem = 17, kBookItem = 20, kShears = 21, kSpeechLength = 15,
	kHatRest = 9, kWithoutBook = 8, kStepSound = 24, kFilmSound = 31, kSnip = 11,
	kBreakShears = 41, kHelmetSound = 9, kPlankTone = 7, kPlankEffect = 49,
	kPeachSound = 45, kPeachEcho = 16, kActionTicks = 18
};

}

bool RoomScript::gardenReply(uint16 text) {
	field(kSpeechTicks) = kSpeechLength;
	return say(text, kSpeechLength);
}

uint16 RoomScript::gardenText(uint16 high, uint16 low, byte index) {
	return (field(high + index) << 8) | field(low + index);
}

void RoomScript::resetGardenExits() {
	Bytes &map = _video.sceneMap;
	for (byte exit = 0; exit < kExitCount; ++exit) {
		map[kExitUses + exit] = map[kExitScenes + exit] = 0;
		map[kExitEntries + exit] = map[kOriginalEntries + exit];
	}
	field(kExitDirection) = 0;
}

void RoomScript::advanceRiddle() {
	Bytes &map = _video.sceneMap;
	const byte riddle = field(kRiddle);
	auto openExit = [&](byte exit) {
		map[kExitEntries + exit] = field(kGardenEntry);
		map[kExitScenes + exit] = field(kExitScene);
	};
	if (riddle == 0 || riddle == 2) {
		const byte first = riddle ? 6 : 0;
		byte count = 0, missing = 0;
		for (byte exit = first; exit < first + 3; ++exit) {
			if (map[kExitUses + exit])
				++count;
			else
				missing = exit;
		}
		if (count == 2)
			openExit(missing);
		return;
	}
	if (riddle == 1) {
		openExit(2);
		return;
	}
	if (riddle == 7) {
		if (map[kExitUses])
			openExit(4);
		return;
	}
	if (riddle > 7)
		return;
	uint sum = map[kExitUses + 8];
	for (int exit = 7; exit >= 0; --exit)
		sum = byte(sum) + map[kExitUses + exit] + (sum >> 8);
	const byte total = byte(sum);
	if (total == field(kTotalVisits))
		return;
	field(kTotalVisits) = total;
	const byte current = _video.workRam[kExitTile];
	const byte last = field(kCurrentExit);
	field(kCurrentExit) = current;
	if (riddle < 5) {
		if (current == last) {
			if ((riddle == 4 || current >= 6) && map[kExitUses + current] == 2)
				openExit(current);
			return;
		}
	} else {
		field(kLastExit) = last;
		const byte next = current + 1 >= kExitCount ? 0 : current + 1;
		const byte previous = current ? current - 1 : kExitCount - 1;
		if (riddle == 5 && total < 2)
			return;
		if (riddle == 5 && total == 2) {
			const byte prior = next < 2 ? kExitCount - 1 : next - 2;
			if (next == last || prior == last) {
				field(kExitDirection) = next == last ? 0xff : 1;
				return;
			}
		} else {
			const bool reverse = riddle == 5 && (field(kExitDirection) & 0x80);
			if ((reverse ? next : previous) == last) {
				if (total == 8)
					openExit(reverse ? previous : next);
				return;
			}
		}
	}
	resetGardenExits();
	map[kExitUses + current] = field(kTotalVisits) = 1;
}

bool RoomScript::updateGarden() {
	byte *ram = _video.workRam;
	if (field(kFirstUpdate) & 0x80) {
		field(kFirstUpdate) = 0;
		_video.restoreWheelColors();
		const byte scene = _player.get(kCurrentScene);
		if (!_wheel.openRoom(_record, _resident, scene, _player.get(kBeggarHint), &field(kHiddenWords), kGardenEnd - kHiddenWords))
			return false;
		if (_player.get(kPlayerSex))
			field(kPronoun) = kFemalePronoun;
		ram[kDepthThreshold] = 5;
		ram[kGapThreshold] = 10;
		if (scene == kWiseMansGarden)
			field(kExitScene) = kHedgeMazeSideB;
		else if (_player.stepSeed() & 1)
			field(kExitScene) = kBogOfEternalStench;
		else {
			field(kGardenEntry) = 6;
			field(kExitScene) = kStoneFaces;
		}
	}
	if (ram[ResidentVideo::kPoseSteps + 1] == 3)
		effect(kStepSound);
	if (!(field(kPeachTicks) & 0x80)) {
		const byte previous = field(kPeachTicks)--;
		if (previous == 17 || previous == 14)
			effect(previous == 17 ? kPeachSound : kPeachEcho);
		if (!previous)
			return showCard(kPeachCard);
	}
	return finishGardenTick();
}

bool RoomScript::finishGardenTick() {
	byte &pose = _video.workRam[ResidentVideo::kNpcIdleAction];
	if (!(field(kFilmTicks) & 0x80)) {
		const byte previous = field(kFilmTicks)--;
		if (!previous) {
			--_video.workRam[kFaceItem];
			if (!say(kHomeMovie, 4))
				return false;
		} else if (previous == 16) {
			effect(kFilmSound);
		}
	}
	if (!(field(kRiddle) & 0x80))
		advanceRiddle();
	if (field(kReplyTicks)) {
		if (--field(kReplyTicks)) {
			pose = 2;
		} else if (!(field(kReplyDelay) & 0x80)) {
			--field(kReplyDelay);
			++field(kReplyTicks);
			pose = 0;
			return true;
		} else if (!gardenReply(gardenText(kReplyHigh, kReplyLow, _player.stepSeed() & 7))) {
			return false;
		}
	}
	if (field(kSpeechTicks)) {
		if (--field(kSpeechTicks)) {
			pose = (_player.stepSeed() & 2) + 5;
		} else {
			_video.clearSpeechRows();
			if (field(kPaymentPrompt)) {
				if (!gardenReply(kRequestPayment))
					return false;
				field(kRestPose) = kHatRest;
				field(kPaymentPrompt) = 0;
			} else {
				pose = field(kRestPose);
				if (pose == kHatRest && (_player.get(kRuleBookTaken) & 0x80))
					pose = kWithoutBook;
			}
		}
	}
	return true;
}

bool RoomScript::gardenCommand(uint16 entry) {
	byte *ram = _video.workRam;
	const bool map = ram[ResidentVideo::kSceneSetup] & 0x80;
	const byte cell = ram[kPlayerCellId];
	const byte due = _player.get(kPaymentDue);
	const bool nickel = _player.get(kNickelStatus) == 1;
	if (entry == kAskDoor || entry == kCongratulateDoor || entry == kAdumbrateDoor || entry == kManicureDoor ||
		entry == kCloseDoor || entry == kHitDoor || entry == kOpenDoor) {
		Common::Functor1Mem<byte, bool, RoomScript> hook(this, &RoomScript::terrainHook);
		ResidentVideo::ActorTile tile;
		const ResidentVideo::GuardResult result = _video.checkTerrain(hook, &tile);
		if (result != ResidentVideo::kAllowed)
			return result == ResidentVideo::kRefused;
		if (entry == kOpenDoor || entry == kCloseDoor) {
			const bool open = entry == kOpenDoor;
			field(kDoorTile) = tile.tile;
			const byte replacement = _video.sceneMap[(open ? kOpeningTiles : kClosingTiles) + tile.tile];
			if (replacement == tile.tile)
				return say(open ? kAlreadyOpen : kAlreadyClosed);
			_video.changeSceneTile(tile.cell, replacement);
			effect(open ? 1 : 2);
			return true;
		}
	}
	if (entry == kManicureDoor || entry == kCutSurface || entry == kManicureOther || entry == kUseShears || entry == kManicureHat) {
		if (_wheel.itemCount(kShears) & 0x80)
			return say(kNoShears);
		if (_player.get(kDamagedShears) & 0x80)
			return say(kAlreadyBroken);
		effect(kSnip);
		if (entry == kManicureDoor || entry == kCutSurface) {
			_player.set(kDamagedShears, 0xff);
			effect(kBreakShears);
			return say(kShearsBroken, 2);
		}
		if (entry != kManicureHat)
			return say(entry == kUseShears ? kNoEffect : kNotHere);
	}
	switch (entry) {
	case kOfferOther:
	case kTakeItem:
	case kAskHat:
	case kAskWiseMan:
	case kCongratulateWiseMan:
	case kCongratulateHat:
	case kOfferValuable:
	case kGiveDollarBill:
	case kCallHat:
	case kCallWiseMan:
	case kHitHat:
	case kHitWiseMan:
	case kManicureHat: {
		int index = 3;
		while (index >= 0 && field(kWiseManCells + index) != cell)
			--index;
		if (index < 0)
			return entry == kTakeItem ? say(kNothing, cell) : gardenReply(kTooFar);
		break;
	}
	default:
		break;
	}
	switch (entry) {
	case kOfferOther:
		return gardenReply(due ? kWrongGift : kNoPayment);
	case kEatTicket: {
		const byte previous = _wheel.itemCount(_wheel.inventorySlot());
		const bool empty = previous & 0x80;
		if (!removeItem())
			return false;
		const byte count = _wheel.itemCount(_wheel.inventorySlot());
		return say(kTicket, empty ? previous : (count & 0x80 ? 1 : count));
	}
	case kEatPopcorn:
		if (_player.get(kPopcornEaten) & 0x80)
			return say(kEmptyBox, 2);
		_player.set(kPopcornEaten, 0xff);
		return say(kPopcorn, 2);
	case kAskDoor:
	case kHitDoor:
		return say(kNoEffect, entry == kAskDoor ? 6 : 5);
	case kCallJareth:
		return say(map ? kTaunt : kBargain);
	case kCallLudo:
		return say(_player.get(kBogNpcState) & 0x80 ? kLudoAway : kWhereLudo);
	case kCallRocks: {
		const byte old = field(kRockReply);
		field(kRockReply) ^= 1;
		return say(old ? kNameRocks : kHereRocks);
	}
	case kCongratulateDoor:
		return say(kDoorPraise);
	case kAdumbrateJareth:
		return !_audio || _audio->startResidentSong();
	case kAdumbrateDoor:
	case kAdumbrateWall: {
		const byte old = _player.get(kWallDrawing);
		_player.set(kWallDrawing, old ^ 1);
		return say(old ? kCannotDraw : kJoking);
	}
	case kTakeItem:
		if (!(field(kChangeDue) & 0x80)) {
			if (!_wheel.addItems(_resident, kChangeItem, field(kChangeDue)))
				return false;
			field(kChangeDue) = 0xff;
			return gardenReply(kTakeChange);
		}
		if (_player.get(kRuleBookTaken) & 0x80)
			return say(kNothing, _player.get(kRuleBookTaken));
		if (!_wheel.addItems(_resident, kBookItem, 1))
			return false;
		_player.set(kRuleBookTaken, 0xff);
		field(kReplyTicks) = 20;
		return say(kTakeBook, field(kReplyTicks));
	case kUseCamcorder:
		_player.set(kCamcorderState, 0);
		ram[kFaceItem] = 0;
		field(kFilmTicks) = kActionTicks;
		return true;
	case kUseHelmet:
		if (!(ram[kHelmet] & 0x80))
			return say(kHelmetStuck);
		ram[kHelmet] = 0;
		effect(kHelmetSound);
		return true;
	case kUsePlank:
		if (_audio)
			_audio->playPitchedEffect(kPlankTone, kPlankEffect, 0);
		return true;
	case kTellTime:
		return tellTime();
	case kEatPeach:
		ram[ResidentVideo::kPoseRamp] = 0;
		field(kPeachTicks) = kActionTicks;
		return removeItem();
	case kApplyPerfume:
		return applyPerfume();
	case kLoadGame:
	case kSaveGame:
		slotAction = entry == kLoadGame ? kReadSlot : kWriteSlot;
		return true;
	case kUseRuleBook:
		if (map)
			_message = kPenaltyCard;
		return _video.loseTenMinutes();
	case kAskHat:
		if (due) {
			field(kPaymentPrompt) = field(kSpeechTicks) = 1;
			return true;
		}
		field(kRestPose) = 0;
		return gardenReply(kHatAnswer);
	case kAskWiseMan: {
		if (due) {
			field(kRestPose) = 0;
			return gardenReply(kUnpaid);
		}
		if (field(kRiddle) & 0x80) {
			resetGardenExits();
			_player.set(kPaymentDue, 1);
			field(kPaymentPrompt) = 1;
			field(kRiddle) = _player.stepSeed() & 7;
		}
		const byte riddle = field(kRiddle);
		field(kReplyTicks) = field(kReplyDelay) = field(kRiddleTicks + riddle);
		return say(gardenText(kRiddleHigh, kRiddleLow, riddle), field(kRiddleLow + riddle));
	}
	case kCongratulateWiseMan:
		field(kReplyTicks) = kSpeechLength;
		return say(kPraiseWise, kSpeechLength);
	case kCongratulateHat:
		return gardenReply(kPraiseHat);
	case kOfferValuable: {
		uint16 text = kNoPayment;
		if ((due || nickel) && !removeItem())
			return false;
		if (due) {
			_player.set(kPaymentDue, due - 1);
			text = due > 1 ? uint16(kPayMore) : gardenText(kGiftReplyHigh, kGiftReplyLow, _player.stepSeed() & 3);
		} else if (nickel) {
			text = kNickelReply;
		}
		field(kPaymentPrompt) = _player.get(kPaymentDue);
		if (!field(kPaymentPrompt))
			field(kRestPose) = 0;
		return gardenReply(text);
	}
	case kGiveDollarBill:
		if (!removeItem())
			return false;
		field(kChangeDue) = 4 - due - (nickel ? 1 : 0);
		if (!gardenReply(kBillReply))
			return false;
		_player.set(kPaymentDue, 0);
		field(kPaymentPrompt) = field(kRestPose) = 0;
		return true;
	case kCallHat:
	case kCallWiseMan:
		return gardenReply(entry == kCallHat ? kCallHatReply : kCallWiseReply);
	case kHitHat:
		_player.set(kPaymentDue, due + 1);
		++field(kPaymentPrompt);
		field(kSpeechTicks) = 10;
		return say(kHatHurt, 10);
	case kHitWiseMan:
		field(kReplyTicks) = 25;
		return say(kWiseHurt, 25);
	case kManicureHat:
		return gardenReply(kHatTrim);
	default:
		return false;
	}
}

}
