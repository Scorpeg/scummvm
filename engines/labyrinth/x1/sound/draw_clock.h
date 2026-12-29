#ifndef LABYRINTH_X1_DRAW_CLOCK_H
#define LABYRINTH_X1_DRAW_CLOCK_H

#include "labyrinth/shared/game/field.h"

namespace Labyrinth {
namespace X1 {

struct SoundService {
	virtual ~SoundService() = default;
	virtual void serviceSound(uint count) = 0;
};

class DrawClock {
public:
	void reset();
	void begin();
	void blend(uint x, uint y);
	uint finish(bool full);
	uint background(bool reset);

private:
	enum {
		kColumns = Scripts::kViewWidth / 2,
		kRows = Scripts::kViewHeight / 2,
		kBudget = 32
	};
	byte _age[kColumns * kRows] = {};
	byte _parts = 0;
	byte _changes = 0;
	uint _ticks = 0;

	void countPart();
	void countChange();
};

}
}

#endif
