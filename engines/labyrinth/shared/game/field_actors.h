#ifndef LABYRINTH_FIELD_ACTORS_H
#define LABYRINTH_FIELD_ACTORS_H

#include "labyrinth/shared/game/field_motion.h"

namespace Labyrinth {
namespace Scripts {

class FieldActors {
public:
	FieldActors(ScriptState &state, SceneData &data, Field &field, Movement &motion, Common::Platform platform);
	bool place();
	bool changeLayer();
	void beginTick(byte key);
	bool resumeTick();

private:
	ScriptState &_state;
	SceneData &_data;
	Field &_field;
	Movement &_motion;
	Actor &_player;
	bool _sharp;
	byte _slot = 0;
	byte _delay = 0;
	bool _triggered = false;
	bool _waiting = false;
	bool _endProximity = false;

	void resolveStatus(Actor &a);
	bool updateMonster(Actor &a);
	void approach(Actor &a);
	void throwItem(Actor &a);
	void animate(Actor &a);
	byte choose(Actor &a);
	byte patrol(Actor &a);
	byte chase(Actor &a);
	byte testDirection(Actor &a);
	byte evade(Actor &a);
};

}
}

#endif
