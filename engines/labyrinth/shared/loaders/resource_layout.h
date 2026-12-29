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

#ifndef LABYRINTH_LAYOUT_H
#define LABYRINTH_LAYOUT_H

#include "labyrinth/shared/slots.h"

namespace Labyrinth {

enum {
	kPrgHeaderSize = 2,
	kMemberNameSize = 2,
	kTextKeyLimit = 0x80,
	kItemCount = 23,
	kMaxItemCount = 8,
	kTitleMulticolorCells = 0x228,
	kPositionMask = 0xffffff,
	kPositionSign = 0x800000,
	kHighByteMask = 0xff00,
	kCardScroll = 0x17,
	kFemalePronoun = 0x13,
	kAddressSpaceSize = 0x10000,
	kNoEntryTile = 0xff,
	kBlankSceneCard = 0xff,
	kLogoBase = 0x4800,
	kLogoBitmapSize = 8000,
	kLogoGroundColor = 9,
	kSoundStopMask = 0xfe,
	kResidentBase = 0x0800,
	kColumnMasks = 0x59a1,
	kRowMasks = 0x59a8,
	kLossMusicBase = 0x7900,
	kLossScore = 0x790d,
	kTownLoadBase = 0x7900,
	kRoomLoadBase = 0x8b00,
	kAvatarLoadBase = 0x7900,
	kActorNames = 0x5969,
	kActorCount = 14,
	kNpcLoadBase = 0xa000,
	kNpcEnd = 0xbc00,
	kMapSuffix = 0x5088,
	kBlockSuffix = 0x508a,
	kGlyphSuffix = 0x508c,
	kRoomSuffix = 0x508e,
	kAvatarFileSuffix = 0x5090,
	kObjectSuffix = 0x5092,
	kNpcFileSuffix = 0x5094,
	kObjectBase = 0xe800,
	kObjectEnd = 0xeb00,
	kRoomBlockBytes = 4096,
	kRoomGlyphBytes = 2048,
	kSlotNameLimit = 10,
	kSlotsLoadBase = 0xbc00,
	kSlotMenuSong = 0xc05f,
	kRelocatedSource = 0x7bf8,
	kRelocatedBase = 0xd000,
	kRelocatedSize = 4096,
	kRelocatedEnd = kRelocatedBase + kRelocatedSize,
	kKeyTableOffset = 0xdcd6 - kRelocatedBase,
	kWordHighOffset = 0x800,
	kWordLowOffset = 0x900,
	kWheelBase = 0x6665,
	kInventoryOffset = 0x6729 - kWheelBase,
	kIntroWheelSize = 0x6742 - kWheelBase,
	kWheelTerminator = 0xfd,
	kVerbColumn = 1,
	kObjectColumn = 16
};

enum SceneId {
	kMovieBeginsScene = 0,
	kEntranceGate = 1,
	kLabyrinthScene = 2,
	kBrickHallway = 3,
	kAlphAndRalph = 4,
	kWallOfHands = 5,
	kStoneCorridor = 6,
	kHedgeMazeSideA = 7,
	kPersecutionOfLudo = 8,
	kWiseMansGarden = 9,
	kHedgeMazeSideB = 10,
	kDoorKnockers = 11,
	kForest = 12,
	kWiseMansGardenReturn = 13,
	kForestReturn = 14,
	kStoneFaces = 15,
	kBogOfEternalStench = 16,
	kBogReturn = 17,
	kGoblinVillage = 18,
	kUndergroundScene = 20,
	kGoblinKingCastle = 21,
	kDoorKnockersReturn = 23,
	kSecretCorridor = 24,
	kUpsideDownRoom = 25,
	kFinalConfrontation = 26
};

enum MapField {
	kBlockName = 0x100,
	kObjectName = 0x102,
	kRoomProgramName = 0x10e,
	kNarrowActors = 0x104,
	kMapShift = 0x105,
	kMulticolorOne = 0x108,
	kMulticolorTwo = 0x109,
	kBandColors = 0x10a,
	kNpcOffsetX = 0x118,
	kNpcOffsetY = 0x119,
	kNpcType = 0x11a,
	kOpeningTiles = 0x11e,
	kClosingTiles = 0x12e,
	kTerrainTypes = 0x13e,
	kMapSize = 510
};

enum CharacterField {
	kFrameHidden = 0x80,
	kFrameTableOffset = 2,
	kFrameTableStride = 0x7f,
	kComponentFrames = 0x100,
	kComponentFrameEnd = 0x1e0,
	kActionStates = 0x200,
	kActionTableSize = 0x50,
	kActionStateEnd = 0x3e0
};

} // namespace Labyrinth

#endif
