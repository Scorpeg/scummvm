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

#include "labyrinth/msx/rooms/finale.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kRoomBank = 8,
	kAssetBank = 21,
	kTextBank = 12,
	kVictoryBank = 17,
	kRoomSize = 8192,
	kClearSize = 6144,
	kMiddleBase = 0x8000,
	kFinalTheme = 8,
	kFinalTrack = 6,
	kArtStart = 0x1831,
	kPalette = 0x1379,
	kBlank = 0x1399,
	kStandingPatterns = 0x1a2f,
	kStandingColors = 0x1e0f,
	kChangedPatterns = 0x17eb,
	kChangedColors = 0x184f,
	kFirstPatterns = 0x1d2f,
	kFirstColors = 0x1f8f,
	kSecondPatterns = 0x1d8f,
	kSecondColors = 0x1fbf,
	kOpponentX = 152,
	kOpponentY = 88,
	kAsideX = 240,
	kActorX = 88,
	kOutcomeSteps = 32,
	kBoxes = 0xbce8,
	kWordTable = 0xbd00,
	kWordLength = 16,
	kWordRow = 196,
	kColumnSplit = 140,
	kReturnKey = 13,
	kFirstMask = 0xc0,
	kSecondMask = 0x30,
	kFirstWord = 1,
	kSecondWord = 5,
	kChoices = 3
};

enum Outcome { kReplace, kFlash, kAlternate, kDescend };

const Outcome kOutcomes[][kChoices] = {
	{kReplace, kFlash, kAlternate},
	{kAlternate, kDescend, kFlash},
	{kFlash, kAlternate, kAlternate}
};

const byte kLegend[][2] = {
	{152, 32}, {56, 40}, {32, 48}, {40, 64}, {64, 72}, {104, 80}, {0, 88}, {88, 96},
	{16, 112}, {112, 120}, {104, 128}, {40, 136}, {136, 144}, {112, 152}, {104, 160},
	{152, 168}, {0, 176}, {152, 184}, {64, 192}, {112, 200}, {104, 208}
};

struct Block {
	uint offset;
	byte width;
	byte height;
	byte tile;
	byte stride;
};

const Block kBlocks[] = {
	{118, 4, 4, 0, 1}, {406, 4, 4, 5, 1}, {190, 12, 4, 4, 0},
	{145, 3, 3, 12, 1}, {177, 3, 3, 12, 1}, {291, 3, 3, 12, 1},
	{60, 3, 3, 9, 1}, {397, 3, 3, 9, 1}, {482, 3, 3, 9, 1},
	{418, 7, 2, 15, 1}, {10, 2, 3, 13, 1}, {542, 2, 3, 12, 1},
	{2, 3, 2, 18, 0}, {56, 3, 3, 19, 1}, {14, 4, 2, 18, 0},
	{86, 3, 3, 19, 1}, {198, 3, 3, 15, 1}, {252, 3, 2, 18, 0},
	{306, 3, 3, 19, 1}, {267, 3, 3, 15, 1}, {321, 4, 2, 18, 0},
	{393, 3, 3, 19, 1}, {529, 3, 2, 18, 0}, {475, 3, 3, 15, 1},
	{10, 2, 3, 13, 1}, {10, 2, 3, 13, 1}, {10, 2, 3, 13, 1}
};

} // namespace

void Finale::buildMap() {
	memset(_tiles, 79, sizeof(_tiles));
	for (const Block &part : kBlocks)
		for (uint x = 0; x < part.width; ++x)
			for (uint y = 0; y < part.height; ++y)
				_tiles[part.offset + x * kRows + y] = part.tile + x * part.stride + y * kColumns;
}

void Finale::drawWords(byte mask) {
	const Bytes boxes = _room.banks.view(kBoxes);
	const Bytes words = _room.banks.view(kWordTable);
	for (uint i = 0; i < 6; ++i) {
		const byte *rect = boxes.data() + i * 4;
		const byte x = rect[2];
		const byte y = rect[3];
		const bool selected = i < 2;
		const bool visible = selected || (mask & (0x80 >> (i - 2)));
		const byte textColor = visible ? 5 : 1;
		const byte color = selected ? 4 : textColor;
		_room.pages.fillBackRect(x, y, rect[0] - x + 1, rect[1] - y + 1, color * 17);
		if (!visible)
			continue;
		int offset = 0;
		if (y < kWordRow)
			offset = -1;
		else if (y > kWordRow)
			offset = 1;
		const byte word = _words[x > kColumnSplit] + offset;
		const byte *text = words.data() + word * kWordLength;
		Cursor at = {byte(x + 8), y};
		for (uint j = 0; j < kWordLength && text[j]; ++j)
			_room.messages.drawGlyph(_room.pages.back(), at, text[j], 15, true);
	}
	_room.pages.flip();
	_room.pages.copyBottom();
}

void Finale::navigate() {
	Controls &controls = _room.input._controls;
	if (controls.pressed[kSecondary] || controls.pressed[kConfirm] == kReturnKey) {
		_open = false;
		controls.pressed[kSecondary] = controls.pressed[kConfirm] = 0;
		drawWords(0);
		return;
	}
	byte &word = _words[_column];
	const byte first = _column ? kSecondWord : kFirstWord;
	if (controls.held[kUp]) {
		if (word == first)
			return;
		--word;
	} else if (controls.held[kDown]) {
		if (word == first + kChoices - 1)
			return;
		++word;
	} else if (controls.pressed[kRight]) {
		if (_column)
			return;
		_column = 1;
	} else if (controls.pressed[kLeft] && _column) {
		_column = 0;
	} else {
		return;
	}
	drawWords(_column ? kSecondMask : kFirstMask);
}

void Finale::pollWords() {
	const Controls &controls = _room.input._controls;
	if (controls.pressed[kPrimary]) {
		_open = false;
		_column = 0;
		drawWords(0);
		_state.selected[_words[0]] = _state.selected[_words[1]] = true;
	}
	if (_open)
		navigate();
	if (controls.pressed[kSecondary] || controls.pressed[kConfirm] == kReturnKey) {
		_open = true;
		_column = 0;
		drawWords(kFirstMask);
	}
}

bool Finale::pose(byte x, byte y, SpriteLayout layout, uint patterns, uint colors) {
	Sprites &sprites = _room.sprites;
	sprites._layout = layout;
	const byte slot = _room.motion.otherSlot;
	sprites.place(slot, x, y);
	if (colors == kSecondColors) {
		byte rows[Sprites::kFrameSize / 2];
		const uint count = _data.size() - colors;
		memcpy(rows, _data.data() + colors, count);
		memcpy(rows + count, _room.banks.view(kMiddleBase).data(), sizeof(rows) - count);
		return sprites.uploadFrame(slot, 0, Bytes(rows, sizeof(rows)), _data.subspan(patterns));
	}
	return sprites.uploadFrame(slot, 0, _data.subspan(colors), _data.subspan(patterns));
}

bool Finale::startDescent() {
	Sprites &sprites = _room.sprites;
	sprites._layout = kVertical;
	for (uint i = 0; i < Sprites::kParts * 2; ++i) {
		SpritePart &part = sprites._parts[i];
		part.x = part.pattern = 0;
		part.y = i < Sprites::kParts ? 120 : 136;
	}
	return sprites.uploadFrame(0, 0, _data.subspan(kBlank), _data.subspan(kBlank));
}

bool Finale::playOutcome(byte action) {
	if (action == kReplace || action == kAlternate) {
		if (!pose(kAsideX, kOpponentY, kVertical, kStandingPatterns, kStandingColors))
			return false;
	}
	if (action == kReplace) {
		_room.pages.setFinalColor(true);
		if (!pose(kOpponentX, 96, kCompact, kChangedPatterns, kChangedColors))
			return false;
		_room.sprites.publish();
		_room.input.showFrame();
		return true;
	}
	for (uint i = 0; i < kOutcomeSteps; ++i) {
		if (action == kAlternate) {
			const bool first = ++_state.alternation & 4;
			if (!pose(kOpponentX, kOpponentY, kCompact, first ? kFirstPatterns : kSecondPatterns,
					  first ? kFirstColors : kSecondColors))
				return false;
		} else if (action == kDescend && !i) {
			if (!startDescent())
				return false;
			continue;
		} else {
			if (action == kFlash)
				_room.pages.setFinalColor(++_state.flash & 2);
			const byte y = kOpponentY + (action == kDescend ? i : 0);
			if (!pose(kOpponentX, y, kVertical, kStandingPatterns, kStandingColors))
				return false;
		}
		_room.sprites.publish();
		_room.input.showFrame();
	}
	return true;
}

bool Finale::resolvePhrase() {
	for (uint second = 0; second < kChoices; ++second) {
		for (uint first = 0; first < kChoices; ++first) {
			if (!_state.selected[kFirstWord + first] || !_state.selected[kSecondWord + second])
				continue;
			if (!playOutcome(kOutcomes[second][first]))
				return false;
			_room.input.waitOrSkip();
			_room.input.waitOrSkip();
			_room.banks.select(kMiddleWindow, kVictoryBank);
			if (!_opening.runVictory(_room.game, _room.music, _room.sound, _room.input))
				return false;
			_room.input.waitOrSkip();
			_room.pages.resetMode();
			leave();
			return true;
		}
	}
	_room.pages.resetMode();
	return true;
}

bool Finale::enter(const SceneData &data) {
	_room.banks.select(kRoomWindow, kRoomBank);
	_room.banks.select(kUpperWindow, kAssetBank);
	_data = data.room;
	if (_data.size() != kRoomSize || data.assets.size() <= kArtStart)
		return false;
	buildMap();
	Pages &pages = _room.pages;
	memset(pages.active(), kDarkPair, kClearSize);
	pages.selectPages(0, kPatternPage);
	if (!pages.unpackRuns(data.assets.subspan(kArtStart)))
		return false;
	byte sourceY = 0;
	for (const auto &tile : kLegend)
		pages.copyStripTile(tile[0], tile[1], sourceY);
	if (_room.music.available())
		_room.music.playTrack(kFinalTrack);
	else if (!_room.music.playTheme(_room.game.clock, kFinalTheme))
		return false;
	_words[0] = kFirstWord;
	_words[1] = kSecondWord;
	_open = _finished = false;
	_column = 0;
	for (byte page = 0; page < 2; ++page) {
		pages.selectPages(page, 1 - page);
		_room.sprites.reset();
		pages.drawTileColumns(tiles(), 4, kRows, 0);
	}
	Motion &actor = _room.motion;
	actor.init(kFinalConfrontation);
	actor.x = kActorX;
	actor.y = kOpponentY;
	_room.input._controls = Controls();
	actor.update(kFinalConfrontation);
	if (!pose(kOpponentX, kOpponentY, kVertical, kStandingPatterns, kStandingColors))
		return false;
	_room.sprites.publish();
	_room.sprites.publish();
	pages.fade(_room.input, _data.subspan(kPalette, kPaletteSize));
	return true;
}

void Finale::leave() {
	_room.game.selector = kOpening;
	_room.music.silence(_room.sound);
	_room.pages.fade(_room.input);
	_room.pages.clearRoom(0);
	_finished = true;
}

bool Finale::step(byte second, const ControlSample &input) {
	if (_finished)
		return false;
	if (!_open) {
		_room.game.clock.sample(second);
		if (_room.game.clock.overrideCode) {
			leave();
			return true;
		}
		_room.banks.select(kUpperWindow, kTextBank);
	}
	_room.input._controls.poll(input);
	pollWords();
	if (_open)
		return true;
	_room.pages.resetMode();
	return resolvePhrase();
}

} // namespace MSX2

} // namespace Labyrinth
