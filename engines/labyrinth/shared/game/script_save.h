#ifndef LABYRINTH_SCRIPT_SAVE_H
#define LABYRINTH_SCRIPT_SAVE_H

#include "common/stream.h"
#include "labyrinth/shared/game/interpreter.h"

namespace Labyrinth {

class D88Archive;

namespace Scripts {

class ScriptSave {
public:
	enum { kSlotCount = 4, kRecordSize = 524 };

	explicit ScriptSave(Common::Platform platform) : _platform(platform) {}
	bool loadRecord(const D88Archive &disk, uint slot, ScriptState &state) const;
	bool read(Common::SeekableReadStream &stream, ScriptState &state) const;
	bool write(Common::WriteStream &stream, const ScriptState &state) const;

private:
	Common::Platform _platform;
	bool decode(const byte *record, ScriptState &state) const;
};

}
}

#endif
