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

#include "common/endian.h"
#include "labyrinth/shared/graphics/planar.h"

namespace Labyrinth {

namespace Scripts {

namespace {

enum {
	kPlayTrack = 0xfd,
	kRepeat = 0xfe,
	kEndSequence = 0xff,
	kGroupEnd = 0x00ff,
	kImageStart = 0x10ff,
	kClearSelector = 0xa0,
	kIndexMask = 0x7f,
	kHold = 0xff,
	kImageHeader = 6,
	kFrameBytes = 4
};

} // namespace

PlanarScreen::PlanarScreen() {
	_pixels.resize(kWidth * kHeight);
	clear();
}

void PlanarScreen::clear() {
	memset(_pixels.data(), 0, _pixels.size());
}

void PlanarScreen::clearRect(uint column, uint y, uint columns, uint height) {
	if (column >= kColumns || y >= kHeight || columns > kColumns - column || height > kHeight - y)
		return;
	for (uint row = y; row < y + height; ++row)
		memset(&_pixels[row * kWidth + column * 8], 0, columns * 8);
}

void PlanarScreen::writeSpan(uint column, uint y, byte bits, byte ink, byte mask) {
	if (column >= kColumns || y >= kHeight)
		return;
	byte *dst = &_pixels[y * kWidth + column * 8];
	for (byte bit = 0x80; bit; bit >>= 1, ++dst) {
		if (bits & bit)
			*dst = ink;
		else if (!(mask & bit))
			*dst = 0;
	}
}

void PlanarScreen::writePlane(uint plane, uint column, uint y, byte value, byte keep) {
	if (plane >= kPlanes || column >= kColumns || y >= kHeight)
		return;
	byte *dst = &_pixels[y * kWidth + column * 8];
	const byte color = 1 << plane;
	for (byte bit = 0x80; bit; bit >>= 1, ++dst)
		if (!(keep & bit))
			*dst = (*dst & ~(color | kTileMagenta)) | ((value & bit) ? color : 0);
}

byte PlanarScreen::readPlane(uint plane, uint column, uint y) const {
	if (plane >= kPlanes || column >= kColumns || y >= kHeight)
		return 0;
	const byte *src = &_pixels[y * kWidth + column * 8];
	byte value = 0;
	for (int x = 0; x < 8; ++x)
		value = (value << 1) | ((src[x] >> plane) & 1);
	return value;
}

bool PictureSequence::load(const Common::Array<byte> &data) {
	_data = data;
	_groups.clear();
	_images.clear();
	_commands = _pos = _frame = 0;
	_holding = false;
	if (loadTables())
		return true;
	_commands = 0;
	return false;
}

bool PictureSequence::loadTables() {
	while (_commands < _data.size() && _data[_commands] != kEndSequence)
		++_commands;
	if (_commands == _data.size())
		return false;
	uint pos = ++_commands;
	_groups.push_back(pos);
	while (true) {
		if (pos + 2 > _data.size())
			return false;
		const uint marker = READ_LE_UINT16(&_data[pos]);
		if (marker == kImageStart) {
			pos += 2;
			break;
		}
		if (marker == kGroupEnd) {
			pos += 2;
			_groups.push_back(pos);
		} else {
			if (_data[pos] == kEndSequence || pos + kFrameBytes > _data.size())
				return false;
			pos += kFrameBytes;
		}
	}

	uint lastImage = 0;
	for (uint group : _groups) {
		for (uint frame = group; frame < pos && _data[frame] != kEndSequence; frame += kFrameBytes) {
			const byte selector = _data[frame + 2];
			const uint index = (selector >= kClearSelector ? selector - kClearSelector : selector) & kIndexMask;
			if (index > lastImage)
				lastImage = index;
		}
	}
	while (_images.size() <= lastImage) {
		if (pos + kImageHeader > _data.size())
			return false;
		const uint size = READ_LE_UINT16(&_data[pos]) + 2;
		if (size < kImageHeader || size > _data.size() - pos)
			return false;
		_images.push_back(pos);
		pos += size;
	}
	return true;
}

bool PictureSequence::draw(PlanarScreen &screen, uint column, uint row, byte selector) {
	const bool blank = selector >= kClearSelector;
	const uint index = (blank ? selector - kClearSelector : selector) & kIndexMask;
	if (index >= _images.size())
		return false;
	if (blank)
		screen.clear();
	return screen.drawPicture(_data, column, row * PlanarScreen::kRowStep, _images[index]);
}

bool PlanarScreen::drawPicture(const Common::Array<byte> &data, uint column, uint row, uint pos) {
	if (pos > data.size() || data.size() - pos < kImageHeader || column >= kColumns || row >= kHeight)
		return false;
	const uint end = pos + 2 + READ_LE_UINT16(&data[pos]);
	const uint width = data[pos + 2];
	const uint pairs = data[pos + 4];
	if (end > data.size())
		return false;
	if (!width || !pairs || column + width > kColumns || row + pairs * 2 > kHeight)
		return false;
	pos += kImageHeader;
	uint repeat = 0;
	byte first = 0;
	byte second = 0;
	for (uint plane = 0; plane < kPlanes; ++plane) {
		for (uint x = column; x < column + width; ++x) {
			for (uint y = row; y < row + pairs * 2; y += 2) {
				if (!repeat) {
					if (pos + 2 > end)
						return false;
					first = data[pos++];
					second = data[pos++];
					repeat = 1;
					if (first == second) {
						if (pos + 2 > end)
							return false;
						second = data[pos++];
						repeat = data[pos++];
						if (!repeat)
							repeat = 256;
					}
				}
				--repeat;
				writePlane(plane, x, y, first);
				writePlane(plane, x, y + 1, second);
			}
		}
	}
	return !repeat && pos == end;
}

PictureEvent PictureSequence::advance(PlanarScreen &screen) {
	if (_holding)
		return {PictureEvent::kImage, kHold};
	for (uint n = 0; n < _commands; ++n) {
		if (_frame && _frame < _data.size() && _data[_frame] != kEndSequence) {
			const byte *frame = &_data[_frame];
			if (!draw(screen, frame[0], frame[1], frame[2]))
				break;
			_frame += kFrameBytes;
			_holding = frame[3] == kHold;
			return {PictureEvent::kImage, frame[3]};
		}
		if (_pos >= _commands)
			break;
		const byte command = _data[_pos++];
		if (command == kEndSequence)
			return {PictureEvent::kEnd, 0};
		if (command == kPlayTrack || command == kRepeat) {
			if (_pos >= _commands - 1)
				break;
			if (command == kPlayTrack)
				return {PictureEvent::kSound, _data[_pos++]};
			const uint back = 1 + (_data[_pos] ? _data[_pos] : 256);
			if (back > _pos)
				break;
			_pos -= back;
		} else {
			const uint group = command & kIndexMask;
			if (group >= _groups.size())
				break;
			_frame = _groups[group];
		}
	}
	return {PictureEvent::kInvalid, 0};
}

} // namespace Scripts

} // namespace Labyrinth
