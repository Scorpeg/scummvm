MODULE := engines/labyrinth

MODULE_OBJS := \
	debugger.o \
	game/actor_actions.o \
	game/actor_motion.o \
	game/actor_pose.o \
	game/character.o \
	game/goblin.o \
	game/movement.o \
	game/room.o \
	game/room_script.o \
	game/savegame.o \
	game/scene_controller.o \
	game/scene_entry.o \
	game/scene_state.o \
	game/state.o \
	game/wheel.o \
	sound/apple2/speaker.o \
	graphics/apple2/display.o \
	graphics/apple2/intro.o \
	graphics/apple2/slots.o \
	graphics/apple2/title.o \
	graphics/c64/intro.o \
	graphics/c64/playfield.o \
	graphics/c64/raster.o \
	graphics/c64/renderer.o \
	graphics/c64/resident_video.o \
	graphics/c64/room_display.o \
	graphics/c64/screen.o \
	graphics/c64/startup_clock.o \
	input.o \
	labyrinth.o \
	loaders/apple2.o \
	loaders/apple_rooms.o \
	loaders/apple_scenes.o \
	loaders/apple_town.o \
	loaders/c64.o \
	loaders/media.o \
	loaders/media_detection.o \
	metaengine.o \
	resources.o \
	rooms/alph_and_ralph.o \
	rooms/bog_of_eternal_stench.o \
	rooms/brick_hallway.o \
	rooms/door_knockers.o \
	rooms/forest.o \
	rooms/goblin_village.o \
	rooms/underground.o \
	rooms/final_confrontation.o \
	rooms/upside_down_room.o \
	rooms/goblin_castle.o \
	rooms/secret_corridor.o \
	rooms/hedge_maze.o \
	rooms/labyrinth_entry.o \
	rooms/movie_begins.o \
	rooms/outer_hedge_maze.o \
	rooms/persecution_of_ludo.o \
	rooms/stone_corridor.o \
	rooms/stone_faces.o \
	rooms/wall_of_hands.o \
	rooms/wise_mans_garden.o \
	sound/c64/logo_audio.o \
	sound/c64/logo_score.o \
	sound/c64/score.o \
	sound/c64/sid.o \
	startup.o \
	town/text.o \
	town/town.o \
	town/town_printer.o

ifeq ($(ENABLE_LABYRINTH), DYNAMIC_PLUGIN)
PLUGIN := 1
endif
include $(srcdir)/rules.mk
DETECT_OBJS += $(MODULE)/detection.o

ifneq ($(ENABLE_LABYRINTH), STATIC_PLUGIN)
DETECT_OBJS += $(MODULE)/loaders/media.o
DETECT_OBJS += $(MODULE)/loaders/media_detection.o
endif
