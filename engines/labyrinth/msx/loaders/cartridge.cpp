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

#include "labyrinth/msx/loaders/cartridge.h"

#include "common/md5.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/stream.h"

namespace Labyrinth {

namespace MSX2 {

enum {
	kFontPointer = 4,
	kMainRomSize = 32768,
	kSubRomSize = 16384,
	kFirmwareSize = 131072,
	kWindowBase = 0x4000,
	kStartupBank = 0x1b,
	kServiceBank = 0x1d
};

static const char kJapaneseFont[] = "ba1deafc8b5b09e819eaa84c54a3b223";
static const char kEuropeanFont[] = "aa28f0703b951a6be8df3e28e20d263d";

bool SystemFont::load(const Common::FSNode &directory) {
	Common::FSList files;
	if (!directory.getChildren(files, Common::FSNode::kListFilesOnly))
		return false;

	bool found = false;
	byte glyphs[sizeof(_glyphs)];
	for (const Common::FSNode &file : files) {
		const Common::String name = file.getName();
		if (!name.hasSuffixIgnoreCase(".rom") && !name.equalsIgnoreCase("msxfont.bin"))
			continue;
		Common::ScopedPtr<Common::SeekableReadStream> stream(file.createReadStream());
		if (!stream)
			continue;

		if (stream->size() == kMainRomSize || stream->size() == kMainRomSize + kSubRomSize || stream->size() == kFirmwareSize) {
			if (!stream->seek(kFontPointer))
				continue;
			const uint offset = stream->readUint16LE();
			if (offset + sizeof(_glyphs) > kMainRomSize || !stream->seek(offset))
				continue;
		} else if (stream->size() != sizeof(_glyphs)) {
			continue;
		}
		if (stream->read(glyphs, sizeof(_glyphs)) != sizeof(_glyphs) || stream->err())
			continue;
		Common::MemoryReadStream font(glyphs, sizeof(glyphs));
		const Common::String hash = Common::computeStreamMD5AsString(font);
		if (hash != kJapaneseFont && hash != kEuropeanFont)
			continue;
		memcpy(_glyphs, glyphs, sizeof(_glyphs));
		if (hash == kJapaneseFont)
			return true;
		found = true;
	}
	return found;
}

bool Cartridge::load(const Common::FSNode &directory, const ADGameDescription &desc) {
	_data.clear();
	Common::ScopedPtr<Common::SeekableReadStream> stream(openCartridge(directory, desc));
	if (!stream || stream->size() != kCartBankCount * kCartBankSize)
		return false;
	_data.resize(stream->size());
	if (stream->read(_data.data(), _data.size()) != _data.size() || stream->err()) {
		_data.clear();
		return false;
	}
	return true;
}

Bytes Cartridge::banks(uint first, uint count) const {
	assert(first < kCartBankCount && count > 0 && count <= kCartBankCount - first);
	return Bytes(_data.data(), _data.size()).subspan(first * kCartBankSize, count * kCartBankSize);
}

void BankMap::select(BankWindow window, byte bank) {
	assert(window > kFixedWindow && window < kWindowCount && bank < kCartBankCount);
	_saved[window] = _current[window] = bank;
}

void BankMap::clearShadows() {
	memset(_saved, 0, sizeof(_saved));
}

void BankMap::selectStartup() {
	select(kRoomWindow, kStartupBank);
	select(kMiddleWindow, kStartupBank + 1);
}

void BankMap::mapStartup() {
	_current[kRoomWindow] = kStartupBank;
	_current[kMiddleWindow] = kStartupBank + 1;
}

void BankMap::mapService() {
	_current[kRoomWindow] = kServiceBank;
	_current[kMiddleWindow] = kServiceBank + 1;
	_current[kUpperWindow] = kServiceBank + 2;
}

void BankMap::restore() {
	memcpy(_current, _saved, sizeof(_current));
}

Bytes BankMap::view(uint16 address) const {
	if (address < kWindowBase || address >= kWindowBase + kWindowCount * kCartBankSize)
		return Bytes();
	const uint offset = address - kWindowBase;
	const uint window = offset / kCartBankSize;
	uint end = window + 1;
	while (end < kWindowCount && _current[end] == _current[end - 1] + 1)
		++end;
	return _cart.banks(_current[window], end - window).subspan(offset % kCartBankSize);
}

} // namespace MSX2

} // namespace Labyrinth
