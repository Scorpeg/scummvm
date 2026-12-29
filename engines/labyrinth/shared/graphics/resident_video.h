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

#include "labyrinth/shared/game/scene_state.h"
#include "labyrinth/shared/graphics/timing.h"
#include "labyrinth/shared/resources.h"

namespace Labyrinth {

class ScoreOutput;
class CharacterResource;

struct CpuRegisters {
	byte a;
	byte x;
	byte y;
	byte carry;
	byte zero;
	byte negative;
};

void clearGameZeroPage(byte *memory, CpuRegisters *cpu);
void initResidentState(byte *memory, CpuRegisters *cpu);

enum {
	kSpriteBands = 7,
	kActorSpriteCount = 6,
	kSpriteBlockSize = 64,
	kSpriteRowBytes = 3
};

struct PublishedSprite {
	uint16 x = 0;
	byte ink = 0;
	bool expanded = false;
	bool visible = false;
	byte pointers[kSpriteBands] = {};
};

struct SpritePixels {
	enum { kHeight = 128 };
	uint width;
	byte *rows[kHeight];
	const byte *columns[kHeight];
	byte get(uint x, uint y) const;
	void set(uint x, uint y, byte ink);
};

struct ActorScale {
	uint16 horizontal;
	uint16 vertical;
};

struct AppleSpan {
	enum { kAvatar = 0, kGuard = 3, kItem = 14, kKinds = 15, kVariableInk = 2 };

	byte column;
	byte first;
	byte end;
	byte color;
	byte kind;
	byte ink;
	bool accent;
};

struct ResidentVideo {
	explicit ResidentVideo(SceneState &state) : sceneState(state) {}

	SceneState &sceneState;
	Common::Array<AppleSpan> appleSpans;
	enum { kAppleTopRow = 3, kAppleRows = 16, kAppleStone = 5 };
	struct AppleCell {
		byte glyph;
		byte ink;
		byte paper;
		bool visible;
	} appleCells[kAppleRows * kScreenColumns] = {};
	bool loadAppleBackdrop(const Bytes &overlay, uint src);
	void drawAppleBlock(uint col, uint row, uint width, uint height, byte ink, byte paper, const byte *tiles = nullptr);
	void drawAppleElephant(const byte *tiles);
	Bytes appleObjects;
	struct AppleStrip {
		byte glyphs[kScreenColumns] = {};
		uint16 markers[2] = {};
		bool visible = false;
	} appleStrip;
	byte appleClip[160] = {};
	byte appleKind = 0;
	byte appleInk = 0;
	byte appleItemFrames[2] = {0xff, 0xff};
	bool drawAppleActors(const CharacterResource &avatar, const CharacterResource &npc);
	bool drawAppleItem(byte index);
	void resetAppleClips(byte actor);
	void addAppleSpan(byte column, byte first, byte end, byte token, byte floor);
	bool appleOrigin(byte actor, uint32 &origin) const;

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
		kDoorWidth = 8,
		kElephantWidth = 12,
		kIrqVector = 0xfffe,
		kFrameInterrupt = 0x113a,
		kSpeechActive = 0x674a,
		kSpeechTime = 0x674b,
		kBufferIndices = 0x0254,
		kSpritePointers = 0x40,
		kRedrawStrip = 0x0307,
		kBlockSize = kRoomBlockBytes,
		kGlyphBytes = kRoomGlyphBytes
	};

	byte videoRam[kVideoRamSize] = {};
	byte screen[kScreenPageSize] = {};
	Bytes messageRecord;
	byte cellColors[kScreenPageSize] = {};
	byte border = 0;
	byte background = 0;
	byte textColors[2] = {};
	byte spriteColors[2] = {};
	byte expandX = 0;
	byte expandY = 0;
	byte behindText = 0;
	byte multicolor = 0;

	byte verticalControl = 0;
	byte screenLayout = 0;
	byte enabledSprites = 0;
	uint16 rasterCompare = 0;
	byte vicIrqFlags = 0;
	byte vicIrqMask = 0;
	byte ciaIrqFlags = 0;
	byte ciaVideoPort = 0;
	byte timerControlA = 0;
	byte timerControlB = 0;
	bool irqEnabled = false;
	byte spriteX[8] = {};
	byte spriteY[8] = {};
	byte spriteInk[8] = {};
	byte spriteHighX = 0;
	byte horizontalControl = 0;

	byte playfieldInset() const;
	byte playfieldInk() const;
	void installGlyphs(const Bytes &glyphs);
	void installObjects(const Bytes &objects);
	void beginTownIntro();
	void finishTownIntro();
	void beginSceneEntry();
	void beginSceneBlank();
	bool dispatchRoomWord(Bytes &overlay, byte verb, byte noun, const Common::Functor1<uint16, bool> &handler);
	bool updateRoomBackdrop(const Bytes &overlay, const Common::Functor1<byte, bool> &roomHook);
	bool showEntranceSpeech(const Bytes &overlay, uint16 address, byte margin = 0);
	void clearSpeechRows();
	void updateSpeech();
	void prepareCardField(byte ink);
	bool openSceneCard(byte scene);
	bool openRoomSlots(const class SlotRoster &roster, byte active, bool writing);
	bool openMessageCard(byte card, const Bytes *overlay = nullptr);
	bool beginRoomCard(byte card, bool keepHidden, const Bytes *overlay = nullptr);
	bool beginCustomCard(const Bytes &overlay, uint16 address, bool keepHidden);
	bool roomCardDone();
	bool loseTenMinutes();
	GuardResult checkTerrain(const Common::Functor1<byte, bool> &roomHook, SceneState::ActorTile *result = nullptr);
	GuardResult checkDepth();
	void hideActors() { memset(sceneState.workRam + SceneState::kVisibleModes, 0xff, 4); }
	void clearWheelColors();
	void restoreWheelColors();
	void setSceneActorModes();
	bool placeSceneActors(const Common::Functor1<byte, void> *hook = nullptr);
	void finishSceneEntry();
	ActorScale prepareActorScale(byte actor);
	void beginActorPose(byte actor);
	bool animateSceneActors(const CharacterResource &avatar, const CharacterResource &npc);
	bool drawSceneActors(const CharacterResource &avatar, const CharacterResource &npc);
	bool redrawScene(const CharacterResource &avatar, const CharacterResource &npc);
	bool drawScaledActor(byte actor, const ActorScale &scale, const CharacterResource &avatar, const CharacterResource &npc);
	bool selectActorRedraw(byte actor);
	uint16 scaleDistance(bool vertical, byte index) const;
	void advanceAppleView();
	void positionNarrowActor(byte actor);
	void clipBelowHead(byte actor);
	bool beginTileRedraw(bool &needsClear, const Common::Functor1<byte, void> *hook = nullptr);
	void clearPlayfieldRows();
	void paintRoomFloor(byte ink);
	void highlightCell(uint cell);
	bool highlightRow(uint colors, uint width);
	bool drawDoorRow(uint dest, uint colors, const byte *tiles);
	bool drawElephantRow(uint dest, const byte *tiles);
	void clearTileField();
	void submitTileRedraw();
	void publishPendingActors();
	void finishTileRedraw();
	void resetCamera();
	void placeStripMarkers();
	void updateMapStrip();
	void drawSceneTiles();
	void sortActorSprites(const GameState &state);
	void finishActorSprite(byte actor, const GameState &state, const Bytes &program);
	uint16 irqVector() const;
	void setIrqVector(uint16 handler);
	bool serviceDisplayIrq();
	bool advanceToFrame(uint64 &elapsed, bool &reachedFrame);
	bool advanceRasterCycles(uint64 elapsed);

	bool getSpritePixels(const Bytes &program, byte actor, SpritePixels &pixels);
	static uint sceneCardFrames() { return cyclesToFrames(kSceneCardCycles); }
	void readSprites(PublishedSprite *sprites) const;
	bool prepareDisplay(ResidentImage &image);
	void enableRasterIrq(ResidentImage &image);
	bool selectSpriteBuffer(const Bytes &program, byte actor);

private:
	byte _positionOrder[3] = {0, 1, 2};
	bool _waitingForRelease = false;
	bool _chargeMinutes = false;
	bool animateSceneActor(byte actor, const CharacterResource &avatar, const CharacterResource &npc);
	bool updateComponent(byte actor, byte part, byte action, const CharacterResource &avatar, const CharacterResource &npc);
	bool overrideComponent(byte actor, byte part, byte action, byte &pose);
	bool isActorInView(byte actor) const;
	void queueActorMode(byte actor, const GameState &state, const Bytes &program);
	void updateBandPointers(byte actor, byte group);
	bool drawActorParts(byte actor, const CharacterResource &avatar, const CharacterResource &npc, SpritePixels &pixels);
	bool drawComponentRuns(const Bytes &frame, uint offset, SpritePixels &pixels);
	bool drawActorSpan(SpritePixels &pixels, byte first, byte end, byte token);
	bool restoreRowEntry();
	byte &residentByte(uint address) { return sceneState.residentByte(address); }
	void advanceCamera();
	void scrollCamera();
	void moveCameraAxis(bool vertical);
	void refreshPlayfield();
	void drawTileRow(byte row);
	void drawTileColumn(byte column);
	void paintSceneColors();
	void paintColorBands();
	void tickStripColors();
	void placeStripActor(byte actor);
	bool stripWallBetween(byte column, byte count, int step, bool skipFirst);
	void drawMapStrip();
	void positionAppleActors();
	void positionActors(bool advanceItem = true);
	void positionExtraSprites(bool advanceItem);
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
