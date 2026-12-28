PROJECT_ROOT := ../../..
SHORT_NAME := O
FULL_NAME := Overboard!
CONFIG ?= Release
APP_SOURCES := \
    ../../actor_animation.c \
    ../../actor_contacts.c \
    ../../actor_damage.c \
    ../../actor_definitions.c \
    ../../actor_events.c \
    ../../actor_lifecycle.c \
    ../../actor_models.c \
    ../../actor_motion.c \
    ../../actor_setup.c \
    ../../actor_slots.c \
    ../../archive_files.c \
    ../../arena_rules.c \
    ../../background.c \
    ../../boss_behavior.c \
    ../../collectibles.c \
    ../../collision_slots.c \
    ../../contact_response.c \
    ../../controls.c \
    ../../destruction_effects.c \
    ../../emplacement.c \
    ../../fixed_angles.c \
    ../../frame.c \
    ../../game_camera.c \
    ../../game_clock.c \
    ../../game_main.c \
    ../../grid_effects.c \
    ../../hd.c \
    ../../heap_blocks.c \
    ../../hud.c \
    ../../level_session.c \
    ../../loading.c \
    ../../menu_actions.c \
    ../../menu_controls.c \
    ../../menu_flow.c \
    ../../menu_layout.c \
    ../../model_files.c \
    ../../model_render.c \
    ../../movies.c \
    ../../native_card.c \
    ../../native_cd_toc.c \
    ../../native_heap.c \
    ../../native_runtime.c \
    ../../native_timers.c \
    ../../navigation.c \
    ../../particle_effects.c \
    ../../player_contacts.c \
    ../../player_controls.c \
    ../../player_ship.c \
    ../../polygon_clipping.c \
    ../../polygon_packets.c \
    ../../projectile_motion.c \
    ../../projectile_setup.c \
    ../../results.c \
    ../../round_menus.c \
    ../../scene_effects.c \
    ../../scene_graph.c \
    ../../scene_matrices.c \
    ../../scene_setup.c \
    ../../session.c \
    ../../ship_ai.c \
    ../../sound.c \
    ../../sprite_packets.c \
    ../../terrain_collision.c \
    ../../terrain_render.c \
    ../../texture.c \
    ../../triggers.c \
    ../../view_clipping.c \
    ../../viewport.c \
    ../../weapons.c \
    ../../world_grid.c
APP_DEFINES := -DFULL_NAME='"$(FULL_NAME)"' -DWND_TITLE='"$(FULL_NAME) (xport)"' -DWND_WIDTH=960 -DWND_HEIGHT=720 -DFIELD_RATE=50
WEB_EXCLUDE_FILES := orig/SLES_008.65 DATA/BLANK2.BIN DATA/MOVIE.BIN DATA/FRONT.BIN DATA/GAME.BIN
APP_COMPILE_FLAGS := -include $(PROJECT_ROOT)/src/native_sdk_declarations.h -Wno-unused-parameter
# debug scene saved 167416 bytes across a browser yield
ASYNCIFY_STACK_SIZE := 262144
include ../../../../xport/src/platform/web/Makefile
