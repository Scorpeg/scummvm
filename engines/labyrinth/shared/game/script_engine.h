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

#ifndef LABYRINTH_SCRIPT_ENGINE_H
#define LABYRINTH_SCRIPT_ENGINE_H

#include "engines/engine.h"
#include "labyrinth/shared/game/scene_session.h"
#include "labyrinth/shared/game/script_input.h"
#include "labyrinth/shared/game/script_save.h"
#include "labyrinth/shared/graphics/presentation.h"
#include "labyrinth/shared/sound/scene_sound.h"

namespace Labyrinth {

namespace Scripts {

class ScriptConsole;

class ScriptEngine : public Engine, private SceneHost {
public:
	ScriptEngine(OSystem *system, const ADGameDescription &desc);
	Common::Error run() override;
	bool hasFeature(EngineFeature feature) const override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override { return _inGame; }
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override { return _inGame; }
	int getAutosaveSlot() const override { return -1; }
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;
	Common::Error saveGameStream(Common::WriteStream *stream, bool automatic) override;

private:
	ScriptConsole *_console;
	const ADGameDescription &_description;
	const Common::Platform _platform;
	const bool _sharp;
	SceneMedia _media;
	Presentation _presentation;
	PlanarScreen _pictures;
	Data _displayPixels;
	Data _font;
	Common::ScopedPtr<SceneSound> _sound;
	ScriptInput _input;
	InputMode _mode = kNoInput;
	ScriptSave _codec;
	ScriptState *_record = nullptr;
	bool _inGame = false;
	bool _reload = false;
	SceneSession *_session = nullptr;
	uint _remainder = 0;

	bool _manual = false;
	void serviceSound(uint count) override;
	bool present(uint ticks) override;
	void setInputMode(InputMode mode);
	byte readKey(InputMode mode) override;
	bool quitting() const override;
	void loadTrack(const SceneData &data, byte scene) override;
	void controlTrack(byte start, byte mode, byte interval, byte shutdown) override;
	void fallSound(bool resume) override;
	void layerTrack(bool audible, byte interval) override;
	void playEffect(byte effect) override;
	bool beep() override;
	bool accessSlot(ScriptState &state, bool saving, byte slot) override;

	void display(const PlanarScreen &screen);
	void blankDisplay();
	void setColors(Presentation::Mode mode);
	void poll();
	void pollPause() override;
	void pauseIntro();
	bool delay(uint cycles, bool intro, uint services = 0);
	bool playTrack(byte row, bool title);
	bool showTitle();
	bool playSequence(Presentation::Sequence which);
	bool sequence(Presentation::Sequence which);
	Common::Error play(ScriptState &state, bool initial);
};

} // namespace Scripts

} // namespace Labyrinth

#endif
