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

#include "labyrinth/pc88/graphics/text.h"
#include "labyrinth/shared/game/scene_session.h"
#include "labyrinth/shared/game/script_input.h"
#include "labyrinth/shared/game/script_save.h"
#include "labyrinth/x1/graphics/text.h"

namespace Labyrinth {

namespace Scripts {

namespace {

enum {
	kBothWheels = 3,
	kWheelStart = 64,
	kWheelDelay = 48,
	kLineDelay = 300,
	kWaitScale = 256,
	kWaitWrap = 65536,
	kPoseDelay = 30,
	kFirstCommand = 10,
	kSlotDelay = 120,
	kCancelSlot = ScriptKey::kReturn,
	kSaveWord = 24,
	kLoadWord = 25,
	kFirstItem = 0x81,
	kLastItem = 0xa3,
	kInventoryRows = 10,
	kInventoryTop = 12,
	kNoEffect = 0xff,
	kPitFlag = 0xc2,
	kLayerMusic = 10,
	kLayerActor = 0x89,
	kLayerVolume = 0x60,
	kSceneFade = 64,
	kFadeDown = 0xff,
	kStopTimer = 0xff,
	kPictureLeft = 4,
	kOwlLeft = 41,
	kOwlTop = 60,
	kMapTop = 80,
	kWarningHours = 6,
	kPlayTop = 40,
	kFieldLines = kViewHeight * PlanarScreen::kRowStep,
	kPlayBottom = 160
};

} // namespace

SceneSession::SceneSession(SceneHost &host, const Common::Archive &files, Common::Platform platform)
	: _host(host), _files(files), _platform(platform), _sharp(platform == Common::kPlatformSharpX1),
	  _field(_data), _motion(_state, _data, _field, platform), _actors(_state, _data, _field, _motion, platform),
	  _actions(_state, _data, _field, _motion), _view(_screen, platform, _sharp ? &_drawClock : nullptr),
	  _wheels(_state, _data), _script(_state, platform) {
	if (_sharp)
		_text.reset(new X1::Text(_screen, _data, _state, &_host));
	else
		_text.reset(new PC88::Text(_screen, _data, _state));
}

bool SceneSession::start(const byte *record, uint size, byte seed, bool initial, byte destination) {
	_result = kInvalidData;
	if (!_state.restore(record, size))
		return false;
	if (initial)
		_state.ticks = kInitialTicks;
	_state.seed = seed;
	if (destination) {
		if (!_data.loadRecord(_files, "LMAIN.COM", _data.program) || !_motion.selectScene(destination))
			return false;
		_state.motion = kStanding;
		_state.timer = 0;
		_state.v[kRestartFlag] = 0;
	}
	for (Actor &actor : _field._actors)
		actor = Actor();
	_repeatLoad = false;
	_drawClock.reset();
	_field._fallPending = false;
	_motion._sound = kNoEffect;
	_pending = 0xff;
	_result = kPlaying;
	if (enter(true))
		return true;
	if (_result == kPlaying)
		_result = _host.quitting() ? kStopped : kInvalidData;
	return false;
}

bool SceneSession::enter(bool reset) {
	const byte scene = _state.scene;
	if (!_data.load(_files, _platform, scene) || _data.map.size() < 6 || _data.map[2] > PlanarScreen::kColumns)
		return false;
	_view.removeFallMark();
	if (reset)
		_screen.clear();
	if (reset && !_screen.drawPicture(_data.panel, 0, 0))
		return false;
	if ((reset || scene == kSceneCount) && (!_wheels.reset() || !_text->drawWheels(_wheels, kBothWheels)))
		return false;
	_text->clearRows();
	_view.clearMarkers();
	_state.v[kPitFlag] = 0;
	_state.v[kCurrentRoom] = scene;
	++_state.v[kSceneVisit + scene - 1];
	if (_sharp) {
		_host.controlTrack(0, 0, 0, 0);
		_host.controlTrack(0, 0, 0, kStopTimer);
	} else {
		_host.controlTrack(0, kFadeDown, kSceneFade, kStopTimer);
	}
	_script.load(_data.script, scene == kSceneCount);
	_screen.clearRect(kPictureLeft, kPlayTop, kViewWidth, kFieldLines);
	const uint x = (PlanarScreen::kColumns - _data.map[2]) / 2;
	if ((scene != kSceneCount || _sharp) && !_screen.drawPicture(_data.map, x, kMapTop))
		return false;
	if (!_host.present(0))
		return false;
	if (scene == kSceneCount)
		return finale();
	if (!_motion.enter() || !_actors.place() || !_state.initialize(_data.init))
		return false;
	_host.loadTrack(_data, scene);
	_layerSound = false;
	_state.v[kArrivalFlag] = 0xff;
	if (!runScript(true))
		return false;
	_state.v[kArrivalFlag] = 0;
	_motion._transition = kNoChange;
	return _actors.changeLayer() && refresh(false);
}

bool SceneSession::finale() {
	_host.controlTrack(0, kFadeDown, _sharp ? 0 : kSceneFade, 0);
	if (_sharp)
		_host.controlTrack(0, 0, 0, kStopTimer);
	_screen.clearRect(0, kPlayTop, PlanarScreen::kColumns, kPlayBottom - kPlayTop);
	if (_sharp && !_screen.drawPicture(_data.picture, kPictureLeft, kPlayTop))
		return false;
	if (!_state.initialize(_data.init))
		return false;
	if (!_sharp) {
		_result = kRestart;
		return true;
	}
	return runFinalScript();
}

bool SceneSession::runFinalScript() {
	if (_state.scene != kSceneCount || _result != (_sharp ? kPlaying : kRestart))
		return false;
	_result = kPlaying;
	_host.loadTrack(_data, kSceneCount);
	if (!runScript(false)) {
		if (_result == kPlaying)
			_result = _host.quitting() ? kStopped : kInvalidData;
		return false;
	}
	if (_sharp) {
		_host.controlTrack(0, kFadeDown, 0, 0);
		_host.controlTrack(0, 0, 0, kStopTimer);
	}
	_result = kEnding;
	return true;
}

void SceneSession::soundTicks(uint count) {
	if (_sharp)
		_host.serviceSound(count);
}

bool SceneSession::refresh(bool actors, bool full) {
	const bool fallMark = (!actors || full) && _view.beginGrid(_field);
	if (!_view.drawMap(_data, _field, _state.layer, _state.camera))
		return false;
	_view.drawMarkers(_data, _field, _state.scene, _state.layer);
	if (actors) {
		if (_sharp)
			_drawClock.begin();
		_view.drawActors(_field, _state.layer, _state.camera);
		if (_sharp)
			soundTicks(_drawClock.finish(full));
	} else if (_sharp) {
		soundTicks(_drawClock.background(!full));
	}
	if (fallMark)
		_host.fallSound(true);
	return true;
}

bool SceneSession::choose(byte &left, byte &right) {
	const bool finale = _state.scene == kSceneCount;
	if (!_host.present(finale ? (_sharp ? 0 : kWheelDelay) : kWheelStart))
		return false;
	_wheels.open();
	if (!_text->drawWheels(_wheels, _wheels.focus()))
		return false;
	while (!_host.quitting()) {
		const byte key = _host.readKey(kWheelInput);
		if (!key)
			continue;
		if (!_host.present(kWheelDelay))
			return false;
		const uint previous = _wheels.focus();
		const WordWheels::Result result = _wheels.input(key);
		if (result == WordWheels::kEmpty || !_text->drawWheels(_wheels, previous | _wheels.focus()))
			return false;
		if (result == WordWheels::kCancelled) {
			left = right = 0xff;
			return true;
		}
		if (result == WordWheels::kConfirmed) {
			left = _wheels.word(WordWheels::kLeft, 1);
			right = _wheels.word(WordWheels::kRight, 1);
			return true;
		}
	}
	return false;
}

bool SceneSession::inventory() {
	const PlanarScreen saved = _screen;
	const bool success = browseItems();
	_screen = saved;
	if (success && _sharp) {
		soundTicks(_drawClock.background(false));
		_view.removeFallMark();
	}
	return success;
}

bool SceneSession::browseItems() {
	const byte x = (uint16)(player().x - _state.camera) < kViewWidth / 2 ? 46 : 4;
	for (uint row = 0; row < kInventoryRows; ++row)
		if (!_text->drawItem(x, kInventoryTop + row * 2, 0, 0))
			return false;
	byte first = kFirstItem;
	while (!_host.quitting()) {
		soundTicks(1);
		if (!_actions.itemCount(first)) {
			if (++first > kLastItem)
				break;
			continue;
		}
		byte code = first;
		for (uint row = 0; row < kInventoryRows; ++row) {
			while (code <= kLastItem && !_actions.itemCount(code))
				++code;
			const byte item = code <= kLastItem ? code++ : 0;
			if (!_text->drawItem(x, kInventoryTop + row * 2, item, item ? _actions.itemCount(item) : 0))
				return false;
		}
		byte key;
		do {
			key = _host.readKey(kInventoryInput);
			if (key == ScriptKey::kReturn || key == ScriptKey::kSpace || key == ScriptKey::kCancel)
				return true;
		} while (!_host.quitting() && key != ScriptKey::kUp && key != ScriptKey::kPageUp &&
				 key != ScriptKey::kDown && key != ScriptKey::kPageDown);
		if (key == ScriptKey::kUp || key == ScriptKey::kPageUp) {
			if (first > kFirstItem)
				do {
					--first;
				} while (first > kFirstItem && !_actions.itemCount(first));
		} else {
			for (byte next = first + 1; next <= kLastItem; ++next)
				if (_actions.itemCount(next)) {
					first = next;
					break;
				}
		}
	}
	return true;
}

void SceneSession::submitSound() {
	if (_motion._sound != kNoEffect) {
		_host.playEffect(_motion._sound);
		_motion._sound = kNoEffect;
	}
}

void SceneSession::updateLayerSound() {
	if (_state.scene != kLayerMusic)
		return;
	bool audible = false;
	for (uint i = kFirstMonster; i < kFirstObject; ++i) {
		const Actor &actor = _field._actors[i];
		if (actor.code == kLayerActor && actor.layer == _state.layer && !actor.status)
			audible = true;
	}
	if (audible != _layerSound) {
		_host.layerTrack(audible, kLayerVolume);
		_layerSound = audible;
	}
}

bool SceneSession::command(const ScriptAction &action) {
	const byte *args = action.values;
	switch (action.command) {
	case kContinue:
		return true;
	case kPrint:
		return _text->print(_script.program(), action.offset + 1);
	case kClear:
		_text->clearRows();
		return true;
	case kWait:
		return _host.present(_sharp && !args[0] ? kWaitWrap : args[0] * kWaitScale);
	case kPlaySound:
		_host.controlTrack(args[0], args[1], args[2], args[3]);
		return true;
	case kRequestSound:
		_motion._sound = args[0];
		if (!args[1])
			submitSound();
		return true;
	case kInventory:
		return inventory();
	case kOutsideResource:
	case kBadScript:
		_result = kInvalidTarget;
		return false;
	case kScene:
		if (_state.scene == kSceneCount)
			return !_sharp || _screen.drawPicture(_data.owl, kOwlLeft, kOwlTop);
		break;
	default:
		break;
	}
	if (!_actions.execute(action))
		return false;
	if (!_actions._redraw)
		return true;
	do {
		if (!refresh(true, action.command != kAnimate && action.command != kSpawn))
			return false;
		if (action.command == kSpawn) {
			_actions.finishThrow(*action.outputs[0]);
			return true;
		}
		if (!_actions.animating())
			break;
		_actions.advance();
		if (!_host.present(kPoseDelay))
			return false;
		_actions.finishFrame();
	} while (_actions.animating());
	return true;
}

ScriptState SceneSession::captureState() const {
	ScriptState state = _state;
	state.x = player().x;
	state.line = player().line;
	state.depth = player().depth;
	state.motion = player().motion;
	state.timer = player().timer;
	return state;
}

bool SceneSession::chooseSlot(bool saving) {
	if (saving && _state.scene > kSceneCount)
		return true;
	if (_sharp)
		_host.controlTrack(0, 0, 0, 1);
	if (!_host.present(kSlotDelay) || !_text->drawSlot(_sharp, saving, false))
		return false;
	while (!_host.quitting()) {
		const byte slot = _host.readKey(kSlotInput);
		if (slot == kCancelSlot) {
			if (_sharp && !saving)
				_host.layerTrack(true, 0);
			_text->clearRows();
			return true;
		}
		if (!slot || slot > ScriptSave::kSlotCount) {
			if (slot && !_sharp && !_host.beep())
				return false;
			continue;
		}
		if (!_text->drawSlot(_sharp, saving, true) || !_host.present(0))
			return false;
		ScriptState selected = saving ? captureState() : _state;
		bool success = _host.accessSlot(selected, saving, slot);
		if (success && !saving && _repeatLoad)
			success = _host.accessSlot(selected, false, slot);
		if (success) {
			_state = selected;
			_repeatLoad = _sharp && saving;
			if (!saving)
				_motion._transition = kChangeScene;
		}
		if (_sharp && (saving || !success))
			_host.layerTrack(true, 0);
		_text->clearRows();
		return true;
	}
	return false;
}

bool SceneSession::runScript(bool initial) {
	const bool finale = _state.scene == kSceneCount;
	while (!_host.quitting()) {
		_text->clearRows();
		byte left = 0;
		byte right = 0;
		if (!initial) {
			if (!choose(left, right))
				return false;
			if (!finale) {
				if (left == 0xff && right == 0xff)
					return true;
				if (right == kSaveWord || right == kLoadWord)
					return chooseSlot(right == kSaveWord);
			}
		}
		_script.start(left, right);
		while (!_host.quitting()) {
			const ScriptAction action = _script.step();
			for (uint i = 0; i < _script.diagnostics(); ++i) {
				const bool page = _script.pageError() && i + 1 == _script.diagnostics();
				if (!_text->drawError(_sharp, page) || !_host.present(0))
					return false;
				if (!finale && !_sharp && !_host.beep())
					return false;
			}
			if (action.command == kExit) {
				if (finale && !_sharp && !_host.present(kLineDelay))
					return false;
				soundTicks(1);
				return true;
			}
			if (action.command == kWaitInput)
				break;
			if (!command(action))
				return false;
		}
		if ((!finale || !_sharp) && !_host.present(kLineDelay))
			return false;
		const byte key = _host.readKey(kWalkInput);
		if (!finale && key < kFirstCommand) {
			_text->clearRows();
			soundTicks(1);
			return true;
		}
	}
	return false;
}

bool SceneSession::transfer() {
	const Transition transition = _motion._transition;
	_motion._transition = kNoChange;
	if (transition == kChangeScene)
		return enter(false);
	if (transition == kChangeLayer && !_actors.changeLayer())
		return false;
	return transition == kNoChange || refresh(false);
}

bool SceneSession::update(byte key, bool keyboard) {
	const byte hours = _state.v[kHoursLeft];
	const byte before = player().motion;
	if (!_sharp && ScriptInput::latches(key))
		_pending = key;
	if (_pending == 0xff && (before < kFalling || before >= kSuspended)) {
		soundTicks(key && keyboard ? 2 : 1);
		if (key >= kFirstCommand)
			_pending = key;
	}
	_actors.beginTick(_pending == 0xff ? key : 0);
	if (_field._fallPending && _motion._transition == kChangeLayer)
		_host.fallSound(false);
	if (_state.v[kHoursLeft] != hours && _state.v[kHoursLeft] && _state.v[kHoursLeft] < kWarningHours &&
		!_text->drawTime(_sharp))
		return false;
	while (_actors.resumeTick())
		if (!runScript(true))
			return false;
	if (_motion._transition == kNoChange) {
		if (!refresh(true))
			return false;
		updateLayerSound();
		_motion.scroll();
	}
	const byte motion = player().motion;
	if (_pending != 0xff && (motion == kStanding || motion == kSuspended)) {
		if (!runScript(false))
			return false;
		_pending = 0xff;
	}
	if (!_state.v[kHoursLeft]) {
		if (_sharp)
			_host.controlTrack(0, 0, 0, 1);
		_state.v[kRestartFlag] = 0xff;
		if (!runScript(true))
			return false;
		if (_sharp)
			_screen.clear();
		_result = kTimeout;
		return true;
	}
	submitSound();
	_host.pollPause();
	return !_host.quitting() && transfer();
}

SceneSession::Result SceneSession::tick(byte key, bool keyboard) {
	if (_result == kPlaying && !update(key, keyboard) && _result == kPlaying)
		_result = _host.quitting() ? kStopped : kInvalidData;
	return _result;
}

} // namespace Scripts

} // namespace Labyrinth
