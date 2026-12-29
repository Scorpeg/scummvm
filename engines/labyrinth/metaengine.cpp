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

#include "labyrinth/metaengine.h"

#include "backends/keymapper/action.h"
#include "backends/keymapper/keymap.h"

#include "base/plugins.h"

#include "common/config-manager.h"
#include "common/translation.h"

#include "labyrinth/shared/slots.h"
#ifdef ENABLE_LABYRINTH_MAIN
#include "labyrinth/shared/labyrinth.h"
#endif
#ifdef ENABLE_LABYRINTH_MSX
#include "labyrinth/msx/engine.h"
#endif
#ifdef ENABLE_LABYRINTH_SCRIPTS
#include "labyrinth/shared/game/script_engine.h"
#endif

namespace Labyrinth {

const char *keymapId(KeymapGroup group) {
	static const char *const kMapIds[] = {
		"applesteps",
		"commands",
		"curtain",
		"ending",
		"inventory",
		"movement",
		"pause",
		"roomslots",
		"slotmusic",
		"slots",
		"speaker",
		"story",
		"wordwheel",
	};
	static_assert(ARRAYSIZE(kMapIds) == kMapCount, "Missing keymap ID");
	return kMapIds[group];
}

namespace {

Common::Keymap *addGroup(Common::KeymapArray &maps, KeymapGroup group, const Common::U32String &name, bool enabled = false) {
	Common::Keymap *map = new Common::Keymap(Common::Keymap::kKeymapTypeGame, keymapId(group), name);
	map->setPartialMatchAllowed(false);
	map->setEnabled(enabled);
	maps.push_back(map);
	return map;
}

Common::Action *bindAction(Common::Keymap *map, uint code, const char *id, const Common::U32String &name,
		const char *key, const char *alt = nullptr, const char *pad = nullptr, const char *extra = nullptr) {
	Common::Action *action = new Common::Action(id, name);
	action->setCustomEngineActionEvent(code);
	action->addDefaultInputMapping(key);
	if (alt)
		action->addDefaultInputMapping(alt);
	if (pad)
		action->addDefaultInputMapping(pad);
	if (extra)
		action->addDefaultInputMapping(extra);
	map->addAction(action);
	return action;
}

void addMovement(Common::Keymap *map, uint left, uint right, uint up, uint down, bool numbers = false) {
	bindAction(map, left, "LEFT", _("Move left"), "LEFT", "KP4", "JOY_LEFT", numbers ? "4" : nullptr);
	bindAction(map, right, "RIGHT", _("Move right"), "RIGHT", "KP6", "JOY_RIGHT", numbers ? "6" : nullptr);
	bindAction(map, up, "UP", _("Move up"), "UP", "KP8", "JOY_UP", numbers ? "8" : nullptr);
	bindAction(map, down, "DOWN", _("Move down"), "DOWN", "KP2", "JOY_DOWN", numbers ? "2" : nullptr);
}

#if defined(ENABLE_LABYRINTH_MAIN) || defined(ENABLE_LABYRINTH_SCRIPTS)
Common::Keymap *addSlots(Common::KeymapArray &maps, uint first, uint second, uint third) {
	Common::Keymap *map = addGroup(maps, kSlotsMap, _("Game selection"));
	bindAction(map, first, "SLOT1", _("Select slot 1"), "F1", "1", "KP1");
	bindAction(map, second, "SLOT2", _("Select slot 2"), "F3", "2", "KP2");
	bindAction(map, third, "SLOT3", _("Select slot 3"), "F5", "3", "KP3");
	return map;
}
#endif

#if defined(ENABLE_LABYRINTH_MSX) || defined(ENABLE_LABYRINTH_SCRIPTS)
void addNavigation(Common::Keymap *map, uint left, uint right, uint up, uint down, bool numbers = false) {
	bindAction(map, up, "PREVIOUS", _("Previous word"), "UP", "PAGEUP", "JOY_UP", numbers ? "8" : nullptr);
	bindAction(map, down, "NEXT", _("Next word"), "DOWN", "PAGEDOWN", "JOY_DOWN", numbers ? "2" : nullptr);
	bindAction(map, left, "LEFT", _("Previous column"), "LEFT", "KP4", "JOY_LEFT", numbers ? "4" : nullptr);
	bindAction(map, right, "RIGHT", _("Next column"), "RIGHT", "KP6", "JOY_RIGHT", numbers ? "6" : nullptr);
}
#endif

#ifdef ENABLE_LABYRINTH_MAIN
void addWheel(Common::Keymap *map, bool town, bool apple) {
	bindAction(map, kWheelUp, "PREVIOUS", _("Previous word"), "PAGEUP", town ? "UP" : nullptr, town ? "JOY_UP" : nullptr);
	bindAction(map, kWheelDown, "NEXT", _("Next word"), "PAGEDOWN", town ? "DOWN" : nullptr, town ? "JOY_DOWN" : nullptr);
	Common::Action *column = bindAction(map, kSwitchWordWheel, "COLUMN", _("Switch word wheels"), "TAB");
	if (town) {
		column->addDefaultInputMapping("LEFT");
		column->addDefaultInputMapping("RIGHT");
		column->addDefaultInputMapping("SPACE");
		column->addDefaultInputMapping("JOY_LEFT");
		column->addDefaultInputMapping("JOY_RIGHT");
	}
	bindAction(map, kWheelClear, "CLEAR", _("Clear typed prefix"), "BACKSPACE", apple ? "DELETE" : nullptr);
	bindAction(map, kWheelAccept, "ACCEPT", _("Use selected command"), "RETURN", "KP_ENTER", town ? "JOY_A" : "JOY_B");
	bindAction(map, kWheelRestart, "RESTART", _("Restart game"), "S+BACKQUOTE", apple ? "C+r" : nullptr);
}

Common::KeymapArray mainKeymaps(bool apple) {
	Common::KeymapArray maps;

	Common::Keymap *slots = addSlots(maps, kSelectSlotOne, kSelectSlotTwo, kSelectSlotThree);
	bindAction(slots, kRestartSlotOne, "RESET1", _("Restart slot 1"), "S+F1", "S+1");
	bindAction(slots, kRestartSlotTwo, "RESET2", _("Restart slot 2"), "S+F3", "S+2");
	bindAction(slots, kRestartSlotThree, "RESET3", _("Restart slot 3"), "S+F5", "S+3");

	Common::Keymap *cancel = addGroup(maps, kRoomSlotsMap, _("Room save and load"));
	bindAction(cancel, kCancelSlot, "CANCEL", _("Cancel slot selection"), "SPACE", "ESCAPE", "JOY_B");

	addWheel(addGroup(maps, kWordWheelMap, _("Town word wheels")), true, apple);
	addWheel(addGroup(maps, kCommandsMap, _("Room word wheels")), false, apple);

	Common::Keymap *walk = addGroup(maps, kMovementMap, _("Movement"));
	addMovement(walk, kWalkLeft, kWalkRight, kWalkToBack, kWalkToFront);
	bindAction(walk, kSkipCardOrSpeech, "ADVANCE", _("Skip scene card or speech"), "SPACE", "JOY_A");

	Common::Keymap *curtain = addGroup(maps, kCurtainMap, _("Movie transition"));
	bindAction(curtain, kSkipCurtain, "ADVANCE", _("Advance to the movie"), "RETURN", "KP_ENTER", "SPACE", "JOY_A");

	Common::Keymap *ending = addGroup(maps, kEndingMap, _("Game over"));
	bindAction(ending, kDismissEnding, "CONTINUE", _("Return to game selection"), "RETURN", "KP_ENTER", "SPACE", "JOY_A");

	if (apple) {
		Common::Keymap *speaker = addGroup(maps, kSpeakerMap, _("Apple II sound"));
		bindAction(speaker, kToggleSpeaker, "SOUND", _("Toggle sound effects and slot music"), "C+s");

		Common::Keymap *music = addGroup(maps, kSlotMusicMap, _("Apple II slot music"));
		bindAction(music, kPauseSlotMusic, "PAUSE", _("Pause slot music"), "JOY_A", "JOY_B");

		Common::Keymap *steps = addGroup(maps, kAppleStepsMap, _("Apple II single steps"));
		bindAction(steps, kAppleLeft, "LEFT", _("Step left"), "S+j");
		bindAction(steps, kAppleUp, "UP", _("Step up"), "S+i");
		bindAction(steps, kAppleRight, "RIGHT", _("Step right"), "S+l");
		bindAction(steps, kAppleDown, "DOWN", _("Step down"), "S+COMMA");
		bindAction(steps, kAppleUpLeft, "UPLEFT", _("Step up and left"), "S+u");
		bindAction(steps, kAppleUpRight, "UPRIGHT", _("Step up and right"), "S+o");
		bindAction(steps, kAppleDownLeft, "DOWNLEFT", _("Step down and left"), "S+m");
		bindAction(steps, kAppleDownRight, "DOWNRIGHT", _("Step down and right"), "S+PERIOD");
	}

	return maps;
}
#endif

#ifdef ENABLE_LABYRINTH_MSX
Common::KeymapArray msxKeymaps() {
	Common::KeymapArray maps;

	Common::Keymap *walk = addGroup(maps, kMovementMap, _("Movement"), true);
	addMovement(walk, MSX2::kCursorLeft, MSX2::kCursorRight, MSX2::kCursorUp, MSX2::kCursorDown);
	Common::Keymap *wheel = addGroup(maps, kWordWheelMap, _("Word wheels"));
	addNavigation(wheel, MSX2::kCursorLeft, MSX2::kCursorRight, MSX2::kCursorUp, MSX2::kCursorDown);

	bindAction(walk, MSX2::kSubmit, "ACCEPT", _("Use selected command"), "SPACE", "JOY_A");
	bindAction(walk, MSX2::kChoose, "WHEELS", _("Open command wheels"), "RETURN", "KP_ENTER", "JOY_B");
	bindAction(wheel, MSX2::kSubmit, "ACCEPT", _("Use selected command"), "RETURN", "KP_ENTER", "JOY_A", "SPACE");
	bindAction(wheel, MSX2::kChoose, "CANCEL", _("Close word wheels"), "ESCAPE", "BACKSPACE", "JOY_B");

	return maps;
}
#endif

#ifdef ENABLE_LABYRINTH_SCRIPTS
Common::KeymapArray scriptKeymaps() {
	Common::KeymapArray maps;

	Common::Keymap *intro = addGroup(maps, kStoryMap, _("Introduction and ending"));
	bindAction(intro, ScriptKey::kSpace, "ADVANCE", _("Continue"), "RETURN", "KP_ENTER", "SPACE", "JOY_A");

	Common::Keymap *pause = addGroup(maps, kPauseMap, _("Pause"));
	bindAction(pause, ScriptKey::kPause, "PAUSE", _("Pause or resume"), "ESCAPE", "JOY_START");

	Common::Keymap *walk = addGroup(maps, kMovementMap, _("Movement"));
	addMovement(walk, ScriptKey::kStickLeft, ScriptKey::kStickRight, ScriptKey::kStickUp, ScriptKey::kStickDown, true);
	bindAction(walk, ScriptKey::kUpLeft, "UPLEFT", _("Move up-left"), "7", "KP7");
	bindAction(walk, ScriptKey::kUpRight, "UPRIGHT", _("Move up-right"), "9", "KP9");
	bindAction(walk, ScriptKey::kDownLeft, "DOWNLEFT", _("Move down-left"), "1", "KP1");
	bindAction(walk, ScriptKey::kDownRight, "DOWNRIGHT", _("Move down-right"), "3", "KP3");
	bindAction(walk, ScriptKey::kCancel, "STOP", _("Stop moving"), "5", "KP5", "JOY_B");
	bindAction(walk, ScriptKey::kReturn, "WHEELS", _("Open command wheels"), "RETURN", "KP_ENTER", "JOY_A", "BREAK");
	bindAction(walk, ScriptKey::kSpace, "ADVANCE", _("Continue or open command wheels"), "SPACE", "JOY_X");

	Common::Keymap *wheel = addGroup(maps, kWordWheelMap, _("Word wheels"));
	addNavigation(wheel, ScriptKey::kLeft, ScriptKey::kRight, ScriptKey::kUp, ScriptKey::kDown, true);
	bindAction(wheel, ScriptKey::kReturn, "ACCEPT", _("Use selected command"), "RETURN", "KP_ENTER", "JOY_A", "SPACE");
	bindAction(wheel, ScriptKey::kCancel, "CANCEL", _("Cancel command"), "BACKSPACE", "5", "JOY_B", "ESCAPE");

	Common::Keymap *commands = addGroup(maps, kCommandsMap, _("Command shortcuts"));
	bindAction(commands, ScriptKey::kNextVerb, "VERBNEXT", _("Next verb"), "F1", "F3", "F5");
	bindAction(commands, ScriptKey::kNextNoun, "NOUNNEXT", _("Next noun"), "F2", "F4");
	bindAction(commands, ScriptKey::kPrevVerb, "VERBPREV", _("Previous verb"), "S+F1", "S+F3", "S+F5");
	bindAction(commands, ScriptKey::kPrevNoun, "NOUNPREV", _("Previous noun"), "S+F2", "S+F4");

	Common::Keymap *inventory = addGroup(maps, kInventoryMap, _("Inventory"));
	bindAction(inventory, ScriptKey::kUp, "PREVIOUS", _("Previous page"), "UP", "PAGEUP", "JOY_UP", "8");
	bindAction(inventory, ScriptKey::kDown, "NEXT", _("Next page"), "DOWN", "PAGEDOWN", "JOY_DOWN", "2");
	bindAction(inventory, ScriptKey::kReturn, "CLOSE", _("Close inventory"), "RETURN", "SPACE", "JOY_A", "ESCAPE");

	Common::Keymap *slots = addSlots(maps, ScriptKey::kSlotOne, ScriptKey::kSlotTwo, ScriptKey::kSlotThree);
	bindAction(slots, ScriptKey::kSlotFour, "SLOT4", _("Select slot 4"), "F7", "4", "KP4");
	bindAction(slots, ScriptKey::kReturn, "CANCEL", _("Cancel slot selection"), "SPACE", "ESCAPE", "JOY_B", "RETURN");

	return maps;
}
#endif

} // namespace

static const ADExtraGuiOptionsMap kOptions[] = {
#if defined(ENABLE_LABYRINTH_MSX) && !defined(DISABLE_MAME_OPL)
	{GUIO_GAMEOPTIONS1, {_s("MSX-AUDIO"), _s("Enable the optional MSX-AUDIO expansion"), "msx_audio", false, 0, 0}},
#endif
#ifdef ENABLE_LABYRINTH_SCRIPTS
	{GUIO_GAMEOPTIONS2, {_s("X1 Turbo"), _s("Use the X1 Turbo sound timer"), "x1_turbo", false, 0, 0}},
#endif
	AD_EXTRA_GUI_OPTIONS_TERMINATOR
};

#ifdef ENABLE_LABYRINTH_SCRIPTS
static bool usesScripts(Common::Platform platform) {
	return platform == Common::kPlatformPC88 || platform == Common::kPlatformSharpX1;
}

static int slotCount(const char *target) {
	const Common::Platform platform = Common::parsePlatform(ConfMan.get("platform", target));
	return usesScripts(platform) ? (int)Scripts::ScriptSave::kSlotCount : (int)kSlotCount;
}
#endif

const ADExtraGuiOptionsMap *LabyrinthMetaEngine::getAdvancedExtraGuiOptions() const {
	return kOptions;
}

int LabyrinthMetaEngine::getMaximumSaveSlot() const {
#ifdef ENABLE_LABYRINTH_SCRIPTS
	return slotCount(ConfMan.getActiveDomainName().c_str()) - 1;
#else
	return kSlotCount - 1;
#endif
}

#ifdef ENABLE_LABYRINTH_SCRIPTS
SaveStateList LabyrinthMetaEngine::listSaves(const char *target) const {
	SaveStateList saves;
	const int count = slotCount(target);
	for (int slot = 0; slot < count; ++slot) {
		SaveStateDescriptor save = querySaveMetaInfos(target, slot);
		if (save.getSaveSlot() == slot)
			saves.push_back(save);
	}
	return saves;
}
#endif

Common::KeymapArray LabyrinthMetaEngine::initKeymaps(const char *target) const {
	const Common::Platform platform = Common::parsePlatform(ConfMan.get("platform", target));
#ifdef ENABLE_LABYRINTH_SCRIPTS
	if (usesScripts(platform))
		return scriptKeymaps();
#endif
#ifdef ENABLE_LABYRINTH_MSX
	if (platform == Common::kPlatformMSX)
		return msxKeymaps();
#endif
#ifdef ENABLE_LABYRINTH_MAIN
	return mainKeymaps(platform == Common::kPlatformApple2);
#else
	return Common::KeymapArray();
#endif
}

Common::Error LabyrinthMetaEngine::createInstance(OSystem *system, Engine **engine, const ADGameDescription *desc) const {
#ifdef ENABLE_LABYRINTH_SCRIPTS
	if (usesScripts(desc->platform)) {
		*engine = new Scripts::ScriptEngine(system, *desc);
		return Common::kNoError;
	}
#endif
#ifdef ENABLE_LABYRINTH_MSX
	if (desc->platform == Common::kPlatformMSX) {
		*engine = new MSX2::MsxEngine(system, *desc);
		return Common::kNoError;
	}
#endif
#ifdef ENABLE_LABYRINTH_MAIN
	if (desc->platform == Common::kPlatformC64 || desc->platform == Common::kPlatformApple2) {
		*engine = new LabyrinthEngine(system, desc->platform);
		return Common::kNoError;
	}
#endif
	return Common::kUnsupportedGameidError;
}

} // namespace Labyrinth

#if PLUGIN_ENABLED_DYNAMIC(LABYRINTH)
REGISTER_PLUGIN_DYNAMIC(LABYRINTH, PLUGIN_TYPE_ENGINE, Labyrinth::LabyrinthMetaEngine);
#else
REGISTER_PLUGIN_STATIC(LABYRINTH, PLUGIN_TYPE_ENGINE, Labyrinth::LabyrinthMetaEngine);
#endif
