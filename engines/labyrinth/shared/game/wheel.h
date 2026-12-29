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

#ifndef LABYRINTH_WHEEL_H
#define LABYRINTH_WHEEL_H

#include "labyrinth/shared/resources.h"

namespace Labyrinth {

class WordWheels {
public:
	bool open(Bytes &record, const ResidentImage &resident);
	bool drawEntry(Bytes &record, const ResidentImage &resident);
	bool openRoom(Bytes &record, const ResidentImage &resident, byte scene, byte hint, const byte *hidden, uint size);
	bool move(int step);
	bool switchWheel();
	bool typeLetter(byte code, byte *border = nullptr);
	bool accept(byte &verb, byte &object);
	byte inventorySlot() const { return _selectedEntries[kInventoryList]; }

	byte itemCount(byte item) const { return (*_record)[kInventoryOffset + item]; }

	bool removeItem() { return removeItemAt(inventorySlot()); }
	bool removeItemAt(byte item);
	void selectItem(byte item) { _selectedEntries[kInventoryList] = item; }
	bool drawInventoryItem();
	bool addItems(ResidentImage &image, byte item, byte amount);
	void clearPrefix();
	const byte *cells() const { return _cells; }

	const byte *colors() const { return _colors; }

private:
	enum WheelList {
		kVerbList,
		kObjectList,
		kInventoryList,
		kBlankObjectList,
		kListCount
	};
	enum { kCells = 3 * kScreenColumns };
	Bytes *_record = nullptr;
	const ResidentImage *_resident = nullptr;
	byte _activeList = kVerbList;
	byte _selectedEntries[kListCount] = {};
	byte _cells[kCells] = {};
	byte _colors[kCells] = {};
	byte _prefix[10] = {};
	byte _prefixLength = 0;
	bool _collapsed = false;

	bool bindLists(Bytes &record, const ResidentImage &resident);
	byte columnStart(byte group) const;
	byte listLimit(byte group) const;
	byte fieldWidth(byte group) const;
	byte listBase(byte group) const;
	byte verbMode() const;
	byte entryValue(byte index) const;
	bool findAvailableEntry(byte &entry, int step) const;
	bool lookupEntryWord(byte entry, const byte *&word, uint &length) const;
	bool drawWord(byte group, byte entry, byte row);
	bool drawRows(byte group);
	bool drawSelectedWord(byte group);
	void clearNeighborRows();
	bool redrawSelection();
	bool drawObjectSelection();
};

} // namespace Labyrinth

#endif
