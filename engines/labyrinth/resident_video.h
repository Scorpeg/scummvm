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

#ifndef LABYRINTH_VIDEO_H
#define LABYRINTH_VIDEO_H

#include "common/func.h"

#include "labyrinth/input.h"
#include "labyrinth/resources.h"
#include "labyrinth/timing.h"

namespace Labyrinth {

class ScoreOutput;
class Room;
class CharacterResource;

struct CpuRegisters {
	byte a, x, y;
	byte carry, zero, negative;
};

void clearGameZeroPage(byte *memory, CpuRegisters *cpu);
void initResidentState(byte *memory, CpuRegisters *cpu);

struct SpritePixels {
	enum { kHeight = 128 };
	uint width;
	byte *rows[kHeight];
	const byte *columns[kHeight];
	byte get(uint x, uint y) const;
	void set(uint x, uint y, byte ink);
};

struct ActorScale {
	uint16 horizontal, vertical;
};

struct ResidentVideo {
	enum GuardResult {
		kGuardError,
		kRefused,
		kAllowed
	};

	enum {
		kAnswerInk = 3,
		kAnswerCursorInk = 1
	};

	enum {
		kVideoRamBase = 0xe000,
		kVideoRamSize = kAddressSpaceSize - kVideoRamBase,
		kScreenPageSize = 1024,
		kWorkRamSize = 1024,
		kIrqVector = 0xfffe,
		kFrameInterrupt = 0x113a,
		kSceneIrqMode = 0x0310,
		kPlayfieldHidden = 0x02c4,
		kSceneSetup = 0x0343,
		kMoveTimer = 0x0353,
		kSecondTimer = 0x0373,
		kSeconds = 0x0374,
		kMinutes = 0x0375,
		kHours = 0x0376,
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
		kSpeechActive = 0x674a,
		kSpeechTime = 0x674b,
		kLastAction = 0x3416,
		kLastHeading = 0x341c,
		kFrameDelay = 0x30e,
		kPoseSteps = 0x297,
		kIdlePoses = 0x359,
		kSpriteRequest = 0x63,
		kVisibleModes = 0x71,
		kShapeDirty = 0x0250,
		kBufferIndices = 0x0254,
		kSpritePointers = 0x40,
		kActorWidthMode = 0x26
	};

	enum {
		kSceneTraits = 0x037e,
		kDepthBands = 0x0387,
		kCameraFollow = 0x0388,
		kRoomStrip = 0x0306,
		kRedrawStrip = 0x0307,
		kQueuedScene = 0x02c3,
		kViewOrigin = 0x29,
		kCameraSectorX = 0xe0,
		kCameraSectorY = 0xe1,
		kMapColumnMask = 0x5e,
		kMapRowMask = 0x5f,
		kWorldMask = 0x60,
		kActorSpeed = 0x0200,
		kClipDepth = 0x0311,
		kBlockSize = kRoomBlockBytes,
		kGlyphBytes = kRoomGlyphBytes
	};

	Bytes sceneMap;
	byte blockData[kBlockSize] = {};
	InputState input;
	ScoreOutput *sound = nullptr;
	byte workRam[kWorkRamSize] = {};
	byte videoRam[kVideoRamSize] = {};
	byte screen[kScreenPageSize] = {};
	byte cellColors[kScreenPageSize] = {};
	byte border = 0, background = 0, textColors[2] = {}, spriteColors[2] = {};
	byte expandX = 0, expandY = 0, behindText = 0, multicolor = 0;

	byte verticalControl = 0, screenLayout = 0, enabledSprites = 0;
	uint16 rasterCompare = 0;
	byte vicIrqFlags = 0, vicIrqMask = 0, ciaIrqFlags = 0, ciaVideoPort = 0;
	byte timerControlA = 0, timerControlB = 0;
	bool irqEnabled = false;
	byte spriteX[8] = {}, spriteY[8] = {}, spriteInk[8] = {};
	byte spriteHighX = 0, horizontalControl = 0;

	void bindGame(ResidentImage &image, GameState &state) {
		_image = &image;
		_state = &state;
	}
	byte playfieldInset() const;
	byte playfieldInk() const;
	void setSceneGeometry(byte scene);
	bool loadSceneMembers(const Common::Archive &media, Room &room, Bytes &overlay, bool &programChanged);
	bool loadSceneAvatar(const Common::Archive &media, CharacterResource &avatar);
	bool loadSceneNpc(const Common::Archive &media, CharacterResource &body);
	void beginTownIntro();
	void finishTownIntro();
	void beginSceneEntry();
	void takeQueuedScene();
	void startFrameDelay(byte frames) { workRam[kFrameDelay] = frames; }
	bool frameDelayDone() const { return workRam[kFrameDelay] == 0; }
	void startSecondDelay(byte seconds);
	bool secondDelayDone();
	void beginCurtainWait(byte seconds);
	bool curtainWaitDone();
	void beginSceneBlank();
	byte findMapExit() const;
	byte resolveMapExit(byte index);
	bool readActorTerrain(const Common::Functor1<byte, bool> &roomHook, byte actor = 0);
	struct ActorTile {
		byte cell, tile, terrain;
	};
	bool readActorTile(const Common::Functor1<byte, bool> &roomHook, ActorTile &result, byte actor = 0);
	bool dispatchRoomWord(Bytes &overlay, byte verb, byte noun, const Common::Functor1<uint16, bool> &handler);
	bool updateRoomBackdrop(const Bytes &overlay, const Common::Functor1<byte, bool> &roomHook);
	bool showEntranceSpeech(const Bytes &overlay, uint16 address, byte margin = 0);
	void clearSpeechRows();
	void updateSpeech();
	void prepareCardField(byte ink);
	bool renderTextPanel(Bytes &pixels) const;
	void clearSceneMembers();
	bool openSceneCard(byte scene);
	bool openRoomSlots(const class SlotRoster &roster, byte active, bool writing);
	bool openMessageCard(byte card, const Bytes *overlay = nullptr);
	bool beginRoomCard(byte card, bool keepHidden, const Bytes *overlay = nullptr);
	bool beginCustomCard(const Bytes &overlay, uint16 address, bool keepHidden);
	bool roomCardDone();
	bool loseTenMinutes();
	GuardResult checkTerrain(const Common::Functor1<byte, bool> &roomHook, ActorTile *result = nullptr);
	GuardResult checkDepth();
	void hideActors() { memset(workRam + kVisibleModes, 0xff, 4); }
	bool renderCardField(Bytes &pixels) const;
	void clearWheelColors();
	void restoreWheelColors();
	void setSceneActorModes();
	bool placeSceneActors(const Common::Functor1<byte, void> *hook = nullptr);
	void finishSceneEntry();
	ActorScale prepareActorScale(byte actor);
	void beginActorPose(byte actor);
	bool moveSceneActors(const Common::Functor1<byte, bool> &roomHook, const CharacterResource &avatar, const CharacterResource &npc);
	void senseActor(byte actor);
	bool animateSceneActors(const CharacterResource &avatar, const CharacterResource &npc);
	bool drawSceneActors(const CharacterResource &avatar, const CharacterResource &npc);
	bool redrawScene(const CharacterResource &avatar, const CharacterResource &npc);
	bool drawScaledActor(byte actor, const ActorScale &scale, const CharacterResource &avatar, const CharacterResource &npc);
	bool selectActorRedraw(byte actor);
	uint16 scaleDistance(bool vertical, byte index) const;
	void positionNarrowActor(byte actor);
	void clipBelowHead(byte actor);
	void changeSceneTile(byte cell, byte tile);
	bool beginTileRedraw(bool &needsClear, const Common::Functor1<byte, void> *hook = nullptr);
	void clearPlayfieldRows();
	void clearTileField();
	void submitTileRedraw();
	void publishPendingActors();
	void finishTileRedraw();
	void resetCamera();
	void drawSceneTiles();
	void saveSceneItems(GameState &state);
	void loadSceneItems(const GameState &state);
	void sortActorSprites(const GameState &state);
	void finishActorSprite(byte actor, const GameState &state, const Bytes &program);
	bool takeMovementTick();
	uint16 irqVector() const;
	void setIrqVector(uint16 handler);
	bool serviceDisplayIrq();
	bool advanceToFrame(uint64 &elapsed, bool &reachedFrame);
	bool advanceRasterCycles(uint64 elapsed);

	bool getSpritePixels(const Bytes &program, byte actor, SpritePixels &pixels);
	void drawPublishedActors(Bytes &pixels) const;
	bool prepareDisplay(ResidentImage &image);
	void enableRasterIrq(ResidentImage &image);
	bool selectSpriteBuffer(const Bytes &program, byte actor);

private:
	byte _positionOrder[3] = {0, 1, 2};
	bool _waitingForRelease = false;
	bool _chargeMinutes = false;
	ResidentImage *_image = nullptr;
	GameState *_state = nullptr;
	void beginGroundMovement();
	void prepareNpcMotion();
	void movePlayer();
	void selectPlayerHeading();
	void advancePlayerDepth(byte action, byte depthOverride);
	byte reachDepthLimit(byte action);
	byte measureWorldGap(byte actor);
	byte measureScreenGap(byte actor);
	void clearActorSpeed(byte actor);
	void advancePoseRamp(byte actor);
	void advanceDepthMotion(byte actor);
	void advancePlayerRise();
	void advanceItemThrow();
	void advanceHeadThrow(byte step);
	void faceThrownItem();
	void chooseTerrainExit();
	void useMapExit(byte index);
	void moveNpc(byte actor, byte direction);
	void checkNarrowTerrain(byte actor);
	void touchFloorTile(byte actor, byte tile);
	byte terrainAt(byte cell);
	void placeThrownItem(byte distance);
	bool animateSceneActor(byte actor, const CharacterResource &avatar, const CharacterResource &npc);
	bool updateComponent(byte actor, byte part, byte action, const CharacterResource &avatar, const CharacterResource &npc);
	bool overrideComponent(byte actor, byte part, byte action, byte &pose);
	void captureEntryTiles();
	bool isActorInView(byte actor) const;
	void queueActorMode(byte actor, const GameState &state, const Bytes &program);
	void updateBandPointers(byte actor, byte group);
	bool drawActorParts(byte actor, const CharacterResource &avatar, const CharacterResource &npc, SpritePixels &pixels);
	bool drawComponentRuns(const Bytes &frame, uint offset, SpritePixels &pixels);
	bool drawActorSpan(SpritePixels &pixels, byte first, byte end, byte token);
	bool restoreRowEntry();
	byte &residentByte(uint address) { return _image->program[address - kResidentBase]; }
	void advanceCamera();
	void scrollCamera();
	void moveCameraAxis(bool vertical);
	void refreshPlayfield();
	void drawTileRow(byte row);
	void drawTileColumn(byte column);
	void paintSceneColors();
	void paintColorBands();
	void tickStripColors();
	void updateMapStrip();
	void placeStripActor(byte actor);
	bool stripWallBetween(byte column, byte count, int step, bool skipFirst);
	void drawMapStrip();
	void positionActors();
	void positionExtraSprites();
	void advanceItemDepth(byte gravity);
	void tickSceneClock();
	byte _secondsLeft = 0, _curtainQueue = 0;
	bool _awaitFireRelease = false;
	uint _beamCycle = kResidentEntryPhase;
	void publishPointers(uint base, bool narrow);
	void positionSpriteBand(byte y);
	void loadTopSprites();
	void loadStripSprites();
	void startSpriteBands();
	void setRasterLine(byte line);
	bool serviceSpriteBand(uint16 handler);
	bool initSpriteBuffers(const Bytes &program);
	void initScreenColors();
	void clearSpriteRows(uint base);
};

} // namespace Labyrinth

#endif
