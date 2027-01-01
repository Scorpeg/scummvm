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

#ifndef LABYRINTH_SCENE_STATE_H
#define LABYRINTH_SCENE_STATE_H

#include "common/func.h"

#include "labyrinth/shared/input.h"
#include "labyrinth/shared/resources.h"

namespace Labyrinth {

class ScoreOutput;

struct SceneState {
	enum {
		kWorkRamSize = 1024,
		kWorldCenter = 0x8000,
		kEntryTiles = 0x5080,
		kSceneNpc = 0x2c5,
		kItemSettled = 0x0390,
		kSceneIrqMode = 0x0310,
		kPlayfieldHidden = 0x02c4,
		kSceneSetup = 0x0343,
		kMoveTimer = 0x0353,
		kSecondTimer = 0x0373,
		kSeconds = 0x0374,
		kMinutes = 0x0375,
		kHours = 0x0376,
		kPlayerFraction = 0x224,
		kPlayerColumn = 0x228,
		kPathNode = 0x392,
		kPathProgress = 0x396,
		kPathDirection = 0x39a,
		kPathTurn = 0x39e,
		kActorFacing = 0x240,
		kActorInks = 0x0244,
		kActorModes = 0x0248,
		kActorOrder = 0x024c,
		kMovementStep = 0xde,
		kPlayerCell = 0xaf,
		kActorAction = 0x293,
		kNpcIdleAction = 0x34f,
		kRiseLock = 0x3a2,
		kRiseLow = 0x218,
		kRiseHigh = 0x21c,
		kPoseRamp = 0x2b7,
		kDepthMotion = 0x2bb,
		kPoseChanged = 0xae,
		kFirstPart = 0x40b4,
		kLastAction = 0x3416,
		kLastHeading = 0x341c,
		kFrameDelay = 0x30e,
		kPoseSteps = 0x297,
		kIdlePoses = 0x359,
		kSpriteRequest = 0x63,
		kVisibleModes = 0x71,
		kShapeDirty = 0x0250,
		kActorWidthMode = 0x26
	};

	enum {
		kSceneTraits = 0x037e,
		kDepthBands = 0x0387,
		kCameraFollow = 0x0388,
		kRoomStrip = 0x0306,
		kQueuedScene = 0x02c3,
		kViewOrigin = 0x29,
		kCameraSectorX = 0xe0,
		kCameraSectorY = 0xe1,
		kMapColumnMask = 0x5e,
		kMapRowMask = 0x5f,
		kWorldMask = 0x60,
		kActorSpeed = 0x0200,
		kClipDepth = 0x0311,
		kClipColumns = 36
	};

	struct ActorTile {
		byte cell;
		byte tile;
		byte terrain;
	};

	Bytes sceneMap;
	byte blockData[kRoomBlockBytes] = {};
	void pollAppleKey();
	InputState input;
	ScoreOutput *sound = nullptr;
	byte workRam[kWorkRamSize] = {};

	void bindGame(ResidentImage &image, GameState &state) {
		_image = &image;
		_state = &state;
	}

	bool bound() const { return _image && _state; }

	GameState &player() const { return *_state; }

	ResidentImage &image() const { return *_image; }

	byte &residentByte(uint address) { return _image->at(address); }
	bool moveSceneActors(const Common::Functor1<byte, bool> &roomHook);
	void advancePoseRamp(byte actor);
	void advanceDepthMotion(byte actor);
	void advancePlayerRise();
	void advanceItemThrow();
	void advanceHeadThrow(byte step);
	void faceThrownItem();
	void installBlocks(const Bytes &blocks);
	void setSceneGeometry(byte scene);
	byte sceneNpc() const;
	void takeQueuedScene();
	void startFrameDelay(byte frames) { workRam[kFrameDelay] = frames; }

	bool frameDelayDone() const { return workRam[kFrameDelay] == 0; }
	void startRoomDelay(byte groups);
	bool roomDelayDone();
	void startSecondDelay(byte seconds);
	bool secondDelayDone();
	void beginCurtainWait(byte seconds);
	bool curtainWaitDone();
	byte findMapExit() const;
	byte resolveMapExit(byte index);
	bool readActorTerrain(const Common::Functor1<byte, bool> &roomHook, byte actor = 0);
	bool readActorTile(const Common::Functor1<byte, bool> &roomHook, ActorTile &result, byte actor = 0);
	void senseActor(byte actor);
	void touchFloorTile(byte actor, byte tile);
	void changeSceneTile(byte cell, byte tile);
	void saveSceneItems(GameState &state);
	void prepareSlotCopy(GameState &state);
	void loadSceneItems(const GameState &state);
	bool takeMovementTick();
	void captureEntryTiles();
	void advanceItemDepth(byte gravity);
	void tickSceneClock();

private:
	ResidentImage *_image = nullptr;
	GameState *_state = nullptr;
	uint _waitFrame = 0;
	uint _waitPoll = 0;
	uint _waitLimit = 0;
	byte _secondsLeft = 0;
	byte _curtainQueue = 0;
	bool _awaitFireRelease = false;
	void beginGroundMovement();
	void prepareNpcMotion();
	void movePlayer();
	void selectPlayerHeading();
	void advancePlayerDepth(byte action, byte depthOverride);
	byte reachDepthLimit(byte action);
	byte measureWorldGap(byte actor);
	byte measureScreenGap(byte actor);
	void clearActorSpeed(byte actor);
	void chooseTerrainExit();
	void useMapExit(byte index);
	void moveNpc(byte actor, byte direction);
	void checkNarrowTerrain(byte actor);
	byte terrainAt(byte cell);
	void placeThrownItem(byte distance);
};

} // namespace Labyrinth

#endif
