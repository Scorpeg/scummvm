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

#include "labyrinth/msx/game/dispatch.h"
#include "labyrinth/msx/sound/fm.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kOpeningBank = 17,
	kOpeningBanks = 3,
	kTimedOut = 0xff,
	kSlotReturned = 0xff
};

struct SceneBanks {
	Scene scene;
	byte room;
	byte assets;
};

const SceneBanks kScenes[] = {
	{kOuterWall, 1, 22},
	{kBrickHallway, 2, 21},
	{kAlphAndRalph, 1, 25},
	{kHelpingHands, 1, 20},
	{kStoneCorridor, 3, 23},
	{kFirstHedge, 2, 20},
	{kWiseMansGarden, 4, 21},
	{kLongHedge, 3, 20},
	{kForest, 5, 26},
	{kBogOfEternalStench, 4, 24},
	{kDoorKnockers, 8, 23},
	{kPersecutionOfLudo, 6, 20},
	{kGoblinVillage, 7, 26},
	{kStoneFaces, 8, 22},
	{kGoblinCastle, 9, 31},
	{kUnderground, 11, 25},
	{kSecretCorridor, 9, 22},
	{kUpsideDownRoom, 10, 24},
	{kFinalConfrontation, 8, 21},
	{kCapture, 7, 16}
};

} // namespace

byte Adventure::mixRoomSeed(byte sample) {
	const byte next = garden.seedLow + garden.seedHigh + sample;
	garden.seedLow = garden.seedHigh;
	garden.seedHigh = forest.exit = next;
	return next;
}

void Adventure::startGame(Pages &pages, Music &music, bool hasFm) {
	music.initialize(hasFm);
	extraMusic = music.available() ? 0xff : 0;
	pages.setInk(0);
	pages.clearRoom(0);
	reset();
}

void Adventure::reset() {
	const byte music = extraMusic;
	*this = Adventure();
	extraMusic = music;
}

bool Adventure::giveItem(byte item, byte amount) {
	if (!hasInventory || !item || item > kItemCount || !amount)
		return false;
	byte &count = command.inventory[item - 1];
	if (count > 255 - amount)
		return false;
	count += amount;
	return true;
}

void Adventure::enterOuterWall(Bytes room) {
	if (!hasInventory) {
		hasInventory = true;
		command.loadDefaults(room);
	}
}

void dispatchScene(const Cartridge &cart, Adventure &game, SceneRunner &runner, bool restored) {
	game.slotReturned = restored ? kSlotReturned : 0;
	game.command.repeats = 0;
	if (!game.clock.overrideCode && game.slotRequest) {
		runner.runSlotMenu(game.slotRequest);
		game.slotRequest = 0;
		game.slotReturned = kSlotReturned;
		game.command.repeats = 0;
	}
	if (game.clock.overrideCode) {
		const bool timedOut = game.clock.overrideCode == kTimedOut;
		if (!timedOut)
			game.clock.overrideCode = 0;
		runner.runDefeat(cart.banks(kOpeningBank, kOpeningBanks), timedOut);
		game.reset();
		runner.resetServices();
		return;
	}
	if (game.selector == kOpening || game.selector > kCapture) {
		runner.runScene(kOpening, {cart.banks(kOpeningBank, kOpeningBanks), Bytes()});
		return;
	}
	const SceneBanks &banks = kScenes[game.selector - kOuterWall];
	assert(banks.scene == game.selector);
	runner.runScene(banks.scene, {cart.banks(banks.room), cart.banks(banks.assets)});
	if (banks.scene == kFinalConfrontation) {
		game.reset();
		runner.resetServices();
	}
}

} // namespace MSX2

} // namespace Labyrinth
