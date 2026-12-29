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

#ifndef LABYRINTH_ROOM_SCRIPT_H
#define LABYRINTH_ROOM_SCRIPT_H

#include "labyrinth/shared/game/state.h"
#include "labyrinth/shared/game/wheel.h"
#include "labyrinth/shared/graphics/resident_video.h"

namespace Labyrinth {

class RoomScript {
public:
	enum SlotAction {
		kNoSlot,
		kReadSlot,
		kWriteSlot,
		kRestartSlot
	};

	RoomScript(GameState &player, ResidentImage &resident, ResidentVideo &video, ScoreOutput *audio)
		: _player(player), _resident(resident), _video(video), _sceneState(video.sceneState), _audio(audio) {}
	SlotAction slotAction = kNoSlot;
	static bool supportsOverlay(byte suffix);
	bool bindOverlay(byte suffix, Bytes &overlay);
	bool update();
	bool runRoomMotionHook(byte vector);
	byte npcDistance() const;
	bool command(byte verb, byte noun);
	bool readKey(byte code);
	const WordWheels &wheel() const { return _wheel; }
	bool cardVisible() const { return _message != 0; }
	bool endingPeachCard() const { return _message == kHourLostCard || _message == kSceneExitCard; }
	bool advanceCard();
	bool finishUpdate();
	bool ready() const { return !_entryWords && !_record.empty(); }
	bool terrainHook(byte vector);
	void randomizeGoblin();
	bool takeItem();
	void setGoblinCapture(bool enabled) { _goblinCapture = enabled; }
	bool giveItem(byte item, byte amount) {
		return ready() && item && item <= kItemCount && amount && amount <= kMaxItemCount + 1 &&
			_wheel.addItems(_resident, item, amount);
	}
	bool waitingForFall() const { return _waitingForFall; }
	bool waitingForClock() const { return _waitingForClock; }
	void placePathActors(byte) { runRoomMotionHook(4); }
	bool waitingForTunnel() const { return _tunnel != kNoTunnel; }
	bool advanceTunnel();
	bool waitingForRescue() const { return _rescuing; }
	void finishRescue();
	void reset() {
		_rescuing = false;
		_waitingForFall = false;
		_waitingForClock = false;
		_tunnel = kNoTunnel;
		_overlay = nullptr;
		_handlers = nullptr;
		_entryWords = false;
		if (!_resident.appleRules || _player.currentScene < kLabyrinthScene)
			_record.clear();
		_bogCard = 0;
		_message = 0;
		slotAction = kNoSlot;
	}

private:
	enum {
		kHearingRange = 37,
		kAppleSpeechRange = 30,
		kLabyrinthEnd = 0x98d0,
		kBrickHallwayEnd = 0x9e7e,
		kAlphAndRalphEnd = 0x9f93,
		kWallOfHandsEnd = 0x9ef9,
		kCorridorEnd = 0x9f6d,
		kHedgeMazeEnd = 0x9dbc,
		kGardenEnd = 0x9eda,
		kOuterHedgeEnd = 0x9c0d,
		kKnockerEnd = 0x9d96,
		kForestEnd = 0x9bef,
		kVillageEnd = 0x9c43,
		kUndergroundEnd = 0x9a03,
		kCastleEnd = 0x9fd0,
		kFinalEnd = 0x93b7,
		kUpsideEnd = 0x9890,
		kSecretEnd = 0x97fe,
		kBogEnd = 0x9fe1,
		kStoneFacesEnd = 0x9d1a,
		kRescueEnd = 0x9c8d
	};

	struct RoomHandlers {
		byte suffix;
		uint16 end;
		bool (RoomScript::*update)();
		bool (RoomScript::*finish)();
		bool (RoomScript::*command)(uint16);
		bool (RoomScript::*terrain)(byte);
		void (RoomScript::*place)();
	};

	static const RoomHandlers *findRoom(byte suffix);
	const RoomHandlers *_handlers = nullptr;

	enum TunnelPhase {
		kNoTunnel,
		kSafeExit,
		kFalling,
		kSilence,
		kLastWords
	};
	TunnelPhase _tunnel = kNoTunnel;
	void resetGardenExits();
	void advanceRiddle();
	bool gardenReply(uint16 text);
	uint16 gardenText(uint16 high, uint16 low, byte index);
	bool updateGarden();
	bool finishGardenTick();
	bool gardenCommand(uint16 entry);
	bool moveLudo();
	void moveRock();
	void setLudoPose();
	bool warnAboutScent();
	bool ludoReply(uint16 text, byte ticks);
	bool cutHedgeDoor(bool cut);
	bool trimOuterHedge();
	bool startHedgeTrim(byte action);
	bool updateOuterHedge();
	bool finishOuterHedgeTick();
	bool outerHedgeCommand(uint16 entry);
	bool queueKnocker(bool right, uint16 text, byte ticks);
	bool advanceArgument();
	bool changeKnockerDoor(byte tile, byte cell, bool open);
	bool updateKnocker();
	bool finishKnockerTick();
	bool knockerCommand(uint16 entry);
	bool fireyReply(uint16 text, byte ticks);
	bool moveFirey();
	bool danceFirey();
	void cycleFireyPose();
	bool callFirey();
	bool takeFireyPart();
	bool advanceHeadThrow();
	bool scoutForestExit();
	bool reportForestExit(byte scene);
	bool initStoneFaces();
	bool warnPlayer();
	bool offerHint();
	bool advanceHint();
	bool updateStoneFaces();
	bool finishFaceTick();
	bool stoneFaceCommand(uint16 entry);
	bool updateForest();
	bool finishForestTick();
	bool forestCommand(uint16 entry);
	bool updateRescue();
	bool finishRescueTick();
	bool rescueCommand(uint16 entry);
	bool rescueTerrain(byte vector);
	void moveRescueGuard(byte guard);
	void steerRescueGuard(byte guard);
	bool guardReply(uint16 text);
	bool nearLudo();
	bool updateHedgeMaze();
	bool finishHedgeTick();
	bool hedgeCommand(uint16 entry);
	bool hedgeTerrain(byte vector);
	bool inspectHedgeDoor(bool cut);
	bool startTrimming(byte action);
	bool advanceTrimming();
	bool takeHedgeItem();
	bool offerHedgeGift(uint16 entry);
	bool addressHedgeGoblin(uint16 entry);
	bool provokeHedgeGoblin(bool insult);
	bool updateCorridor();
	bool finishCorridorTick();
	bool corridorCommand(uint16 entry);
	bool corridorTerrain(byte vector);
	bool corridorDoor(bool open);
	bool drawCorridorExit(bool elephant);
	bool takeCorridorItem();
	byte &goblinField(uint offset);
	bool updateHands();
	bool finishHandsTick();
	bool handsCommand(uint16 entry);
	bool touchHands(byte vector);
	void animateHands();
	byte turnHand(byte pose);
	byte handMargin();
	bool handsReply(uint16 text);
	bool congratulateHands();
	bool provokeHands();
	bool askHands();
	bool trimHands(uint16 entry);
	bool updateGuards();
	bool finishGuardTick();
	bool initGuards();
	void animateGuard();
	void setSpeaker(byte guard);
	bool guardSpeech(uint16 text);
	bool guardCommand(uint16 entry);
	bool talkToGuard(uint16 entry, byte guard);
	bool askGuard();
	bool guardShears(uint16 entry);
	bool guardDoor(uint16 entry);
	enum MessageCard {
		kDidymusCard = 0xfd,
		kLanceCard = 0xfc,
		kLudoCard = 0xff,
		kFinalCard = 0xfa,
		kFallCard = 0xf9,
		kWaitForScore = 0xf8,
		kCrystalCard = 0xfb,
		kRockCard = 0xfe,
		kPenaltyCard = 0x35,
		kTunnelCard = 0xbd,
		kPeachCard = 0xbb,
		kHourLostCard = 0x39,
		kHourLostExitCard = 0xb9,
		kSceneExitCard = 0x3c
	};

	GameState &_player;
	ResidentImage &_resident;
	ResidentVideo &_video;
	SceneState &_sceneState;
	ScoreOutput *_audio;
	Bytes *_overlay = nullptr;
	bool _entryWords = false;
	Bytes _record;
	byte _message = 0;
	bool showCard(byte message);
	WordWheels _wheel;
	byte &field(uint address);
	bool openWheel();
	void selectGuard();
	void moveHands();
	void placeKnocker();
	void placeStoneFace();
	byte _bogCard = 0;
	bool bogReply(uint16 text, byte ticks);
	void weighRocks();
	void checkPerfume();
	void checkLudoScent();
	bool _waitingForClock = false;
	void movePathActors();
	void movePathActor(byte actor);
	byte pathSurface(byte node, byte surface, byte travel);
	void placePathActor(byte actor, byte travel, bool moving);
	void checkPathHit();
	bool _waitingForFall = false;
	bool initFinal();
	bool restoreCastleWheel();
	void playFinalStep();
	void checkLedge();
	void updateElephants();
	bool updateFinal();
	bool finishFinalTick();
	bool advanceFinalCard();
	void startReaction(byte sound);
	bool finalCommand(uint16 entry);

	bool initUpside();
	bool updateUpside();
	bool finishUpsideTick();
	void playPathSteps();
	bool throwPathItem(byte mode, byte sound);
	bool upsideCommand(uint16 entry);
	bool initSecret();
	bool updateSecret();
	bool finishSecretTick();
	bool atPianoGap() const;
	bool hitWall();
	void playPlank();
	bool insertPlank();
	bool insertKey();
	bool secretCommand(uint16 entry);
	bool castleTerrain(byte vector);
	bool initCastle();
	void playCastleSteps();
	void setGuardRoute(byte route);
	void reversePatrol();
	void moveCastleGuards();
	void hitCastleTarget();
	void rollCastleRocks();
	bool advanceCastleLudo();
	bool updateCastle();
	bool finishCastleTick();
	bool finishCastleFilm();
	bool nearCastleDoor() const;
	bool nearCastleLatch() const;
	bool castleReply(uint16 text, byte ticks = 0);
	bool takeCastleRocks();
	bool throwCastleItem(uint16 entry);
	bool castleCommand(uint16 entry);
	bool undergroundTerrain(byte vector);
	bool updateUnderground();
	bool finishUnderground();
	bool undergroundCommand(uint16 entry);
	bool moveSlasher();
	byte clearSlasherTile(byte cell);
	bool villageTerrain(byte vector);
	void drawPitElephant();
	void steerVillageGuard(byte guard);
	void moveVillageGuard(byte guard);
	bool updateVillage();
	bool finishVillageTick();
	bool villageReply(uint16 text);
	bool villageCommand(uint16 entry);
	bool initBog();
	void placeBogPlayer();
	void advanceSplash();
	void playBogSteps();
	void collapseBridge();
	bool setBogInk(byte ink, uint16 text);
	bool loseBogScent(uint16 text);
	bool enterBog();
	bool reactDidymus(byte reaction);
	void idleDidymus();
	bool animateDidymus();
	bool callBogRocks();
	bool advanceRockCall();
	bool moveBogLudo();
	bool updateBog();
	bool finishBogTick();
	bool resumeDidymus(bool struck);
	bool finishBogCrossing();
	bool dropBogItem();
	bool bogCommand(uint16 entry);
	bool updateLabyrinth();
	bool finishLabyrinthTick();
	bool labyrinthCommand(uint16 entry);
	bool updatePitTerrain(byte vector);
	bool say(uint16 address, byte margin = 5);
	byte actorSpeechRange() const { return _resident.appleRules ? kAppleSpeechRange : kHearingRange; }
	bool sayOutOfRange(byte range);
	bool withinRange(byte range) const;
	bool acceptGift(uint16 text, byte margin);
	bool removeItem();
	bool removeItemAt(byte item);
	bool collectItem(byte replacement);
	bool grantItem(byte item);
	bool _goblinCapture = true;
	bool _rescuing = false;
	bool updateGoblins();
	bool finishGoblinTick();
	void moveGoblin();
	void steerGoblin();
	void selectGoblin(byte kind);
	void playGoblinSteps();
	bool goblinCommand(uint16 entry);
	bool insertCoin(bool jam);
	bool useShears(bool cut);
	bool operateDoor(bool open);
	bool speakPassword(uint16 refusal, uint16 later, uint16 release);
	bool offerGift(uint16 entry);
	bool talkToGoblin(uint16 entry);
	bool hitGoblin(bool insult);
	bool takeGoblinItem();
	byte frontActorX() const;
	bool applyPerfume();
	bool tellTime();
	bool showItemCard(byte item);
	void effect(byte sound);
};

} // namespace Labyrinth

#endif
