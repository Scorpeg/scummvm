#ifndef LABYRINTH_GAME_CONSOLE_H
#define LABYRINTH_GAME_CONSOLE_H

#include "gui/debugger.h"

namespace Labyrinth {

class GameConsole : public GUI::Debugger {
public:
	GameConsole(const char *const *items, uint count, uint limit);
	bool hasJump() const { return _pending; }
	byte takeJump() { _pending = false; return _scene; }

protected:
	bool _capture = true;
	bool _pending = false;
	byte _scene = 0;
	static int readNumber(const char *text);
	static Common::String readName(int argc, const char **argv, int &number);
	virtual bool cmdScene(int argc, const char **argv) = 0;
	virtual void setCapture(bool enabled) = 0;
	virtual bool giveItem(byte item, byte amount) = 0;

private:
	const char *const *_items;
	uint _count;
	uint _limit;
	bool cmdGive(int argc, const char **argv);
	bool cmdGoblin(int argc, const char **argv);
};

class TravelConsole : public GameConsole {
public:
	TravelConsole(const char *const *items, uint count, const char *const *rooms, uint total, bool letters);

protected:
	virtual byte currentScene() const = 0;
	virtual void interrupt() {}

private:
	const char *const *_rooms;
	uint _total;
	bool _letters;
	bool cmdScene(int argc, const char **argv) override;
	Common::String mapName(uint id) const;
};

}

#endif
