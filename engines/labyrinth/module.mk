MODULE := engines/labyrinth

MODULE_OBJS := \
	actor_actions.o \
	actor_motion.o \
	actor_pose.o \
	character.o \
	debugger.o \
	game_audio.o \
	goblin.o \
	input.o \
	labyrinth.o \
	loader_c64.o \
	logo_audio.o \
	logo_score.o \
	media.o \
	media_detection.o \
	metaengine.o \
	movement.o \
	playfield.o \
	raster.o \
	renderer_c64.o \
	resident_video.o \
	resources.o \
	room.o \
	room_display.o \
	room_script.o \
	scene_controller.o \
	scene_state.o \
	scene_entry.o \
	screen_c64.o \
	score.o \
	startup.o \
	startup_clock.o \
	savegame.o \
	state.o \
	text.o \
	town.o \
	town_printer.o \
	wheel.o \
	rooms/movie_begins.o \
	rooms/labyrinth_entry.o \
	rooms/goblin_village.o \
	rooms/bog_of_eternal_stench.o \
	rooms/brick_hallway.o \
	rooms/alph_and_ralph.o \
	rooms/wall_of_hands.o \
	rooms/stone_corridor.o \
	rooms/hedge_maze.o \
	rooms/persecution_of_ludo.o \
	rooms/door_knockers.o \
	rooms/outer_hedge_maze.o \
	rooms/stone_faces.o \
	rooms/forest.o \
	rooms/wise_mans_garden.o

ifeq ($(ENABLE_LABYRINTH), DYNAMIC_PLUGIN)
PLUGIN := 1
endif
include $(srcdir)/rules.mk
DETECT_OBJS += $(MODULE)/detection.o

ifneq ($(ENABLE_LABYRINTH), STATIC_PLUGIN)
DETECT_OBJS += $(MODULE)/media.o
DETECT_OBJS += $(MODULE)/media_detection.o
endif
