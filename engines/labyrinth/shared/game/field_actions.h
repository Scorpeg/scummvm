#ifndef LABYRINTH_FIELD_ACTIONS_H
#define LABYRINTH_FIELD_ACTIONS_H

#include "labyrinth/shared/game/field_motion.h"

namespace Labyrinth {
namespace Scripts {

class FieldActions {
public:
	FieldActions(ScriptState &state, SceneData &data, Field &field, Movement &motion);
	bool execute(const ScriptAction &action);
	bool animating() const { return _repeats != 0; }
	void advance();
	void finishFrame();
	void finishThrow(byte &result);
	bool giveItem(byte item, byte amount);
	byte itemCount(byte code) const;
	bool redraw = false;

private:
	ScriptState &_state;
	SceneData &_data;
	Field &_field;
	Movement &_motion;
	Actor &_player;
	Actor *_animated = nullptr;
	uint _repeats = 0;
	byte _motionBefore = 0;
	byte _timerBefore = 0;
	byte _facingBefore = 0;

	Actor *find(byte code, byte ordinal, bool objects) const;
	byte take();
	byte place(byte code);
	byte visible(byte code) const;
	byte updateContact(byte value);
	bool paint(byte x, byte y, const byte *block, uint size, uint skip);
	bool animate(Actor &a, byte direction, byte count);
	uint16 spawnX() const;
	byte spawn(byte code);
	bool record(const ScriptAction &action);
};

}
}

#endif
