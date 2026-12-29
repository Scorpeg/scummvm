#include "labyrinth/x1/sound/draw_clock.h"

namespace Labyrinth {
namespace X1 {

void DrawClock::reset() {
	_parts = _changes = 0;
	_ticks = 0;
	memset(_age, 0, sizeof(_age));
}

void DrawClock::begin() {
	_ticks = 0;
	_changes = 0;
	for (byte &age : _age)
		if (age)
			--age;
}

void DrawClock::countPart() {
	if (!(++_parts & 1))
		return;
	if (_parts < kBudget)
		++_ticks;
	else
		_parts = 0;
}

void DrawClock::countChange() {
	if ((++_changes & 1) && _changes < kBudget)
		++_ticks;
}

void DrawClock::blend(uint x, uint y) {
	_age[x / 2 * kRows + y / 2] = 2;
	countPart();
}

uint DrawClock::background(bool reset) {
	if (reset)
		memset(_age, 0, sizeof(_age));
	return ARRAYSIZE(_age) / 2;
}

uint DrawClock::finish(bool full) {
	if (full)
		return _ticks + background(false);
	if (_parts < kBudget)
		_ticks += kBudget - _parts;
	for (byte age : _age)
		if (age)
			countChange();
	const uint used = _age[ARRAYSIZE(_age) - 1] ? _changes : 0;
	for (uint i = used; i < kBudget; ++i) {
		countPart();
		countChange();
	}
	return _ticks;
}

}
}
