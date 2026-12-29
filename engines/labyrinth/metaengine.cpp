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

#include "backends/keymapper/action.h"
#include "backends/keymapper/keymap.h"

#include "base/plugins.h"

#include "common/config-manager.h"
#include "common/translation.h"

#include "engines/advancedDetector.h"

#include "labyrinth/shared/slots.h"
#ifdef ENABLE_LABYRINTH_MAIN
#include "labyrinth/shared/labyrinth.h"
#endif
#ifdef ENABLE_LABYRINTH_MSX
#include "labyrinth/msx/engine.h"
#include "labyrinth/msx/game/input.h"
#endif
#ifdef ENABLE_LABYRINTH_SCRIPTS
#include "labyrinth/shared/game/script_engine.h"
#endif

namespace Labyrinth {

#ifdef ENABLE_LABYRINTH_MAIN
namespace {

static const char *const kSlotActions[] = {"SLOT1", "SLOT2", "SLOT3", "RESET1", "RESET2", "RESET3"};

static const char *const kSlotKeys[] = {"F1", "F3", "F5", "S+F1", "S+F3", "S+F5"};

static const char *const kSlotNumbers[] = {"1", "2", "3", "S+1", "S+2", "S+3"};

static const char *const kWheelIds[] = {"PREVIOUS", "NEXT", "COLUMN", "CLEAR", "ACCEPT", "RESTART"};

static const char *const kWheelKeys[] = {"UP", "DOWN", "RIGHT", "BACKSPACE", "RETURN", "S+BACKQUOTE"};

static const char *const kDirections[] = {"JOY_UP", "JOY_DOWN", "JOY_LEFT", "JOY_RIGHT"};

static const char *const kStickIds[] = {"UP", "DOWN", "LEFT", "RIGHT"};

static const char *const kGateIds[] = {"LEFT", "RIGHT", "AWAY", "NEAR", "FIRE"};

static const char *const kGateKeys[] = {"LEFT", "RIGHT", "UP", "DOWN", "SPACE"};

static const char *const kGateJoystickButtons[] = {"JOY_LEFT", "JOY_RIGHT", "JOY_UP", "JOY_DOWN", "JOY_A"};

static const char *const kAppleMoveKeys[] = {"S+j", "S+i", "S+l", "S+COMMA", "S+u", "S+o", "S+m", "S+PERIOD"};
static const char *const kAppleMoveIds[] = {"LEFT", "UP", "RIGHT", "DOWN", "UPLEFT", "UPRIGHT", "DOWNLEFT", "DOWNRIGHT"};

static const char *const kRoomKeys[] = {"PAGEUP", "PAGEDOWN", "TAB", "BACKSPACE", "RETURN", "S+BACKQUOTE"};

static const char *const kShiftableKeys[] = {"RETURN", "KP_ENTER", "BACKSPACE", "SPACE", "LEFT", "RIGHT",
											 "UP", "DOWN", "F1", "F3", "F5", "COMMA"};

static const char *const kRestartKeys[] = {
	"RETURN", "KP_ENTER", "BACKSPACE", "DELETE", "SPACE", "LEFT", "RIGHT", "UP", "DOWN",
	"S+RETURN", "S+KP_ENTER", "S+BACKSPACE", "S+DELETE", "S+SPACE", "S+LEFT", "S+RIGHT", "S+UP", "S+DOWN",
	"COMMA", "PERIOD", "BACKQUOTE", "S+SLASH", "S+1", "S+2", "S+3", "C+r"
};

static const char *const kSingleBindings[] = {"PERIOD", "S+SLASH", "S+F7", "S+BACKQUOTE"};

} // namespace

#endif

#ifdef ENABLE_LABYRINTH_MSX
static Common::KeymapArray msxKeymaps() {
	Common::Keymap *map = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "labyrinth", _("Labyrinth"));
	const Common::U32String names[] = {
		_("Move left"), _("Move right"), _("Move up"), _("Move down"), _("Execute command"), _("Open or close word wheels")
	};
	const char *const keys[] = {"LEFT", "RIGHT", "UP", "DOWN", "SPACE", "RETURN"};
	const char *const buttons[] = {"JOY_LEFT", "JOY_RIGHT", "JOY_UP", "JOY_DOWN", "JOY_A", "JOY_B"};
	for (uint i = 0; i < ARRAYSIZE(names); ++i) {
		Common::Action *key = new Common::Action(keys[i], names[i]);
		key->setCustomEngineActionEvent(MSX2::kCursorLeft + i);
		key->addDefaultInputMapping(keys[i]);
		if (MSX2::kCursorLeft + i == MSX2::kChoose)
			key->addDefaultInputMapping("KP_ENTER");
		map->addAction(key);
		Common::Action *button = new Common::Action(buttons[i], Common::U32String::format(_("Gamepad: %S"), names[i].c_str()));
		button->setCustomEngineActionEvent(MSX2::kPadLeft + i);
		button->addDefaultInputMapping(buttons[i]);
		map->addAction(button);
	}
	Common::KeymapArray maps;
	maps.push_back(map);
	return maps;
}

#endif

static const ADExtraGuiOptionsMap kOptions[] = {
#if defined(ENABLE_LABYRINTH_MSX) && !defined(DISABLE_MAME_OPL)
	{GUIO_GAMEOPTIONS1, {_s("MSX-AUDIO"), _s("Enable the optional MSX-AUDIO expansion"), "msx_audio", false, 0, 0}},
#endif
#ifdef ENABLE_LABYRINTH_SCRIPTS
	{GUIO_GAMEOPTIONS2, {_s("X1 Turbo"), _s("Use the X1 Turbo sound timer"), "x1_turbo", false, 0, 0}},
#endif
	AD_EXTRA_GUI_OPTIONS_TERMINATOR
};

class LabyrinthMetaEngine : public AdvancedMetaEngine<ADGameDescription> {
#ifdef ENABLE_LABYRINTH_SCRIPTS
	static bool usesScripts(Common::Platform platform) {
		return platform == Common::kPlatformPC88 || platform == Common::kPlatformSharpX1;
	}

	static int slotCount(const char *target) {
		return usesScripts(Common::parsePlatform(ConfMan.get("platform", target))) ? (int)Scripts::ScriptSave::kSlotCount : (int)kSlotCount;
	}
#endif

public:
	const ADExtraGuiOptionsMap *getAdvancedExtraGuiOptions() const override { return kOptions; }
	int getMaximumSaveSlot() const override {
#ifdef ENABLE_LABYRINTH_SCRIPTS
		return slotCount(ConfMan.getActiveDomainName().c_str()) - 1;
#else
		return kSlotCount - 1;
#endif
	}
#ifdef ENABLE_LABYRINTH_SCRIPTS
	SaveStateList listSaves(const char *target) const override {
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
	int getAutosaveSlot() const override { return -1; }
	const char *getName() const override { return "labyrinth"; }

	Common::KeymapArray initKeymaps(const char *target) const override {
#ifdef ENABLE_LABYRINTH_SCRIPTS
		const Common::Platform platform = Common::parsePlatform(ConfMan.get("platform", target));
		if (usesScripts(platform))
			return Scripts::ScriptInput::keymaps(platform == Common::kPlatformSharpX1);
#endif
#ifdef ENABLE_LABYRINTH_MSX
		if (Common::parsePlatform(ConfMan.get("platform", target)) == Common::kPlatformMSX)
			return msxKeymaps();
#endif
#ifdef ENABLE_LABYRINTH_MAIN

		Common::Keymap *map = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "labyrinth", _("Labyrinth"));
		const Common::U32String slotNames[] = {_("Select slot 1"), _("Select slot 2"), _("Select slot 3"),
											   _("Restart slot 1"), _("Restart slot 2"), _("Restart slot 3")};
		for (uint i = 0; i < 6; ++i) {
			Common::Action *action = new Common::Action(kSlotActions[i], slotNames[i]);
			action->setCustomEngineActionEvent(kSelectSlotOne + i);
			action->addDefaultInputMapping(kSlotKeys[i]);
			action->addDefaultInputMapping(kSlotNumbers[i]);
			map->addAction(action);
		}

		const bool apple = Common::parsePlatform(ConfMan.get("platform", target)) == Common::kPlatformApple2;
		Common::Keymap *wheel = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "wordwheel", _("Word wheels"));
		const Common::U32String wheelNames[] = {_("Previous word"), _("Next word"), _("Switch word wheels"),
												_("Clear typed prefix"), _("Use selected command"), _("Restart game")};
		for (uint i = 0; i < ARRAYSIZE(kWheelIds); ++i) {
			Common::Action *action = new Common::Action(kWheelIds[i], wheelNames[i]);
			action->setCustomEngineActionEvent(kWheelUp + i);
			action->addDefaultInputMapping(kWheelKeys[i]);
			if (i == kSwitchWordWheel - kWheelUp) {
				action->addDefaultInputMapping("LEFT");
				action->addDefaultInputMapping("SPACE");
			}
			if (apple && i == kWheelClear - kWheelUp)
				action->addDefaultInputMapping("DELETE");
			if (apple && i == kWheelAccept - kWheelUp)
				action->addDefaultInputMapping("KP_ENTER");
			wheel->addAction(action);
		}
		wheel->setEnabled(false);

		Common::Keymap *curtain = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "curtain", _("Movie transition"));
		Common::Action *skip = new Common::Action("ADVANCE", _("Advance to the movie"));
		skip->setCustomEngineActionEvent(kSkipCurtain);
		bindContinueKeys(skip);
		curtain->addAction(skip);

		Common::Keymap *stick = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "townstick", _("Town joystick"));
		const Common::U32String stickNames[] = {_("Joystick up"), _("Joystick down"), _("Joystick left"), _("Joystick right")};
		for (uint i = 0; i < ARRAYSIZE(kDirections); ++i) {
			Common::Action *button = new Common::Action(kStickIds[i], stickNames[i]);
			button->setCustomEngineActionEvent(kTownStickUp + i);
			button->addDefaultInputMapping(kDirections[i]);
			stick->addAction(button);
		}
		Common::Action *fire = new Common::Action("FIRE", _("Joystick fire"));
		fire->setCustomEngineActionEvent(kCurtainFire);
		fire->addDefaultInputMapping("JOY_A");
		stick->addAction(fire);
		stick->setEnabled(false);
		curtain->setEnabled(false);

		Common::KeymapArray maps;
		map->setEnabled(false);
		maps.push_back(map);
		maps.push_back(wheel);
		maps.push_back(curtain);
		maps.push_back(stick);

		Common::Keymap *gate = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "castlegate", _("Labyrinth entrance"));
		const Common::U32String gateNames[] = {
			_("Walk left"), _("Walk right"), _("Walk toward the back"), _("Walk toward the front"), _("Skip scene card or Jareth's speech")};
		for (uint i = 0; i < ARRAYSIZE(kGateIds); ++i) {
			Common::Action *action = new Common::Action(kGateIds[i], gateNames[i]);
			action->setCustomEngineActionEvent(kWalkLeft + i);
			action->addDefaultInputMapping(kGateKeys[i]);
			action->addDefaultInputMapping(kGateJoystickButtons[i]);
			gate->addAction(action);
		}
		for (uint i = 0; i < ARRAYSIZE(kRoomKeys); ++i) {
			Common::Action *action = new Common::Action(kWheelIds[i], wheelNames[i]);
			action->setCustomEngineActionEvent(kWheelUp + i);
			action->addDefaultInputMapping(kRoomKeys[i]);
			if (apple) {
				if (i == kWheelAccept - kWheelUp)
					action->addDefaultInputMapping("KP_ENTER");
				if (i == kWheelRestart - kWheelUp)
					action->addDefaultInputMapping("C+r");
				if (i == kWheelClear - kWheelUp)
					action->addDefaultInputMapping("DELETE");
			}
			gate->addAction(action);
		}
		gate->setEnabled(false);
		maps.push_back(gate);

		Common::Keymap *slots = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "roomslots", _("Room save and load"));
		Common::Action *cancel = new Common::Action("CANCEL", _("Cancel slot selection"));
		cancel->setCustomEngineActionEvent(kCancelSlot);
		cancel->addDefaultInputMapping("SPACE");
		slots->addAction(cancel);
		slots->setEnabled(false);
		maps.push_back(slots);

		Common::Keymap *ending = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "ending", _("Game over"));
		Common::Action *dismiss = new Common::Action("CONTINUE", _("Return to game selection"));
		dismiss->setCustomEngineActionEvent(kDismissEnding);
		bindContinueKeys(dismiss);
		ending->addAction(dismiss);
		ending->setEnabled(false);
		maps.push_back(ending);

		if (Common::parsePlatform(ConfMan.get("platform", target)) == Common::kPlatformC64)
			return maps;

		Common::Keymap *restart = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "applerestart", _("Apple II restart prompt"));
		Common::Action *accept = new Common::Action("CONTINUE", _("Return to game selection"));
		accept->setCustomEngineActionEvent(kDismissEnding);
		for (const char *key : kRestartKeys)
			accept->addDefaultInputMapping(key);
		for (const char *c = "abcdefghijklmnopqrstuvwxyz0123456789"; *c; ++c)
			accept->addDefaultInputMapping(Common::String::format("%c", *c));
		restart->setPartialMatchAllowed(false);
		restart->addAction(accept);
		restart->setEnabled(false);
		maps.push_back(restart);

		Common::Keymap *speaker = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "speaker", _("Apple II sound"));
		Common::Action *toggle = new Common::Action("SOUND", _("Toggle sound effects and slot music"));
		toggle->setCustomEngineActionEvent(kToggleSpeaker);
		toggle->addDefaultInputMapping("C+s");
		speaker->addAction(toggle);
		speaker->setEnabled(false);
		maps.push_back(speaker);

		Common::Keymap *music = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "slotmusic", _("Apple II slot music"));
		Common::Action *pause = new Common::Action("PAUSE", _("Pause slot music"));
		pause->setCustomEngineActionEvent(kPauseSlotMusic);
		pause->addDefaultInputMapping("JOY_A");
		music->addAction(pause);
		Common::Action *alt = new Common::Action("ALT", _("Pause slot music with second button"));
		alt->setCustomEngineActionEvent(kPauseSlotAlt);
		alt->addDefaultInputMapping("JOY_B");
		music->addAction(alt);
		music->setEnabled(false);
		maps.push_back(music);

		Common::Keymap *steps = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "applesteps", _("Apple II keyboard movement"));
		const Common::U32String names[] = {
			_("Step left"), _("Step up"), _("Step right"), _("Step down"),
			_("Step up and left"), _("Step up and right"), _("Step down and left"), _("Step down and right")};
		for (uint i = 0; i < ARRAYSIZE(kAppleMoveKeys); ++i) {
			Common::Action *step = new Common::Action(kAppleMoveIds[i], names[i]);
			step->setCustomEngineActionEvent(kAppleLeft + i);
			step->addDefaultInputMapping(kAppleMoveKeys[i]);
			steps->addAction(step);
		}
		steps->setEnabled(false);
		maps.push_back(steps);
		return maps;
#else
		return Common::KeymapArray();
#endif
	}

	Common::Error createInstance(OSystem *system, Engine **engine, const ADGameDescription *desc) const override {
#ifdef ENABLE_LABYRINTH_SCRIPTS
		if (usesScripts(desc->platform)) {
			*engine = new Scripts::ScriptEngine(system, *desc);
			return Common::kNoError;
		}
#endif
#ifdef ENABLE_LABYRINTH_MSX
		if (desc->platform == Common::kPlatformMSX) {
			*engine = new MSX2::MsxEngine(system, desc->language);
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

#ifdef ENABLE_LABYRINTH_MAIN
private:
	static void bindContinueKeys(Common::Action *action) {
		const char *letters = "abcdefghijklmnopqrstuvwxyz0123456789";
		for (const char *c = letters; *c; ++c) {
			action->addDefaultInputMapping(Common::String::format("%c", *c));
			action->addDefaultInputMapping(Common::String::format("S+%c", *c));
		}
		for (const char *key : kShiftableKeys) {
			action->addDefaultInputMapping(key);
			action->addDefaultInputMapping(Common::String("S+") + key);
		}
		for (const char *key : kSingleBindings)
			action->addDefaultInputMapping(key);
	}
#endif
};

} // namespace Labyrinth

#if PLUGIN_ENABLED_DYNAMIC(LABYRINTH)
REGISTER_PLUGIN_DYNAMIC(LABYRINTH, PLUGIN_TYPE_ENGINE, Labyrinth::LabyrinthMetaEngine);
#else
REGISTER_PLUGIN_STATIC(LABYRINTH, PLUGIN_TYPE_ENGINE, Labyrinth::LabyrinthMetaEngine);
#endif
