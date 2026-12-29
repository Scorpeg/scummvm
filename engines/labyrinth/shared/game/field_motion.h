#ifndef LABYRINTH_SCRIPT_MOTION_H
#define LABYRINTH_SCRIPT_MOTION_H

#include "labyrinth/shared/game/field.h"
#include "labyrinth/shared/game/interpreter.h"

namespace Labyrinth {
namespace Scripts {

enum Motion {
	kStanding, kWalking, kAccelerating, kRunning, kCoasting, kFalling,
	kLanding, kDescending, kArriving, kSuspended, kTimedPose
};

enum Transition { kNoChange, kScroll, kChangeLayer, kChangeScene };

class Movement {
public:
	Movement(ScriptState &state, SceneData &data, Field &field, Common::Platform platform);
	bool enter();
	bool selectScene(byte scene);
	bool restorePlayer();
	bool setMotion(Actor &actor, byte motion, byte timer);
	bool selectPose(Actor &actor);
	void turn(Actor &actor);
	bool move(Actor &actor);
	bool probe(const Actor &actor) const;
	void testFall();
	void updatePlayer(byte key);
	void scroll();

	bool captureEnabled = true;
	Transition transition = kNoChange;
	byte sound = 0;

private:
	ScriptState &_state;
	SceneData &_data;
	Field &_field;
	Actor &_player;
	bool _sharp;
	bool _alternate = false;
	bool _recenter = false;
	byte _heightIndex = 0;
	byte _door = 0;

	void walk();
	void stop();
	void vertical();
	void fall();
	void buildPit();
	void enterPit(bool pit);
	void finishPit();
	void tunnel(Actor &actor);
	void adjustBounds();
	void clip(uint16 x, byte y, byte width, byte height);
};

}
}

#endif
