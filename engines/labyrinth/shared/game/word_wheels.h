#ifndef LABYRINTH_SCRIPT_WHEELS_H
#define LABYRINTH_SCRIPT_WHEELS_H

#include "labyrinth/shared/game/interpreter.h"
#include "labyrinth/shared/loaders/scene_data.h"

namespace Labyrinth {
namespace Scripts {

class WordWheels {
public:
	enum Focus { kNone, kLeft, kRight };
	enum Result { kBrowsing, kConfirmed, kCancelled, kEmpty };

	WordWheels(const ScriptState &state, const SceneData &scene) : _state(state), _scene(scene) {}
	bool reset();
	void open() { _focus = _saved; }
	Result input(byte key);
	byte word(Focus side, uint row) const { return _rows[side - 1][row]; }
	Focus focus() const { return _focus; }

private:
	const ScriptState &_state;
	const SceneData &_scene;
	Focus _focus = kNone;
	Focus _saved = kLeft;
	byte _rows[2][3] = {};

	bool seek(Focus side, int start, int delta, byte &index) const;
	bool scroll(int delta);
};

}
}

#endif
