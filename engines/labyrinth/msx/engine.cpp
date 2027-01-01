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

#include "backends/keymapper/keymapper.h"
#include "common/config-manager.h"
#include "common/fs.h"
#include "common/system.h"
#include "common/translation.h"
#include "engines/advancedDetector.h"
#include "engines/util.h"
#include "labyrinth/metaengine.h"
#include "labyrinth/msx/engine.h"
#include "labyrinth/msx/game/runtime.h"
#include "labyrinth/msx/game/saves.h"
#include "labyrinth/msx/game/session.h"
#include "labyrinth/msx/sound/output.h"
#include "labyrinth/shared/game_console.h"
#include "labyrinth/shared/random.h"
#include "labyrinth/shared/slots.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kFixedBank = 0,
	kTextBank = 12,
	kKeyboardScan = 2233,
	kControlScan = 2392,
	kTriggerCheck = 59,
	kOpeningPoll = 18 + kKeyboardScan + 6 + kControlScan + 2 * kTriggerCheck + 6 + 11
};

const char *const kSceneNames[] = {
	"", "gate", "hallway", "guards", "hands", "corridor", "hedge", "garden", "outer hedge",
	"forest", "bog", "knockers", "rescue", "village", "faces", "castle", "underground",
	"secret", "upside", "final", "capture"
};

const char *const kItemNames[] = {
	"", "leg", "head", "rock", "plank", "key", "crystal ball", "cologne", "cent",
	"quarter", "dollar bill", "ticket", "hand", "shears", "camera", "bracelet",
	"helmet", "popcorn", "log", "peach", "ring", "rule book"
};

static_assert(ARRAYSIZE(kSceneNames) == kCapture + 1, "Missing MSX scene names");
static_assert(ARRAYSIZE(kItemNames) == kItemCount + 1, "Missing MSX item names");

class MsxConsole : public TravelConsole {
public:
	MsxConsole(Adventure &game, Runtime &runtime)
		: TravelConsole(kItemNames, ARRAYSIZE(kItemNames), kSceneNames, ARRAYSIZE(kSceneNames), false),
		  _game(game), _runtime(runtime) {}

private:
	Adventure &_game;
	Runtime &_runtime;

	byte currentScene() const override { return _game.selector; }

	void interrupt() override { _runtime.interrupt(); }

	void setCapture(bool enabled) override { _runtime._captureEnabled = enabled; }

	bool giveItem(byte item, byte amount) override {
		return _game.giveItem(item, amount);
	}
};

class GameHost : public SessionHost, public StoryEvents {
public:
	GameHost(MsxEngine &engine, RoomServices &room, Runtime &runtime) :
		StoryEvents(runtime, room.messages, kOpening), _engine(engine), _room(room), _runtime(runtime) {}

	byte readRefresh() override {
		return stepRandom(_room.game.randomSeed);
	}

	void chooseSlot(bool saving) override {
		_runtime.present();
		_engine.chooseSlot(_room, saving);
		_runtime.resume();
	}

	bool nextFrame(byte &second) override {
		const bool active = _room.wheels.openCode() != 0;
		if (active != _wheelActive) {
			_wheelActive = active;
			Common::Keymapper *mapper = _engine.getEventManager()->getKeymapper();
			mapper->getKeymap(keymapId(kMovementMap))->setEnabled(!active);
			mapper->getKeymap(keymapId(kWordWheelMap))->setEnabled(active);
			_runtime.clearInput();
		}
		_engine.waitForInput(_room, _runtime);
		second = _runtime.secondsDigit();
		return !_runtime.stopped();
	}

	bool pollOpeningInput() override {
		if (StoryEvents::pollOpeningInput())
			return true;
		_runtime.waitCycles(kOpeningPoll);
		return _runtime.stopped();
	}

	void titleScrolled() override {
		_runtime.showFrame();
	}

private:
	MsxEngine &_engine;
	RoomServices &_room;
	Runtime &_runtime;
	bool _wheelActive = false;
};

} // namespace

bool MsxEngine::hasFeature(EngineFeature feature) const {
	return feature == kSupportsLoadingDuringRuntime || feature == kSupportsSavingDuringRuntime ||
		   Engine::hasFeature(feature);
}

void MsxEngine::waitForInput(RoomServices &room, Runtime &runtime) {
	_room = &room;
	_activeRuntime = &runtime;
	runtime.waitForUpdate();
	_activeRuntime = nullptr;
	_room = nullptr;
}

void MsxEngine::chooseSlot(RoomServices &room, bool saving) {
	_room = &room;
	if (saving)
		saveGameDialog();
	else
		loadGameDialog();
	_room = nullptr;
}

Common::Error MsxEngine::loadGameState(int slot) {
	if (slot < 0 || slot >= kSlotCount)
		return Common::kReadingFailed;
	if (_activeRuntime) {
		_pendingSlot = slot;
		_activeRuntime->interrupt();
		return Common::kNoError;
	}
	return Engine::loadGameState(slot);
}

Common::Error MsxEngine::loadGameStream(Common::SeekableReadStream *stream) {
	return _room && readSlot(*_room, *stream) ? Common::kNoError : Common::kReadingFailed;
}

Common::Error MsxEngine::saveGameStream(Common::WriteStream *stream, bool isAutosave) {
	return _room && writeSlot(*_room, *stream) ? Common::kNoError : Common::kWritingFailed;
}

Common::Error MsxEngine::run() {
	const Common::FSNode directory(ConfMan.getPath("path"));
	Cartridge cart;
	SystemFont font;
	if (!cart.load(directory, _description))
		return Common::kNoGameDataFoundError;
	if (!font.load(directory))
		return Common::Error(Common::kReadingFailed, _("Place the Japanese MSX2 system ROM or msxfont.bin in the game folder."));

	initGraphics(kScreenWidth, kVisibleRows);
	BankMap banks(cart);
	Adventure game;
	Pages pages;
	const Bytes fixed = cart.banks(kFixedBank);
	const Bytes text = cart.banks(kTextBank);
	Messages messages(pages, text, font.glyphs(), _description.language == Common::EN_ANY);
	Sprites sprites(pages, fixed);
	Wheels wheels(pages, messages, text, fixed, game.command);
	SoundOutput sound(*_mixer, ConfMan.hasKey("msx_audio") && ConfMan.getBool("msx_audio"));
	Music music(banks, sound);
	Runtime runtime(*_system, pages, game, music, sound);
	MotionRenderer renderer(banks, sprites, runtime, messages);
	Motion actor(fixed, sprites, runtime._controls, renderer);
	RoomServices room{game, banks, pages, sprites, actor, messages, wheels, runtime, music, sound};
	GameHost host(*this, room, runtime);
	Session session(cart, room, host, host);
	MsxConsole *console = new MsxConsole(game, runtime);
	setDebugger(console);
	session.start(sound.hasFm());
	const int slot = ConfMan.hasKey("save_slot") ? ConfMan.getInt("save_slot") : -1;
	bool restored = slot >= 0;
	if (restored) {
		_room = &room;
		const Common::Error result = loadGameState(slot);
		_room = nullptr;
		if (result.getCode() != Common::kNoError)
			return result;
	}
	runtime.resume();
	while (!shouldQuit() && !session.stopped()) {
		const bool valid = session.advance(restored);
		if (_pendingSlot >= 0 && !shouldQuit()) {
			_room = &room;
			const Common::Error result = loadGameState(_pendingSlot);
			_room = nullptr;
			_pendingSlot = -1;
			if (result.getCode() != Common::kNoError)
				return result;
			runtime.resume();
			session.resume();
			restored = true;
			continue;
		}
		if (console->hasJump() && !shouldQuit() && runtime.valid() && renderer.valid()) {
			runtime.resume();
			session.jumpToScene(static_cast<Scene>(console->takeJump()));
		} else if (!valid || !renderer.valid() || !runtime.valid()) {
			return Common::kReadingFailed;
		}
		restored = false;
	}
	return Common::kNoError;
}

} // namespace MSX2

} // namespace Labyrinth
