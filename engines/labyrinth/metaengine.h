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

#ifndef LABYRINTH_METAENGINE_H
#define LABYRINTH_METAENGINE_H

#include "backends/keymapper/keymap.h"
#include "engines/advancedDetector.h"

namespace Labyrinth {

enum KeymapGroup {
	kAppleStepsMap,
	kCommandsMap,
	kCurtainMap,
	kEndingMap,
	kInventoryMap,
	kMovementMap,
	kPauseMap,
	kRoomSlotsMap,
	kSlotMusicMap,
	kSlotsMap,
	kSpeakerMap,
	kStoryMap,
	kWordWheelMap,
	kMapCount
};

const char *keymapId(KeymapGroup group);

enum GameAction {
	kSelectSlotOne = 1,
	kSelectSlotTwo,
	kSelectSlotThree,
	kRestartSlotOne,
	kRestartSlotTwo,
	kRestartSlotThree,
	kWheelUp,
	kWheelDown,
	kSwitchWordWheel,
	kWheelClear,
	kWheelAccept,
	kWheelRestart,
	kSkipCurtain,
	kWalkLeft = 15,
	kWalkRight,
	kWalkToBack,
	kWalkToFront,
	kSkipCardOrSpeech,
	kDismissEnding,
	kCancelSlot,
	kToggleSpeaker = 26,
	kPauseSlotMusic,
	kAppleLeft = 29,
	kAppleUp,
	kAppleRight,
	kAppleDown,
	kAppleUpLeft,
	kAppleUpRight,
	kAppleDownLeft,
	kAppleDownRight
};

namespace MSX2 {

enum InputAction {
	kCursorLeft = 1, kCursorRight, kCursorUp, kCursorDown, kSubmit, kChoose, kActionCount
};

} // namespace MSX2

namespace ScriptKey {

enum SaveSlot {
	kSlotOne = 1,
	kSlotTwo,
	kSlotThree,
	kSlotFour
};

enum Code {
	kDownLeft = 1, kDown, kDownRight, kLeft, kCancel, kRight, kUpLeft, kUp, kUpRight,
	kReturn = 13, kPause = 27, kSpace = 32,
	kCursorUp, kCursorRight, kCursorLeft, kCursorDown,
	kStickUp, kStickDown, kStickLeft, kStickRight, kFire, kBack,
	kKeypadZero, kStop, kSkipTitle,
	kFirstShortcut = 0x80, kNextVerb = kFirstShortcut, kNextNoun,
	kPrevVerb = 0x85, kPrevNoun, kLastShortcut = 0x89,
	kPageUp = 0xf2, kPageDown = 0xf8
};

} // namespace ScriptKey

class LabyrinthMetaEngine : public AdvancedMetaEngine<ADGameDescription> {
public:
	const char *getName() const override { return "labyrinth"; }
	const ADExtraGuiOptionsMap *getAdvancedExtraGuiOptions() const override;
	int getAutosaveSlot() const override { return -1; }
	int getMaximumSaveSlot() const override;
#ifdef ENABLE_LABYRINTH_SCRIPTS
	SaveStateList listSaves(const char *target) const override;
#endif
	Common::KeymapArray initKeymaps(const char *target) const override;
	Common::Error createInstance(OSystem *system, Engine **engine, const ADGameDescription *desc) const override;
};

} // namespace Labyrinth

#endif
