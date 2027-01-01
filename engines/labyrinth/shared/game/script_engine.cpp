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
#include "common/random.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/translation.h"
#include "engines/advancedDetector.h"
#include "engines/util.h"
#include "graphics/paletteman.h"
#include "labyrinth/metaengine.h"
#include "labyrinth/shared/game/script_engine.h"
#include "labyrinth/shared/game_console.h"

namespace Labyrinth {

namespace Scripts {

namespace {

enum {
	kDisplayHeight = PlanarScreen::kHeight * 2,
	kUpdateMillis = 100,
	kPcClock = 3993600,
	kSharpClock = 4000000,
	kBeepOn = 0x4000 * 24 + 76,
	kBeepOff = 0x4000 * 24 + 61,
	kPcTick = kPcClock / 600,
	kSharpTick = 6246,
	kCallTaken = 7,
	kIntroPolls = 40,
	kPcDelay = 41440,
	kSharpDelay = 6317,
	kPcTail = 10,
	kSharpTail = 22,
	kLayerScene = 10,
	kEffectRow = 3,
	kIntroEffect = 4,
	kFallFade = 0x40,
	kFallInterval = 26,
	kFullFade = 0xff
};

const char *const kSceneNames[] = {
	"", "gate", "hallway", "doors", "descent", "ascent", "F", "G", "H", "I", "J",
	"K", "L", "M", "targets", "O", "P", "Q", "R", "stairs", "final"
};

const char *const kItemNames[] = {
	"", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
	nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "rock", nullptr,
	"popcorn", nullptr, "perfume", "cent", "quarter", "dollar bill", nullptr, "peach",
	"crystal ball", "key", nullptr, "bracelet", "shears", "rule book", "log", "plank"
};

static_assert(ARRAYSIZE(kSceneNames) == kSceneCount + 1, "Missing script scene names");

} // namespace

class ScriptConsole : public TravelConsole {
public:
	ScriptConsole() : TravelConsole(kItemNames, ARRAYSIZE(kItemNames), kSceneNames, ARRAYSIZE(kSceneNames), true) {}

	void bind(SceneSession *session) {
		_session = session;
		setCapture(_capture);
	}

private:
	SceneSession *_session = nullptr;
	byte currentScene() const override { return _session ? _session->state().scene : 0; }

	void setCapture(bool enabled) override {
		if (_session)
			_session->setGoblinCapture(enabled);
	}

	bool giveItem(byte item, byte amount) override {
		return _session && currentScene() < kSceneCount && _session->giveItem(item, amount);
	}
};

bool ScriptEngine::quitting() const {
	return shouldQuit() || _console->hasJump();
}

ScriptEngine::ScriptEngine(OSystem *system, const ADGameDescription &desc) :
	Engine(system), _description(desc), _platform(desc.platform), _sharp(_platform == Common::kPlatformSharpX1), _codec(_platform) {
	_console = new ScriptConsole();
	setDebugger(_console);
}

void ScriptEngine::loadTrack(const SceneData &data, byte scene) {
	_sound->load(data.program, data.sound, scene == kSceneCount ? kFinal : kOrdinary);
	if (scene == kLayerScene) {
		_sound->control(1, kFullFade, kFullFade, 0);
		_sound->control(0, 0, 0, 0);
	} else {
		_sound->control(1, 0, 0, 0);
	}
}

void ScriptEngine::controlTrack(byte start, byte mode, byte interval, byte shutdown) {
	_sound->control(start, mode, interval, shutdown);
}

void ScriptEngine::fallSound(bool resume) {
	if (!_manual)
		return;
	if (resume)
		_sound->layer(true, kFallInterval, kFallFade);
	else
		_sound->control(0, 0, 0, 0);
}

void ScriptEngine::layerTrack(bool audible, byte interval) {
	_sound->layer(audible, interval);
}

void ScriptEngine::playEffect(byte effect) {
	_sound->request(effect);
}

bool ScriptEngine::hasFeature(EngineFeature feature) const {
	return feature == kSupportsLoadingDuringRuntime || feature == kSupportsSavingDuringRuntime ||
		   Engine::hasFeature(feature);
}

Common::Error ScriptEngine::loadGameStream(Common::SeekableReadStream *stream) {
	if (!_record || !_codec.read(*stream, *_record))
		return Common::kReadingFailed;
	_reload = _inGame;
	return Common::kNoError;
}

Common::Error ScriptEngine::saveGameStream(Common::WriteStream *stream, bool automatic) {
	if (!_record || automatic)
		return Common::kWritingFailed;
	if (_inGame)
		return _codec.write(*stream, _session->captureState()) ? Common::kNoError : Common::kWritingFailed;
	return _codec.write(*stream, *_record) ? Common::kNoError : Common::kWritingFailed;
}

bool ScriptEngine::beep() {
	_sound->beep(true);
	const bool played = delay(kBeepOn, false);
	_sound->beep(false);
	return played && delay(kBeepOff, false);
}

bool ScriptEngine::accessSlot(ScriptState &state, bool saving, byte slot) {
	if (!slot || slot > ScriptSave::kSlotCount)
		return false;
	const int index = slot - 1;
	if (!saving && !_saveFileMan->exists(getSaveStateName(index)))
		return _codec.loadRecord(*_media.sideA(), slot, state);
	_record = &state;
	const Common::Error result = saving ? saveGameState(index, Common::String::format("Labyrinth %d", slot))
										: loadGameState(index);
	_record = nullptr;
	if (result.getCode() != Common::kNoError)
		_system->displayMessageOnOSD(Common::U32String(result.getDesc()));
	return result.getCode() == Common::kNoError;
}

void ScriptEngine::setColors(Presentation::Mode mode) {
	byte rgb[Presentation::kColors * 3];
	Presentation::palette(mode, rgb);
	_system->getPaletteManager()->setPalette(rgb, 0, Presentation::kColors);
}

void ScriptEngine::display(const PlanarScreen &screen) {
	const uint width = PlanarScreen::kWidth;
	byte *dst = _displayPixels.data();
	for (uint y = 0; y < PlanarScreen::kHeight; ++y) {
		const byte *src = screen.pixels() + y * width;
		memcpy(dst, src, width);
		memcpy(dst + width, src, width);
		dst += 2 * width;
	}
	_system->copyRectToScreen(_displayPixels.data(), width, 0, 0, width, kDisplayHeight);
	_system->updateScreen();
}

void ScriptEngine::poll() {
	Common::Event event;
	while (_eventMan->pollEvent(event))
		_input.handle(event);
}

void ScriptEngine::pollPause() {
	_input.clearLatch();
	poll();
	if (!_input.beginPause())
		return;
	display(_session->screen());
	Common::Event event;
	while (!quitting() && _input.waitPause(_sharp)) {
		if (_eventMan->pollEvent(event))
			_input.handle(event);
		else
			_system->delayMillis(1);
	}
}

void ScriptEngine::pauseIntro() {
	Common::Event event;
	while (!quitting() && _input.waitIntro(_sharp)) {
		if (_eventMan->pollEvent(event))
			_input.handle(event);
		else
			_system->delayMillis(1);
	}
}

void ScriptEngine::serviceSound(uint count) {
	if (_manual) {
		for (uint i = 0; i < count; ++i)
			_sound->service();
	}
}

bool ScriptEngine::delay(uint cycles, bool intro, uint services) {
	const uint clock = _sharp ? kSharpClock : kPcClock;
	const uint64 duration = (uint64)cycles * 1000 + _remainder;
	_remainder = duration % clock;
	const uint32 wait = duration / clock;
	uint32 start = _system->getMillis();
	uint sent = 0;
	do {
		poll();
		if (intro && _input.beginPause() && (!_sharp || !_input.skipIntro())) {
			const uint32 paused = _system->getMillis();
			pauseIntro();
			start += _system->getMillis() - paused;
		}
		if (quitting() || (intro && _input.skipIntro()))
			return false;
		const uint32 elapsed = _system->getMillis() - start;
		if (services) {
			const uint due = elapsed >= wait ? services : (uint64)elapsed * services / wait;
			serviceSound(due - sent);
			sent = due;
		}
		if (elapsed >= wait)
			break;
		_system->delayMillis(1);
	} while (true);
	return true;
}

bool ScriptEngine::present(uint ticks) {
	display(_session->screen());
	if (!ticks)
		return !quitting();
	if (_manual)
		return delay(ticks * (kSharpTick + kCallTaken) + 3, false, ticks);
	return delay(_sharp ? ticks * kSharpTick + 3 : ticks * kPcTick, false);
}

void ScriptEngine::setInputMode(InputMode mode) {
	if (_mode == mode)
		return;
	_mode = mode;
	_input = ScriptInput();
	Common::Keymapper *mapper = _eventMan->getKeymapper();
	mapper->getKeymap(keymapId(kStoryMap))->setEnabled(mode == kStoryInput);
	mapper->getKeymap(keymapId(kMovementMap))->setEnabled(mode == kWalkInput);
	mapper->getKeymap(keymapId(kPauseMap))->setEnabled(mode == kWalkInput || mode == kStoryInput);
	mapper->getKeymap(keymapId(kCommandsMap))->setEnabled(mode == kWalkInput || mode == kWheelInput);
	mapper->getKeymap(keymapId(kWordWheelMap))->setEnabled(mode == kWheelInput);
	mapper->getKeymap(keymapId(kInventoryMap))->setEnabled(mode == kInventoryInput);
	mapper->getKeymap(keymapId(kSlotsMap))->setEnabled(mode == kSlotInput);
}

byte ScriptEngine::readKey(InputMode mode) {
	setInputMode(mode);
	if (!present(0))
		return 0;
	while (!quitting()) {
		poll();
		const bool finale = _session->state().scene == kSceneCount;
		const byte key = _input.sample(_sharp, finale);
		serviceSound(_input.translated() && !finale ? 2 : 1);
		if (key)
			return key;
		_system->delayMillis(1);
	}
	return 0;
}

bool ScriptEngine::playTrack(byte row, bool title) {
	_sound->control(row + 1, 0, 0, 0);
	if (_sharp && !title && row == kEffectRow)
		_sound->request(kIntroEffect);
	uint polls = 0;
	while (_sound->playing() && !quitting()) {
		poll();
		if (title && _input.skipTitle(_sharp))
			break;
		if (_manual && (title || ++polls == kIntroPolls)) {
			serviceSound(1);
			polls = 0;
		}
		if (!_manual || !polls)
			_system->delayMillis(1);
	}
	_sound->control(0, 0, 0, 1);
	return !quitting() && _sound->valid();
}

void ScriptEngine::blankDisplay() {
	setColors(Presentation::kBlank);
	_pictures.clear();
	display(_pictures);
}

bool ScriptEngine::showTitle() {
	setInputMode(kStoryInput);
	_sound->load(_presentation.driver(), Data(), kResident);
	blankDisplay();
	if (!_presentation.drawTitle(_pictures, _font))
		return false;
	setColors(Presentation::kTitle);
	display(_pictures);
	return playTrack(0, true) && sequence(Presentation::kOpening);
}

bool ScriptEngine::sequence(Presentation::Sequence which) {
	setInputMode(kStoryInput);
	const bool success = playSequence(which);
	blankDisplay();
	setColors(Presentation::kTitle);
	return success;
}

bool ScriptEngine::playSequence(Presentation::Sequence which) {
	PictureSequence player;
	if (!_presentation.loadSequence(_media, which, player))
		return false;
	blankDisplay();
	setColors(Presentation::kIntro);
	while (!quitting()) {
		const PictureEvent event = player.advance(_pictures);
		switch (event.kind) {
		case PictureEvent::kInvalid:
			return false;
		case PictureEvent::kEnd:
			return true;
		case PictureEvent::kSound:
			if (!playTrack(event.value, false))
				return false;
			break;
		case PictureEvent::kImage:
			display(_pictures);
			if (!event.value)
				break;
			do {
				const uint cycles = _sharp ? event.value * kSharpDelay + kSharpTail : event.value * kPcDelay + kPcTail;
				if (!delay(cycles, true))
					return !quitting();
			} while (player.holding());
			break;
		}
	}
	return false;
}

Common::Error ScriptEngine::play(ScriptState &state, bool initial) {
	byte record[ScriptSave::kRecordSize];
	state.save(record);
	blankDisplay();
	setColors(Presentation::kGame);
	SceneSession session(*this, _media.files(), _platform);
	_session = &session;
	setInputMode(kWalkInput);
	_console->bind(&session);
	const byte destination = _console->hasJump() ? _console->takeJump() : 0;
	if (session.start(record, sizeof(record), state.seed, initial, destination)) {
		_input.clearLatch();
		while (!quitting() && session.result() == SceneSession::kPlaying && _sound->valid()) {
			const uint32 tickStart = _system->getMillis();
			setInputMode(kWalkInput);
			_record = &state;
			_inGame = true;
			poll();
			_inGame = false;
			_record = nullptr;
			if (_reload || quitting())
				break;
			const byte key = _input.motionKey(_sharp);
			session.tick(key, _input.translated());
			display(session.screen());
			const uint32 elapsed = _system->getMillis() - tickStart;
			if (elapsed < kUpdateMillis && session.result() == SceneSession::kPlaying && !quitting())
				_system->delayMillis(kUpdateMillis - elapsed);
		}
	}
	_console->bind(nullptr);
	_session = nullptr;
	if (_reload)
		return Common::kNoError;
	if (_console->hasJump())
		state = session.state();
	if (quitting())
		return Common::kNoError;
	if (!_sound->valid())
		return Common::kReadingFailed;
	switch (session.result()) {
	case SceneSession::kRestart:
		return Common::kNoError;
	case SceneSession::kEnding:
	case SceneSession::kTimeout:
		_sound->load(_presentation.driver(), Data(), kResident);
		if (sequence(session.result() == SceneSession::kEnding ? Presentation::kEnding : Presentation::kTimeout))
			return Common::kNoError;
		return quitting() ? Common::kNoError : Common::kReadingFailed;
	default:
		warning("Labyrinth scene %u stopped at script offset %u", session.state().scene, session.position());
		return Common::kReadingFailed;
	}
}

Common::Error ScriptEngine::run() {
	const Common::FSNode folder(ConfMan.getPath("path"));
	if (!_media.mount(folder, _description) || !_presentation.load(_media, _platform))
		return Common::kNoGameDataFoundError;
	if (!Presentation::loadFont(Common::FSDirectory(folder), _platform, _font))
		return Common::Error(Common::kReadingFailed, _sharp ? _("Place fnt0808.x1 in the game folder.") :
							 _("Place FONT.ROM, N88KNJ1.ROM or KANJI1.ROM in the game folder."));
	initGraphics(PlanarScreen::kWidth, kDisplayHeight);
	_displayPixels.resize(PlanarScreen::kWidth * kDisplayHeight);
	_manual = _sharp && !(ConfMan.hasKey("x1_turbo") && ConfMan.getBool("x1_turbo"));
	_sound.reset(_sharp ? createPsg(*_mixer, !_manual) : createFm(*_mixer));
	if (!_sound->open())
		return Common::kAudioDeviceInitFailed;
	Common::RandomSource seedSource("labyrinth");
	int slot = ConfMan.hasKey("save_slot") ? ConfMan.getInt("save_slot") : -1;
	if (slot >= ScriptSave::kSlotCount)
		return Common::kReadingFailed;
	while (!shouldQuit()) {
		ScriptState state;
		state.seed = seedSource.getRandomNumber(255);
		if (slot >= 0) {
			if (!accessSlot(state, false, slot + 1))
				return Common::kReadingFailed;
		} else {
			if (!showTitle() && !_console->hasJump())
				return shouldQuit() ? Common::kNoError : Common::kReadingFailed;
			if (!_codec.loadRecord(*_media.sideA(), 0, state))
				return Common::kReadingFailed;
		}
		bool initial = slot < 0;
		do {
			_reload = false;
			const Common::Error result = play(state, initial);
			if (result.getCode() != Common::kNoError)
				return result;
			initial = false;
		} while ((_reload || _console->hasJump()) && !shouldQuit());
		slot = -1;
	}
	return Common::kNoError;
}

} // namespace Scripts

} // namespace Labyrinth
