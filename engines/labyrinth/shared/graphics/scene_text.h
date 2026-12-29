#ifndef LABYRINTH_SCENE_TEXT_H
#define LABYRINTH_SCENE_TEXT_H

#include "labyrinth/shared/game/word_wheels.h"
#include "labyrinth/shared/graphics/planar.h"

namespace Labyrinth {
namespace Scripts {

class SceneText {
public:
	SceneText(PlanarScreen &screen, const SceneData &scene, const ScriptState &state);
	virtual ~SceneText() = default;
	void clearRows();
	bool drawError(bool sharp, bool page);
	bool drawSlot(bool sharp, bool saving, bool selected);
	bool drawTime(bool sharp);
	bool drawItem(byte column, byte row, byte code, byte count);
	bool print(const Data &program, uint pos);
	bool drawWheels(const WordWheels &wheels, uint mask);
	bool drawString(const byte *text, uint size, byte x, byte y, byte ink);

protected:
	PlanarScreen &_screen;
	const SceneData &_scene;
	const ScriptState &_state;

	virtual void paintGlyph(const byte *glyph, byte column, byte row, byte ink) = 0;
	virtual byte lineStart() const { return 2; }
	byte _margin = 0;

private:
	byte _column = 0;
	byte _row = 0;
	byte _ink = 0;

	void glyph(byte code);
	void number(byte value);
	bool string(const byte *&text, const byte *end);
	bool indexed(byte selector);
};

}
}

#endif
