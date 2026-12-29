#include "common/crc.h"
#include "common/ptr.h"
#include "labyrinth/shared/game/field.h"
#include "labyrinth/shared/game/script_save.h"
#include "labyrinth/shared/loaders/d88.h"

namespace Labyrinth {
namespace Scripts {

namespace {

enum {
	kSaveTag = MKTAG('L', 'B', 'S', 'G'),
	kSaveVersion = 1,
	kPayloadSize = ScriptSave::kRecordSize + 1,
	kMediaSize = 1024,
	kLayers = 4
};

}

bool ScriptSave::decode(const byte *record, ScriptState &state) const {
	ScriptState restored;
	if (!restored.restore(record, kRecordSize) || restored.layer >= kLayers ||
	    restored.x >= kFieldWidth || restored.camera > kFieldWidth - kViewWidth)
		return false;
	restored.seed = state.seed;
	state = restored;
	return true;
}

bool ScriptSave::loadRecord(const D88Archive &disk, uint slot, ScriptState &state) const {
	if (slot > kSlotCount)
		return false;
	Common::ScopedPtr<Common::SeekableReadStream> stream(disk.openRecord(slot));
	byte record[kRecordSize];
	if (!stream || stream->size() != kMediaSize || stream->read(record, sizeof(record)) != sizeof(record) ||
	    !decode(record, state))
		return false;
	if (!slot)
		state.ticks = kInitialTicks;
	return true;
}

bool ScriptSave::read(Common::SeekableReadStream &stream, ScriptState &state) const {
	if (stream.readUint32BE() != kSaveTag || stream.readByte() != kSaveVersion ||
	    stream.readByte() != _platform || stream.readUint16LE() != kPayloadSize)
		return false;
	byte data[kPayloadSize];
	if (stream.read(data, kPayloadSize) != kPayloadSize)
		return false;
	const uint32 crc = stream.readUint32LE();
	if (stream.err() || stream.eos() || crc != Common::CRC32().crcFast(data, kPayloadSize) || !decode(data, state))
		return false;
	state.seed = data[kRecordSize];
	return true;
}

bool ScriptSave::write(Common::WriteStream &stream, const ScriptState &state) const {
	byte data[kPayloadSize];
	state.save(data);
	ScriptState check;
	if (!decode(data, check))
		return false;
	data[kRecordSize] = state.seed;
	stream.writeUint32BE(kSaveTag);
	stream.writeByte(kSaveVersion);
	stream.writeByte(_platform);
	stream.writeUint16LE(kPayloadSize);
	stream.write(data, kPayloadSize);
	stream.writeUint32LE(Common::CRC32().crcFast(data, kPayloadSize));
	return !stream.err();
}

}
}
