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

#include "labyrinth/shared/game/wheel.h"

namespace Labyrinth {

namespace {

enum {
	kHiddenEntry = 0xff,
	kWheelLock = 0,
	kCollapsed = 1,
	kActiveList = 2,
	kObjectTokens = 0x66ab - kWheelBase,
	kInventoryTokens = 0x66c1 - kWheelBase,
	kLastWheelValue = 0x6746,
	kSelection = 0x666d - kWheelBase,
	kColumnStart = 0x6671 - kWheelBase,
	kFieldWidth = 0x6675 - kWheelBase,
	kListLimit = 0x6679 - kWheelBase,
	kListBase = 0x667d - kWheelBase,
	kWordTokens = 0x6693 - kWheelBase,
	kVerbModes = 0x66dc - kWheelBase,
	kEntryValues = 0x66fb - kWheelBase
};

enum {
	kSceneVerbs = 0x0b19 - kResidentBase,
	kSceneObjects = 0x0b1d - kResidentBase,
	kSceneWords = 4
};

} // namespace

byte WordWheels::columnStart(byte group) const { return (*_record)[kColumnStart + group]; }
byte WordWheels::listLimit(byte group) const { return (*_record)[kListLimit + group]; }
byte WordWheels::fieldWidth(byte group) const { return (*_record)[kFieldWidth + group]; }
byte WordWheels::listBase(byte group) const { return (*_record)[kListBase + group]; }
byte WordWheels::verbMode() const { return (*_record)[kVerbModes + _selectedEntries[kVerbList]]; }

bool WordWheels::open(Bytes &record, const ResidentImage &resident) {
	return bindLists(record, resident) && _activeList == kVerbList && record[kCollapsed] && redrawSelection();
}

bool WordWheels::bindLists(Bytes &record, const ResidentImage &resident) {
	if (record.size() <= kEntryValues || resident.bank.size() < kRelocatedSize)
		return false;
	_record = &record;
	_resident = &resident;
	_activeList = record[kActiveList];
	if (_activeList > kInventoryList || !listLimit(kVerbList) ||
		uint(kVerbModes + listLimit(kVerbList)) >= record.size())
		return false;
	for (uint group = 0; group < kListCount; ++group) {
		_selectedEntries[group] = record[kSelection + group];
		if (!listLimit(group) || _selectedEntries[group] >= listLimit(group) ||
			columnStart(group) + fieldWidth(group) + 1 > kScreenColumns || columnStart(group) + 14 > kScreenColumns ||
			uint(listBase(group) + listLimit(group) + kEntryValues) >= record.size())
			return false;
	}
	memset(_cells, 0, sizeof(_cells));
	memset(_colors, 6, sizeof(_colors));
	memset(_colors + kScreenColumns, 3, kScreenColumns);
	_prefixLength = 0;
	_collapsed = false;
	return true;
}

bool WordWheels::drawEntry(Bytes &record, const ResidentImage &resident) {
	if (record.empty()) {
		if (resident.program.size() <= kLastWheelValue - kResidentBase)
			return false;
		const byte *source = resident.program.data() + kWheelBase - kResidentBase;
		record.assign(source, source + kLastWheelValue - kWheelBase + 1);
		if (!bindLists(record, resident))
			return false;
		_collapsed = record[kCollapsed] != 0;
	}
	clearNeighborRows();
	_activeList = kVerbList;
	record[kActiveList] = kVerbList;
	return drawSelectedWord(kVerbList) && drawObjectSelection();
}

bool WordWheels::openRoom(Bytes &record, const ResidentImage &resident, byte scene, byte hint, const byte *hidden, uint size) {
	const uint valueCount = kLastWheelValue - kWheelBase - kEntryValues + 1;
	if (resident.program.size() <= kLastWheelValue - kResidentBase || hint >= valueCount)
		return false;
	const byte *source = resident.program.data() + kWheelBase - kResidentBase;
	record.assign(source, source + kLastWheelValue - kWheelBase + 1);
	record[kWheelLock] = 0xff;
	byte *values = record.data() + kEntryValues;
	memset(values + 25, 0, 20);
	memset(values + 1, 0, 22);
	for (uint index : {26, 33, 38, 39})
		values[index] = 0xff;
	values[hint] = 0;
	uint pos = 0;
	while (pos < size && pos < 256 && hidden[pos]) {
		if (hidden[pos] >= valueCount)
			return false;
		values[hidden[pos++]] = 0xff;
	}
	if (pos == size || pos == 256)
		return false;
	record[kSelection + kVerbList] = 2;
	record[kSelection + kObjectList] = 10;
	if (scene == kFinalConfrontation) {
		for (int i = kSceneWords - 1; i >= 0; --i) {
			record[kWordTokens + 1 + i] = resident.program[kSceneVerbs + i];
			record[kObjectTokens + 1 + i] = resident.program[kSceneObjects + i];
			record[kEntryValues + 1 + i] = 0;
			record[kEntryValues + 25 + i] = 0;
			record[kVerbModes + 1 + i] = 0;
		}
		record[kSelection + kObjectList] = 2;
		record[kListLimit + kVerbList] = record[kListLimit + kObjectList] = kSceneWords;
	}
	const bool collapsed = resident.appleRules && _resident == &resident ? _collapsed : record[kCollapsed] != 0;
	if (!bindLists(record, resident))
		return false;
	_collapsed = collapsed;
	if (resident.appleRules) {
		_activeList = kVerbList;
		record[kActiveList] = kVerbList;
		return drawSelectedWord(kVerbList) && drawObjectSelection();
	}
	if (!switchWheel() || !switchWheel())
		return false;
	clearNeighborRows();
	_activeList = kVerbList;
	record[kCollapsed] = 0;
	record[kActiveList] = kVerbList;
	return true;
}

byte WordWheels::entryValue(byte index) const {
	const uint offset = kEntryValues + index;
	if (offset < _record->size())
		return (*_record)[offset];
	const uint pos = kWheelBase + offset - kResidentBase;
	if (pos < _resident->program.size())
		return _resident->program[pos];
	return offset == kLastWheelValue - kWheelBase ? 0 : kHiddenEntry;
}

bool WordWheels::findAvailableEntry(byte &entry, int step) const {
	for (uint scanned = 0; scanned < 256; ++scanned) {
		entry += step;
		if (kWheelBase + kEntryValues + entry > kLastWheelValue)
			return false;
		if ((entryValue(entry) & 0x80) == 0)
			return true;
	}
	return false;
}

bool WordWheels::lookupEntryWord(byte entry, const byte *&word, uint &length) const {
	if (uint(kWordTokens + entry) >= _record->size())
		return false;
	const byte token = (*_record)[kWordTokens + entry];
	const byte *bank = _resident->bank.data();
	const uint pointer = bank[kWordLowOffset + token] | (bank[kWordHighOffset + token] << 8);
	if (pointer < kRelocatedBase || pointer >= kRelocatedEnd)
		return false;
	word = bank + (pointer - kRelocatedBase);
	for (length = 0; length < 256 && pointer + length < kRelocatedEnd; ++length)
		if (word[length] == 0)
			return true;
	return false;
}

bool WordWheels::drawWord(byte group, byte entry, byte row) {
	const byte *word;
	uint length;
	if (!lookupEntryWord(entry, word, length) || length > fieldWidth(group))
		return false;
	byte *field = _cells + row * kScreenColumns + columnStart(group);
	memset(field, ' ', fieldWidth(group) + 1);
	memcpy(field + 1, word, length);
	const byte value = entryValue(entry);
	if (group == kInventoryList && value > 0 && value < 10) {
		if (fieldWidth(group) < 4)
			return false;
		byte *suffix = field + fieldWidth(group) - 4;
		suffix[0] = '(';
		suffix[1] = '1' + value;
		suffix[2] = ')';
	}
	return true;
}

bool WordWheels::drawRows(byte group) {
	byte entry = listBase(group) + _selectedEntries[group];
	if (!findAvailableEntry(entry, -1) || !drawWord(group, entry, 0))
		return false;
	for (byte row = 1; row < 3; ++row)
		if (!findAvailableEntry(entry, 1) || !drawWord(group, entry, row))
			return false;
	return true;
}

bool WordWheels::drawSelectedWord(byte group) {
	byte entry = listBase(group) + _selectedEntries[group] - 1;
	if (!findAvailableEntry(entry, 1) || !drawWord(group, entry, 1))
		return false;
	(*_record)[kWheelLock] = 0xff;
	return true;
}

bool WordWheels::addItems(ResidentImage &image, byte item, byte amount) {
	if (!_record || &image != _resident || uint(kInventoryOffset + item) >= _record->size() ||
		uint(kWheelBase - kResidentBase + kInventoryOffset + item) >= image.program.size())
		return false;
	byte *wheel = image.program.data() + kWheelBase - kResidentBase;
	byte &limit = (*_record)[kListLimit + kInventoryList];
	limit = MAX(limit, item);
	wheel[kListLimit + kInventoryList] = limit;
	const byte total = itemCount(item) + amount;
	wheel[kInventoryOffset + item] = (*_record)[kInventoryOffset + item] = MIN<byte>(total, kMaxItemCount);
	selectItem(item);
	wheel[kSelection + kInventoryList] = (*_record)[kSelection + kInventoryList] = item;
	if (!drawInventoryItem())
		return false;
	wheel[kWheelLock] = 1;
	return true;
}

bool WordWheels::drawInventoryItem() {
	if (!drawSelectedWord(kInventoryList))
		return false;
	(*_record)[kWheelLock] = 1;
	return true;
}

bool WordWheels::redrawSelection() {
	if (!drawRows(_activeList))
		return false;
	return _activeList != kVerbList || drawObjectSelection();
}

bool WordWheels::drawObjectSelection() {
	const byte mode = verbMode();
	const byte group = (mode & 0x80) ? kBlankObjectList : (mode ? kInventoryList : kObjectList);
	if (!drawSelectedWord(group))
		return false;
	if (group == kBlankObjectList)
		(*_record)[kWheelLock] = 1;
	return true;
}

void WordWheels::clearPrefix() {
	memset(_colors + kScreenColumns + columnStart(_activeList), 3, 14);
	_prefixLength = 0;
}

bool WordWheels::move(int step) {
	if (step != 1 && step != -1)
		return false;
	if (_collapsed) {
		_collapsed = false;
		return redrawSelection();
	}
	byte pos = _selectedEntries[_activeList];
	clearPrefix();
	do {
		pos += step;
		if (!pos || pos >= listLimit(_activeList))
			return true;
	} while ((*_record)[kEntryValues + listBase(_activeList) + pos] & 0x80);
	_selectedEntries[_activeList] = pos;
	return redrawSelection();
}

void WordWheels::clearNeighborRows() {
	const byte start = columnStart(_activeList);
	const uint width = MIN<uint>(fieldWidth(_activeList) + 2, kScreenColumns - start);
	memset(_cells + start, 0, width);
	memset(_cells + 2 * kScreenColumns + start, 0, width);
	clearPrefix();
}

bool WordWheels::accept(byte &verb, byte &object) {
	clearNeighborRows();
	_activeList = kVerbList;
	_collapsed = true;
	const byte mode = verbMode();
	if (mode & 0x80) {
		if (!drawSelectedWord(kBlankObjectList))
			return false;
		(*_record)[kWheelLock] = 0;
	}
	verb = (*_record)[kWordTokens + _selectedEntries[kVerbList]];
	object = mode ? (*_record)[kInventoryTokens + _selectedEntries[kInventoryList]] : (*_record)[kObjectTokens + _selectedEntries[kObjectList]];
	return true;
}

bool WordWheels::removeItemAt(byte item) {
	if (!item || item == listLimit(kInventoryList) || uint(kInventoryOffset + item) >= _record->size())
		return false;
	byte &count = (*_record)[kInventoryOffset + item];
	if (count & 0x80)
		return true;
	--count;
	if (!drawSelectedWord(count & 0x80 ? kBlankObjectList : kInventoryList))
		return false;
	byte index = inventorySlot();
	while (index < listLimit(kInventoryList) && (itemCount(index) & 0x80))
		++index;
	if (index == listLimit(kInventoryList)) {
		index = inventorySlot();
		while (index && (itemCount(index) & 0x80))
			--index;
	}
	_selectedEntries[kInventoryList] = index ? index : 1;
	return true;
}

bool WordWheels::switchWheel() {
	if (_activeList == kInventoryList)
		_activeList = kObjectList;
	clearNeighborRows();
	if (_collapsed) {
		_collapsed = false;
		if (verbMode() & 0x80) {
			if (!drawSelectedWord(kBlankObjectList))
				return false;
			(*_record)[kWheelLock] = 0;
		}
	} else if ((*_record)[kWheelLock] & 0x80) {
		_activeList = _activeList == kVerbList ? (verbMode() ? kInventoryList : kObjectList) : kVerbList;
	}
	return drawRows(_activeList);
}

bool WordWheels::typeLetter(byte code, byte *border) {
	_collapsed = false;
	if (_prefixLength < sizeof(_prefix))
		_prefix[_prefixLength++] = code > 'Z' ? code - ('a' - 'A') : code;
	byte index = _prefixLength == 1 ? 1 : _selectedEntries[_activeList];
	byte count = _prefixLength == 1 ? listLimit(_activeList) : listLimit(_activeList) - index;
	do {
		const byte entry = listBase(_activeList) + index;
		if ((entryValue(entry) & 0x80) == 0) {
			const byte *word;
			uint length;
			if (!lookupEntryWord(entry, word, length))
				return false;
			uint matched = 0;
			while (matched < _prefixLength && matched < length) {
				byte letter = word[matched];
				if (letter > 'Z')
					letter -= 'a' - 'A';
				if (letter != _prefix[matched])
					break;
				++matched;
			}
			if (matched == _prefixLength) {
				_selectedEntries[_activeList] = index;
				_colors[kScreenColumns + columnStart(_activeList) + _prefixLength] = 1;
				return redrawSelection();
			}
		}
		++index;
	} while (--count);
	if (border)
		*border = 2;
	--_prefixLength;
	return true;
}

} // namespace Labyrinth
