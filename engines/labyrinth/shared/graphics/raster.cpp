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

#include "common/endian.h"

#include "labyrinth/shared/game/state.h"
#include "labyrinth/shared/graphics/resident_video.h"
#include "labyrinth/shared/sound.h"

namespace Labyrinth {

namespace {

enum {
	kRasterHighBit = 0x100
};

enum RasterData {
	kCpuPort = 1,
	kBankMirror = 0x61,
	kGameBank = 0x25,
	kRasterSource = 1,
	kPlayfieldScroll = 0x62,
	kSpriteExpansion = 0x64,
	kActorMode = 0x71,
	kTopPointers = 0x7d,
	kSpritePointersOffset = 0x3f8,
	kExtraX = 0xd2,
	kExtraY = 0xd4,
	kExtraPointers = 0xd8,
	kExtraInk = 0xda,
	kFrameTick = 0xdc,
	kExtraHighX = 0xe2,
	kShowPlayfield = 0x02c4,
	kActorX = 0x02cc,
	kActorHighX = 0x02d4,
	kActorInk = 0x02d5,
	kPlayfieldColor = 0x02dd,
	kStripInk = 0x02fb,
	kStripX = 0x02ff,
	kStripHighX = 0x0303,
	kScrollUpdateMask = 0x0304,
	kStripScroll = 0x0305,
	kDisplayTick = 0x030d,
	kPlayfieldLayout = 0x030f,
	kGameTicks = 0x0353,
	kColorMask = 15,
	kTopBand = 0x127c,
	kClearBackground = 0x1773,
	kSwitchToStrip = 0x179c,
	kShowStripSprites = 0x17e9,
	kTopLine = 61,
	kTopSpriteY = 70,
	kClearLine = 207,
	kStripLine = 210,
	kStripSpriteLine = 217,
	kFrameLine = 225,
	kStripSpriteY = 218,
	kBlankSprite = 0xfc,
	kStripSprite = 0xfe,
	kStripLayout = 0x34,
	kStripDisplay = 0x1b
};

static const byte kSpriteSlots[] = {4, 5, 0, 1, 2, 3};

struct SpriteBand {
	uint16 position;
	uint16 narrow;
	uint16 wide;
	byte positionLine;
	byte pointerLine;
	byte spriteY;
	byte bases;
};

const SpriteBand kBands[] = {
	{0x136f, 0x13c8, 0x13e8, 80, 89, 91, 0x81},
	{0x1430, 0x1479, 0x1499, 99, 109, 112, 0x85},
	{0x14d7, 0x1520, 0x1540, 119, 129, 133, 0x89},
	{0x157e, 0x15c7, 0x15e7, 139, 149, 154, 0x8d},
	{0x1625, 0x166e, 0x168e, 159, 169, 175, 0x91},
	{0x16cc, 0x1715, 0x1735, 179, 189, 196, 0x95}};

} // namespace

uint16 ResidentVideo::irqVector() const {
	return READ_LE_UINT16(videoRam + (kIrqVector - kVideoRamBase));
}

void ResidentVideo::setIrqVector(uint16 handler) {
	videoRam[kIrqVector - kVideoRamBase] = byte(handler);
	videoRam[kIrqVector - kVideoRamBase + 1] = handler >> 8;
}

void ResidentVideo::setRasterLine(byte line) {
	rasterCompare = (rasterCompare & kRasterHighBit) | line;
}

void ResidentVideo::startSpriteBands() {
	setRasterLine(kTopLine);
	setIrqVector(kTopBand);
	border = 0;
}

void ResidentVideo::positionSpriteBand(byte y) {
	for (byte slot : kSpriteSlots)
		spriteY[slot] = y;
}

void ResidentVideo::publishPointers(uint base, bool narrow) {
	const uint count = narrow ? 2 : 3;
	for (uint slot = 0; slot < 6; slot += count) {
		byte pointer = sceneState.workRam[base];
		for (uint column = 0; column < count; ++column)
			screen[kSpritePointersOffset + slot + column] = pointer++;
		base += narrow ? 1 : 2;
	}
}

void ResidentVideo::loadTopSprites() {
	auto &ram = sceneState.workRam;
	for (uint i = 0; i < 6; ++i)
		spriteX[i] = ram[kActorX + i];
	spriteHighX = ram[kActorHighX] | ram[kExtraHighX];
	expandX = ram[kSpriteExpansion];
	publishPointers(kTopPointers, ram[SceneState::kActorWidthMode] & 0x80);
	for (uint i = 0; i < 6; ++i)
		spriteInk[i] = ram[kActorInk + i] & kColorMask;
	for (uint i = 0; i < 2; ++i)
		spriteX[6 + i] = ram[kExtraX + i];
	for (uint i = 0; i < 2; ++i)
		spriteY[6 + i] = ram[kExtraY + i];
	for (uint i = 0; i < 2; ++i)
		screen[kSpritePointersOffset + 6 + i] = ram[kExtraPointers + i];
	for (uint i = 0; i < 2; ++i)
		spriteInk[6 + i] = ram[kExtraInk + i] & kColorMask;
	positionSpriteBand(kTopSpriteY);
}

void ResidentVideo::loadStripSprites() {
	auto &ram = sceneState.workRam;
	screen[kSpritePointersOffset] = kStripSprite;
	screen[kSpritePointersOffset + 1] = kStripSprite;
	spriteY[0] = kStripSpriteY;
	spriteY[1] = kStripSpriteY;
	expandX = 0;
	if (ram[kActorMode] & 0x80) {
		spriteX[0] = 0;
		spriteX[1] = 0;
		spriteHighX = ram[kExtraHighX];
	} else {
		spriteX[0] = ram[kStripX];
		spriteX[1] = ram[kStripX + 1];
		spriteHighX = ram[kStripHighX] | ram[kExtraHighX];
	}
	spriteInk[0] = ram[kStripInk] & kColorMask;
	spriteInk[1] = ram[kStripInk + 1] & kColorMask;
}

bool ResidentVideo::serviceDisplayIrq() {
	auto &ram = sceneState.workRam;
	const uint16 handler = irqVector();
	if (handler == kFrameInterrupt) {
		ram[kCpuPort] = kGameBank;
		startSpriteBands();
		vicIrqFlags &= ~kRasterSource;
		ciaIrqFlags = 0;
		horizontalControl = 7;
		++ram[kDisplayTick];
		++ram[kFrameTick];
		--ram[SceneState::kFrameDelay];
		++ram[kGameTicks];
		const bool apple = sceneState.bound() && sceneState.image().appleRules;
		if (!apple)
			sceneState.input.sampleJoystick(ram);
		if (sceneState.bound()) {
			publishPendingActors();
			const bool playfieldActive = !(ram[SceneState::kSceneIrqMode] & 0x80);
			if (playfieldActive) {
				if (!apple && !sceneState.sceneMap.empty()) {
					advanceCamera();
					refreshPlayfield();
				}
				if (!sceneState.image().appleRules)
					sceneState.tickSceneClock();
			}
			if (sceneState.sound)
				sceneState.sound->tickFrame();
			if (playfieldActive) {
				tickStripColors();
			} else if (!(ram[SceneState::kSceneSetup] & 0x80)) {
				if (!apple)
					positionActors();
				ram[kStripHighX] = 0;
				memset(ram + kStripX, 0, 3);
				if (!apple)
					sceneState.input.sampleJoystick(ram);
			}
			if (!apple) {
				const bool scanWhileMoving = !playfieldActive && (ram[SceneState::kSceneSetup] & 0x80);
				sceneState.input.scanKeyboard(ram, sceneState.image(), !ram[kSampledButtons] || scanWhileMoving);
			}
		}
	} else if (handler == kTopBand) {
		ram[kCpuPort] = kGameBank;
		loadTopSprites();
		vicIrqFlags &= ~kRasterSource;
		setRasterLine(kBands[0].positionLine);
		ciaIrqFlags = 0;
		setIrqVector(kBands[0].position);
	} else if (handler == kClearBackground) {
		ram[kCpuPort] = kGameBank;
		background = 0;
		setRasterLine(kStripLine);
		setIrqVector(kSwitchToStrip);
		vicIrqFlags &= ~kRasterSource;
		ciaIrqFlags = 0;
	} else if (handler == kSwitchToStrip) {
		ram[kCpuPort] = kGameBank;
		for (byte slot : kSpriteSlots)
			screen[kSpritePointersOffset + slot] = kBlankSprite;
		if (!(ram[kScrollUpdateMask] & 0x80))
			horizontalControl = ram[kStripScroll];
		screenLayout = kStripLayout;
		verticalControl = kStripDisplay;
		rasterCompare = kStripSpriteLine;
		setIrqVector(kShowStripSprites);
		vicIrqFlags &= ~kRasterSource;
		ciaIrqFlags = 0;
	} else if (handler == kShowStripSprites) {
		ram[kCpuPort] = kGameBank;
		loadStripSprites();
		vicIrqFlags &= ~kRasterSource;
		setRasterLine(kFrameLine);
		ciaIrqFlags = 0;
		setIrqVector(kFrameInterrupt);
	} else if (!serviceSpriteBand(handler)) {
		return false;
	}
	ram[kCpuPort] = ram[kBankMirror];
	return true;
}

bool ResidentVideo::serviceSpriteBand(uint16 handler) {
	auto &ram = sceneState.workRam;
	for (uint i = 0; i < ARRAYSIZE(kBands); ++i) {
		const SpriteBand &band = kBands[i];
		if (handler == band.position) {
			ram[kCpuPort] = kGameBank;
			if (!i && !(ram[kShowPlayfield] & 0x80)) {
				horizontalControl = ram[kPlayfieldScroll];
				screenLayout = ram[kPlayfieldLayout];
			}
			positionSpriteBand(band.spriteY);
			if (!i) {
				vicIrqFlags &= ~kRasterSource;
				setRasterLine(band.pointerLine);
				ciaIrqFlags = 0;
				setIrqVector(ram[SceneState::kActorWidthMode] & 0x80 ? band.narrow : band.wide);
			} else {
				setRasterLine(band.pointerLine);
				setIrqVector(ram[SceneState::kActorWidthMode] & 0x80 ? band.narrow : band.wide);
				vicIrqFlags &= ~kRasterSource;
				ciaIrqFlags = 0;
			}
			return true;
		}
		if (handler == band.narrow || handler == band.wide) {
			publishPointers(band.bases, handler == band.narrow);
			ram[kCpuPort] = kGameBank;
			if (!i && !(ram[kActorMode] & 0x80))
				background = ram[kPlayfieldColor] & kColorMask;
			if (i + 1 < ARRAYSIZE(kBands)) {
				setRasterLine(kBands[i + 1].positionLine);
				setIrqVector(kBands[i + 1].position);
			} else {
				setRasterLine(kClearLine);
				setIrqVector(kClearBackground);
			}
			vicIrqFlags &= ~kRasterSource;
			ciaIrqFlags = 0;
			return true;
		}
	}
	return false;
}

bool ResidentVideo::advanceRasterCycles(uint64 elapsed) {
	bool reachedFrame;
	do {
		if (!advanceToFrame(elapsed, reachedFrame))
			return false;
	} while (elapsed);
	return true;
}

bool ResidentVideo::advanceToFrame(uint64 &elapsed, bool &reachedFrame) {
	reachedFrame = false;
	while (true) {
		const bool enabled = irqEnabled && (vicIrqMask & kRasterSource);
		if (enabled && (vicIrqFlags & kRasterSource)) {
			reachedFrame = irqVector() == kFrameInterrupt;
			if (!serviceDisplayIrq())
				return false;
			if (reachedFrame)
				return true;
		}
		if (!elapsed)
			return true;
		const uint compare = rasterCompare * kNtscLineCycles;
		if (compare >= kNtscFrameCycles || (!enabled && (vicIrqFlags & kRasterSource))) {
			_beamCycle = (_beamCycle + elapsed % kNtscFrameCycles) % kNtscFrameCycles;
			elapsed = 0;
			return true;
		}
		const uint until = compare > _beamCycle ? compare - _beamCycle : kNtscFrameCycles - _beamCycle + compare;
		if (elapsed < until) {
			_beamCycle = (_beamCycle + elapsed) % kNtscFrameCycles;
			elapsed = 0;
			return true;
		}
		elapsed -= until;
		_beamCycle = compare;
		vicIrqFlags |= kRasterSource;
	}
}

} // namespace Labyrinth
