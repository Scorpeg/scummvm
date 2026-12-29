#include "backends/keymapper/action.h"
#include "common/translation.h"
#include "labyrinth/shared/game/script_input.h"

namespace Labyrinth {
namespace Scripts {

namespace {

struct Binding {
	byte code;
	const char *id;
	const char *name;
	const char *key;
	const char *alternate;
	const char *extra;
};

const Binding kBindings[] = {
	{ScriptInput::kReturn, "ACCEPT", _s("Confirm"), "RETURN", "KP_ENTER", nullptr},
	{ScriptInput::kSpace, "SPACE", _s("Skip / Confirm"), "SPACE", nullptr, "JOY_X"},
	{1, "SW", _s("Move down-left / Slot 1"), "1", "KP1", nullptr},
	{2, "S", _s("Move down / Slot 2"), "2", "KP2", nullptr},
	{3, "SE", _s("Move down-right / Slot 3"), "3", "KP3", nullptr},
	{4, "W", _s("Move left / Slot 4"), "4", "KP4", nullptr},
	{5, "CANCEL", _s("Cancel command"), "5", "KP5", "BACKSPACE"},
	{6, "E", _s("Move right"), "6", "KP6", nullptr},
	{7, "NW", _s("Move up-left"), "7", "KP7", nullptr},
	{8, "N", _s("Move up"), "8", "KP8", nullptr},
	{9, "NE", _s("Move up-right"), "9", "KP9", nullptr},
	{0x80, "VERBNEXT", _s("Next verb"), "F1", nullptr, nullptr},
	{0x81, "NOUNNEXT", _s("Next noun"), "F2", nullptr, nullptr},
	{0x82, "VERBNEXT3", _s("Next verb (F3)"), "F3", nullptr, nullptr},
	{0x83, "NOUNNEXT4", _s("Next noun (F4)"), "F4", nullptr, nullptr},
	{0x84, "VERBNEXT5", _s("Next verb (F5)"), "F5", nullptr, nullptr},
	{0x85, "VERBPREV", _s("Previous verb"), "S+F1", nullptr, nullptr},
	{0x86, "NOUNPREV", _s("Previous noun"), "S+F2", nullptr, nullptr},
	{0x87, "VERBPREV3", _s("Previous verb (F3)"), "S+F3", nullptr, nullptr},
	{0x88, "NOUNPREV4", _s("Previous noun (F4)"), "S+F4", nullptr, nullptr},
	{0x89, "VERBPREV5", _s("Previous verb (F5)"), "S+F5", nullptr, nullptr},
	{ScriptInput::kCursorUp, "UP", _s("Move up / Previous word"), "UP", nullptr, nullptr},
	{ScriptInput::kCursorRight, "RIGHT", _s("Move right / Select noun"), "RIGHT", nullptr, nullptr},
	{ScriptInput::kCursorLeft, "LEFT", _s("Move left / Select verb"), "LEFT", nullptr, nullptr},
	{ScriptInput::kCursorDown, "DOWN", _s("Move down / Next word"), "DOWN", nullptr, nullptr},
	{ScriptInput::kStickUp, "STICKUP", _s("Joystick up"), "JOY_UP", nullptr, nullptr},
	{ScriptInput::kStickDown, "STICKDOWN", _s("Joystick down"), "JOY_DOWN", nullptr, nullptr},
	{ScriptInput::kStickLeft, "STICKLEFT", _s("Joystick left"), "JOY_LEFT", nullptr, nullptr},
	{ScriptInput::kStickRight, "STICKRIGHT", _s("Joystick right"), "JOY_RIGHT", nullptr, nullptr},
	{ScriptInput::kFire, "FIRE", _s("Joystick confirm"), "JOY_A", nullptr, nullptr},
	{ScriptInput::kBack, "SECOND", _s("Joystick cancel"), "JOY_B", nullptr, nullptr},
	{ScriptInput::kPause, "PAUSE", _s("Pause"), "ESCAPE", nullptr, "JOY_START"},
	{ScriptInput::kKeypadZero, "ZERO", _s("Keypad zero"), "KP0", "0", nullptr},
	{ScriptInput::kStop, "STOP", _s("Open command wheels"), "BREAK", nullptr, nullptr},
	{ScriptInput::kSkipTitle, "SKIPTITLE", _s("Skip title"), "KP_PLUS", "KP_MULTIPLY", "KP_PERIOD"},
	{ScriptInput::kPageDown, "FORWARD", _s("Scroll forward"), "PAGEDOWN", nullptr, nullptr},
	{ScriptInput::kPageUp, "BACK", _s("Scroll backward"), "PAGEUP", nullptr, nullptr}
};

}

Common::KeymapArray ScriptInput::keymaps(bool sharp) {
	Common::Keymap *map = new Common::Keymap(Common::Keymap::kKeymapTypeGame, "labyrinth", _("Labyrinth"));
	for (const Binding &binding : kBindings) {
		if (sharp && (binding.code >= ScriptInput::kPageUp ||
		              (binding.code >= ScriptInput::kKeypadZero && binding.code <= ScriptInput::kSkipTitle)))
			continue;
		Common::Action *action = new Common::Action(binding.id, _(binding.name));
		action->setCustomEngineActionEvent(binding.code);
		action->addDefaultInputMapping(binding.key);
		if (binding.alternate)
			action->addDefaultInputMapping(binding.alternate);
		if (binding.extra)
			action->addDefaultInputMapping(binding.extra);
		if (binding.code == ScriptInput::kSkipTitle)
			action->addDefaultInputMapping("KP_EQUALS");
		map->addAction(action);
	}
	Common::KeymapArray maps;
	maps.push_back(map);
	return maps;
}

}
}
