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

#ifndef LABYRINTH_MSX_DISPATCH_H
#define LABYRINTH_MSX_DISPATCH_H

#include "labyrinth/msx/game/clock.h"

namespace Labyrinth {

namespace MSX2 {

class Music;

enum Hall : byte { kCrystalHall, kPeachHall, kGuardHall, kHallCount };

struct CorridorState {
	Hall hall = kCrystalHall;
	byte doors[kHallCount] = {};
	byte entrySide = 0;
	byte doorDepth = 0;
	bool guards = false;
	bool signs = false;
	byte crystal = 0;
	byte peach = 0;
	bool stoneReady = false;
	bool cologneReady = false;
	bool stoneJammed = false;
	bool cologneJammed = false;

	void checkSigns();
};

struct GuardState {
	byte visits = 0;
	byte anger = 0;
	bool sawSigns = false;
};

struct StoneState {
	byte doors[2] = {};
	bool inner = false;
	bool fromRight = false;
	byte pickup[4] = {};
	byte doorOffset = 0;
	bool nearGoblin = false;
	bool sleeping = false;
	bool sleepPose = false;
	bool hasHelmet = false;
	bool fallSound = false;
};

struct HedgeState {
	bool braceletPath = false;
	bool fromRight = false;
	bool cut = false;
	bool skipCutMessage = false;
	byte bracelet = 0;
	byte crystal = 0;
	byte subject = 0;
	byte photo = 0;
	byte lastPursuer = 0;
	byte playerDepth = 0;
	bool upward = false;
};

struct GardenState {
	byte visits = 0;
	byte clue = 0;
	byte previous = 0;
	byte progress = 0;
	byte change = 0;
	bool asked = false;
	bool bookReady = false;
	bool bookTaken = false;
	byte seedLow = 0;
	byte seedHigh = 0;
};

struct MazeState {
	byte entry = 0;
	byte rocks = 0;
	bool firstCut = false;
	bool secondCut = false;
};

struct ForestState {
	byte entry = 0;
	byte exit = 0;
	byte parts = 0;
	byte trade = 0;
	bool alternate = false;
	bool called = false;
	bool pursuing = false;
	bool nearby = false;
	uint16 firey = 0;
};

struct BogState {
	bool visited = false;
	byte stones = 0;
	byte bubble = 0;
	byte bubbleX = 0;
	byte bubbleY = 0;
};

struct KnockerState {
	bool speaking = false;
	byte delay = 0;
	byte line = 0;
};

enum TunnelWood : byte {
	kNoWood, kFallenLog, kCutPlank, kPlankTaken
};

struct VillageState {
	byte seedLow = 0;
	byte seedHigh = 0;
	byte sequence = 0;
};

struct FaceState {
	byte seedLow = 0;
	byte seedHigh = 0;
	byte reply = 0;
	byte delay = 0;
	byte mouth = 0;
	byte section = 0;
	bool secondHall = false;
	bool fromRight = false;
	bool passageOpen = false;
};

struct CastleWindow {
	byte stage = 0;
	bool left = false;
	bool defeated = false;
	bool active = false;
	bool delay = false;
};

struct CastleGuard {
	byte x = 0;
	byte pause = 0;
	byte hits = 0;
	bool left = false;
	bool defeated = false;
};

struct CastleShot {
	byte x = 0;
	byte y = 0;
	byte speed = 0;
	byte cutoff = 0;
	bool descending = false;
	bool helmet = false;
	bool active = false;
	bool throwStone = false;
	bool throwHelmet = false;
};

struct CastleState {
	CastleWindow windows[5];
	CastleGuard guard;
	CastleShot shot;
	byte seedLow = 0;
	byte seedHigh = 0;
	bool thrown = false;
};

struct SecretState {
	byte hall = 0;
	byte section = 0;
	bool fromRight = false;
	bool revealed = false;
	byte boardStep = 0;
	byte keyStep = 0;
};

struct StairState {
	enum { kSegments = 24, kFirstSegment = 4 };
	byte segment = kFirstSegment;
	bool alternate = false;
	bool switched = false;
	byte target = 0;
	byte lastTarget = 0;
	byte minute = 0;
	bool clockStarted = false;
};

struct FinalState {
	byte alternation = 0;
	byte flash = 0;
	bool selected[8] = {};
};

struct RescueEdges {
	enum { kSectionStride = 768, kTileCount = 640, kMargin = kSectionStride - kTileCount };
	byte open[2][kMargin] = {};

	void remember(Bytes tiles);
	bool allows(bool lower, int offset) const;
};

struct MapMarker {
	uint16 address;
	int16 offset;
};

struct MapPosition {
	enum { kHallSections = 3, kStoneSections = 4, kWallSections = 5, kForestSections = 6, kHedgeSections = 6 };

	byte section = 0;
	uint16 player = 0;
	MapMarker log = {};
	MapMarker stone = {};
};

struct Adventure {
	MapPosition map;
	RescueEdges rescueEdges;
	uint16 randomSeed = 0;
	FinalState finale;
	StairState stairs;
	SecretState secret;
	CastleState castle;
	FaceState faces;
	VillageState village;
	bool coinSlotJammed = false;
	KnockerState knockers;
	TunnelWood tunnelWood = kNoWood;
	BogState bog;
	ForestState forest;
	MazeState maze;
	bool rescuedLudo = false;
	GardenState garden;
	HedgeState hedge;
	StoneState stone;
	GuardState guards;
	CorridorState corridors;
	Countdown clock;
	CommandState command;
	byte selector = kOpening;
	byte captureScene = 0;
	byte captureReturn = 0;
	byte slotRequest = 0;
	byte slotReturned = 0;
	byte doorKeyPresent = 1;
	byte ringRemoved = 1;
	byte extraMusic = 0;
	byte jarethCalls = 0;
	bool wearingCologne = false;
	bool hasInventory = false;
	bool logTaken = false;
	bool stoneTaken = false;
	bool greetedHoggle = false;
	bool hitHoggle = false;
	byte hoggleReply = 0;

	byte mixRoomSeed(byte sample);
	void startGame(Pages &pages, Music &music, bool hasFm);
	void reset();
	bool giveItem(byte item, byte amount);
	void enterOuterWall(Bytes room);
};

struct SceneData {
	Bytes room;
	Bytes assets;
};

class SceneRunner {
public:
	virtual ~SceneRunner() {}
	virtual void resetServices() = 0;
	virtual void runScene(Scene scene, const SceneData &data) = 0;
	virtual void runDefeat(Bytes opening, bool timedOut) = 0;
	virtual void runSlotMenu(byte request) = 0;
};

void dispatchScene(const Cartridge &cart, Adventure &game, SceneRunner &runner, bool restored = false);

} // namespace MSX2

} // namespace Labyrinth

#endif
