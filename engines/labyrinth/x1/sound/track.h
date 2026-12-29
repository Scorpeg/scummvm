#ifndef LABYRINTH_X1_TRACK_H
#define LABYRINTH_X1_TRACK_H

#include "labyrinth/shared/sound/track_player.h"

namespace Labyrinth {
namespace X1 {

class PsgPlayer : public Scripts::TrackPlayer {
public:
	explicit PsgPlayer(Scripts::SoundPort &port) : TrackPlayer(port, true) {}

private:
	Scripts::SoundTables selectTables(Scripts::TrackBank bank) const override;
	void reset() override;
	void keyOff() override;
	void event(uint index, byte pitch) override;
	void voice(uint index, byte value) override;
	void volume(uint index) override {}
	void finishTick() override;
	void release(Channel &channel);
	void envelope(Channel &channel);
	byte ceiling(const Channel &channel) const;
};

}
}

#endif
