#ifndef LABYRINTH_SCRIPT_SESSION_H
#define LABYRINTH_SCRIPT_SESSION_H

#include "common/ptr.h"
#include "labyrinth/shared/game/field_actions.h"
#include "labyrinth/shared/game/field_actors.h"
#include "labyrinth/shared/graphics/field_view.h"
#include "labyrinth/shared/graphics/scene_text.h"
#include "labyrinth/x1/sound/draw_clock.h"

namespace Labyrinth {
namespace Scripts {

struct SceneHost : X1::SoundService {
	virtual ~SceneHost() = default;
	virtual bool present(uint ticks) = 0;
	virtual void pollPause() = 0;
	virtual byte readKey() = 0;
	virtual bool quitting() const = 0;
	virtual void loadTrack(const SceneData &data, byte scene) = 0;
	virtual void fallSound(bool resume) = 0;
	virtual void layerTrack(bool audible, byte interval) = 0;
	virtual void controlTrack(byte start, byte mode, byte level, byte fade) = 0;
	virtual void playEffect(byte effect) = 0;
	virtual bool beep() = 0;
	virtual bool accessSlot(ScriptState &state, bool saving, byte slot) = 0;
};

class SceneSession {
public:
	enum Result { kPlaying, kRestart, kTimeout, kEnding, kInvalidData, kInvalidTarget, kStopped };

	SceneSession(SceneHost &host, const Common::Archive &files, Common::Platform platform);
	bool start(const byte *record, uint size, byte seed, bool initial, byte destination = 0);
	bool giveItem(byte item, byte amount) { return _actions.giveItem(item, amount); }
	void setGoblinCapture(bool enabled) { _motion.captureEnabled = enabled; }
	bool runFinalScript();
	Result tick(byte key, bool keyboard = true);
	Result result() const { return _result; }
	const PlanarScreen &screen() const { return _screen; }
	const ScriptState &state() const { return _state; }
	const Actor &player() const { return _field.actors[0]; }
	uint position() const { return _script.position(); }

private:
	SceneHost &_host;
	const Common::Archive &_files;
	Common::Platform _platform;
	bool _sharp;
	byte _pending = 0xff;
	bool _repeatLoad = false;
	bool _layerSound = false;
	Result _result = kStopped;
	ScriptState _state;
	SceneData _data;
	Field _field;
	Movement _motion;
	FieldActors _actors;
	FieldActions _actions;
	PlanarScreen _screen;
	X1::DrawClock _drawClock;
	FieldView _view;
	WordWheels _wheels;
	Interpreter _script;
	Common::ScopedPtr<SceneText> _text;

	bool enter(bool reset);
	bool finale();
	bool refresh(bool actors, bool full = false);
	void soundTicks(uint count);
	bool choose(byte &left, byte &right);
	bool inventory();
	bool browseItems();
	bool chooseSlot(bool saving);
	bool runScript(bool initial);
	bool command(const ScriptAction &action);
	bool transfer();
	bool update(byte key, bool keyboard);
	void submitSound();
	void updateLayerSound();
};

}
}

#endif
