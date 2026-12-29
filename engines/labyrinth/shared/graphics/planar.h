#ifndef LABYRINTH_PLANAR_H
#define LABYRINTH_PLANAR_H

#include "common/array.h"

namespace Labyrinth {
namespace Scripts {

class PlanarScreen {
public:
	enum {
		kColumns = 80,
		kWidth = kColumns * 8,
		kHeight = 200,
		kPlanes = 3,
		kTileMagenta = 1 << kPlanes,
		kPlaneSize = kColumns * kHeight,
		kRowStep = 4,
		kGlyphBytes = 16,
		kFirstGlyph = 32
	};

	PlanarScreen();
	void clear();
	void clearRect(uint column, uint y, uint columns, uint height);
	bool drawPicture(const Common::Array<byte> &data, uint column, uint y, uint pos = 0);
	void writeSpan(uint column, uint y, byte bits, byte ink, byte mask = 0);
	void writePlane(uint plane, uint column, uint y, byte value, byte keep = 0);
	byte readPlane(uint plane, uint column, uint y) const;
	const byte *pixels() const { return _pixels.data(); }

private:
	Common::Array<byte> _pixels;
};

struct PictureEvent {
	enum Kind { kImage, kSound, kEnd, kInvalid };
	Kind kind;
	byte value;
};

class PictureSequence {
public:
	bool load(const Common::Array<byte> &data);
	PictureEvent advance(PlanarScreen &screen);
	bool holding() const { return _holding; }

private:
	Common::Array<byte> _data;
	Common::Array<uint> _groups;
	Common::Array<uint> _images;
	uint _commands = 0;
	uint _pos = 0;
	uint _frame = 0;
	bool _holding = false;

	bool loadTables();
	bool draw(PlanarScreen &screen, uint column, uint row, byte selector);
};

}
}

#endif
