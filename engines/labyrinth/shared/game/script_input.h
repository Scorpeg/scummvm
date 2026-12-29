#ifndef LABYRINTH_SCRIPT_INPUT_H
#define LABYRINTH_SCRIPT_INPUT_H

#include "backends/keymapper/keymap.h"
#include "common/events.h"

namespace Labyrinth {
namespace Scripts {

class ScriptInput {
public:
	enum {
		kReturn = 13, kPause = 27, kSpace = 32,
		kCursorUp, kCursorRight, kCursorLeft, kCursorDown,
		kStickUp, kStickDown, kStickLeft, kStickRight, kFire, kBack,
		kKeypadZero, kStop, kSkipTitle,
		kFirstShortcut = 0x80, kLastShortcut = 0x89,
		kPageUp = 0xf2, kPageDown = 0xf8
	};
	static Common::KeymapArray keymaps(bool sharp);
	void handle(const Common::Event &event);
	byte sample(bool sharp, bool finale = false);
	static bool latches(byte code);
	byte motionKey(bool sharp);
	bool skipTitle(bool sharp) const;
	bool skipIntro() const { return _held[kSpace]; }
	bool waitIntro(bool sharp);
	void clearLatch() { _command = 0; }
	bool translated() const { return _translated; }
	bool beginPause();
	bool waitPause(bool sharp);

private:
	byte joystick(bool sharp) const;
	bool _translated = false;
	byte _release = 0;
	bool _resuming = false;
	bool _held[256] = {};
	byte _last = 0;
	byte _command = 0;
};

}
}

#endif
