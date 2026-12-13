# BeatChess (SDL version) for MS-DOS / FreeDOS -- DJGPP, 32-bit DPMI
#
#   make            beatchess.exe with CWSDPMI built in (runs on plain DOS),
#                   the engines (GNU Chess, Stockfish, Crafty) in build/engines,
#                   and build/dist/BCHESS: game + ENGINES\ to copy to a DOS disk
#   make msdos_original
#                   beatchess.exe that needs CWSDPMI.EXE next to it (or any
#                   other DPMI host: Windows 9x, HDPMI32, ...)
#   make dist       build/dist/BCHESS: the folder to copy to a DOS disk
#   make run        run the dist folder in DOSBox
#   make clean
#
# Needs a DJGPP cross compiler on the PATH (i586-pc-msdosdjgpp-g++; prebuilt:
# https://github.com/andrewwutw/build-djgpp/releases), or Docker, which gets
# the djfdyuruiry/djgpp image instead. Plus GNU make. Everything else is in
# this folder except Crafty, which is cloned once (see "the engines"):
#
#   SDL3/         SDL3 source with its DOS port (VESA video, Sound Blaster,
#                 keyboard, INT 33h mouse, cooperative threads), compiled
#                 here into build/libSDL3.a; no CMake.
#   sdl3-config/  the two headers SDL's CMake would generate, for DJGPP.
#   cwsdpmi/      CWSDPMI r7, the DPMI host (CWSDSTUB.EXE goes in front).
#   compat/       SDL2/SDL.h, SDL2/SDL_ttf.h, SDL2/SDL_mixer.h and pthread.h:
#                 what beatchess_sdl.cpp uses, mapped onto SDL3;
#                 stb_truetype.h for the fonts.
#   dos_compat.c  the code behind compat/ (threads, textures, fonts, sound)
#   dos_video.c   VESA mode choice (BEATCHESS_VIDEO=WxHxBPP)
#   xboard_dos.cpp  runs an engine program for each move
#   engines/      GNU Chess and Stockfish sources, Crafty's DOS patch
#   dos_stubs.cpp two Zenamp-only symbols
#
# The game is the normal BeatChess SDL source (..), unchanged apart from a
# few #ifdef __DJGPP__ lines in beatchess_sdl.cpp and xboard.cpp.

SRC     := ..
SDL     := SDL3
BUILD   := build

DOS_TARGET      = beatchess.exe
COFF_TARGET     = $(BUILD)/beatchess.coff
SDL3_LIB        = $(BUILD)/libSDL3.a

DJGPP_IMAGE = djfdyuruiry/djgpp
USER_ID  = $(shell id -u)
GROUP_ID = $(shell id -g)

CROSS ?= i586-pc-msdosdjgpp-
ifeq ($(origin DOCKER),undefined)
DOCKER := $(if $(shell command -v $(CROSS)gcc 2>/dev/null),0,1)
endif

ifeq ($(DOCKER),1)
# The whole BeatChess tree is mounted, so .. is reachable. Inside the image
# the DJGPP tools have no prefix; make runs there with DOCKER=0.
RUN      = docker run --rm -v $(abspath ..):/src:z -w /src/msdos -u $(USER_ID):$(GROUP_ID) $(DJGPP_IMAGE) /bin/sh -c
CC_DOS   = gcc
CXX_DOS  = g++
AR_DOS   = ar
EXE2COFF = exe2coff
else
CC_DOS   = $(CROSS)gcc
CXX_DOS  = $(CROSS)g++
AR_DOS   = $(CROSS)ar
EXE2COFF = $(shell command -v $(CROSS)exe2coff 2>/dev/null || echo $(dir $(shell command -v $(CROSS)gcc))../i586-pc-msdosdjgpp/bin/exe2coff)
endif

# The game, the engines, and build/dist/BCHESS with both, ready to run.
all: dist
	@echo
	@echo "Game:    $(DOS_TARGET)  (finds the engines in $(ENG_OUT))"
	@echo "To copy: $(BUILD)/dist/BCHESS  (BCHESS.EXE + ENGINES\\)"

# ---------------------------------------------------------------- SDL3
SDL_CFLAGS = -O2 -DNDEBUG -fno-strict-aliasing -w \
             -DSDL_BUILD_MAJOR_VERSION=3 -DSDL_BUILD_MINOR_VERSION=5 -DSDL_BUILD_MICRO_VERSION=0 \
             -DSDL_STATIC_LIB -DUSING_GENERATED_CONFIG_H \
             -Isdl3-config/build_config -Isdl3-config -I$(SDL)/include -I$(SDL)/src \
             -idirafter $(SDL)/src/video/khronos

# The SDL3 sources for DJGPP (what SDL's own build compiles for this target).
SDL_SRCS = \
  src/SDL.c \
  src/SDL_assert.c \
  src/SDL_error.c \
  src/SDL_guid.c \
  src/SDL_hashtable.c \
  src/SDL_hints.c \
  src/SDL_list.c \
  src/SDL_log.c \
  src/SDL_properties.c \
  src/SDL_utils.c \
  src/atomic/SDL_atomic.c \
  src/atomic/SDL_spinlock.c \
  src/audio/SDL_audio.c \
  src/audio/SDL_audiocvt.c \
  src/audio/SDL_audiodev.c \
  src/audio/SDL_audioqueue.c \
  src/audio/SDL_audioresample.c \
  src/audio/SDL_audiotypecvt.c \
  src/audio/SDL_mixer.c \
  src/audio/SDL_wave.c \
  src/audio/disk/SDL_diskaudio.c \
  src/audio/dos/SDL_dosaudio_sb.c \
  src/audio/dummy/SDL_dummyaudio.c \
  src/camera/SDL_camera.c \
  src/camera/dummy/SDL_camera_dummy.c \
  src/core/SDL_core_unsupported.c \
  src/core/dos/SDL_dos.c \
  src/core/dos/SDL_dos_scheduler.c \
  src/cpuinfo/SDL_cpuinfo.c \
  src/dialog/SDL_dialog.c \
  src/dialog/dummy/SDL_dummydialog.c \
  src/dynapi/SDL_dynapi.c \
  src/events/SDL_categories.c \
  src/events/SDL_clipboardevents.c \
  src/events/SDL_displayevents.c \
  src/events/SDL_dropevents.c \
  src/events/SDL_events.c \
  src/events/SDL_eventwatch.c \
  src/events/SDL_keyboard.c \
  src/events/SDL_keymap.c \
  src/events/SDL_keysym_to_keycode.c \
  src/events/SDL_keysym_to_scancode.c \
  src/events/SDL_mouse.c \
  src/events/SDL_notificationevents.c \
  src/events/SDL_pen.c \
  src/events/SDL_quit.c \
  src/events/SDL_scancode_tables.c \
  src/events/SDL_touch.c \
  src/events/SDL_windowevents.c \
  src/events/imKStoUCS.c \
  src/filesystem/SDL_filesystem.c \
  src/filesystem/dos/SDL_sysfilesystem.c \
  src/filesystem/posix/SDL_sysfsops.c \
  src/gpu/SDL_gpu.c \
  src/gpu/xr/SDL_gpu_openxr.c \
  src/gpu/xr/SDL_openxrdyn.c \
  src/haptic/SDL_haptic.c \
  src/haptic/dummy/SDL_syshaptic.c \
  src/hidapi/SDL_hidapi.c \
  src/io/SDL_asyncio.c \
  src/io/SDL_iostream.c \
  src/io/generic/SDL_asyncio_generic.c \
  src/joystick/SDL_gamepad.c \
  src/joystick/SDL_joystick.c \
  src/joystick/SDL_steam_virtual_gamepad.c \
  src/joystick/controller_type.c \
  src/joystick/dos/SDL_sysjoystick.c \
  src/joystick/virtual/SDL_virtualjoystick.c \
  src/libm/e_atan2.c \
  src/libm/e_exp.c \
  src/libm/e_fmod.c \
  src/libm/e_log.c \
  src/libm/e_log10.c \
  src/libm/e_pow.c \
  src/libm/e_rem_pio2.c \
  src/libm/e_sqrt.c \
  src/libm/k_cos.c \
  src/libm/k_rem_pio2.c \
  src/libm/k_sin.c \
  src/libm/k_tan.c \
  src/libm/s_atan.c \
  src/libm/s_copysign.c \
  src/libm/s_cos.c \
  src/libm/s_fabs.c \
  src/libm/s_floor.c \
  src/libm/s_isinf.c \
  src/libm/s_isinff.c \
  src/libm/s_isnan.c \
  src/libm/s_isnanf.c \
  src/libm/s_modf.c \
  src/libm/s_scalbn.c \
  src/libm/s_sin.c \
  src/libm/s_tan.c \
  src/loadso/dummy/SDL_sysloadso.c \
  src/locale/SDL_locale.c \
  src/locale/dummy/SDL_syslocale.c \
  src/main/SDL_main_callbacks.c \
  src/main/SDL_runapp.c \
  src/main/dos/SDL_sysmain_runapp.c \
  src/main/generic/SDL_sysmain_callbacks.c \
  src/misc/SDL_libusb.c \
  src/misc/SDL_url.c \
  src/misc/dummy/SDL_sysurl.c \
  src/notification/SDL_notification.c \
  src/notification/dummy/SDL_dummynotification.c \
  src/power/SDL_power.c \
  src/process/SDL_process.c \
  src/process/dummy/SDL_dummyprocess.c \
  src/render/SDL_render.c \
  src/render/SDL_render_unsupported.c \
  src/render/SDL_yuv_sw.c \
  src/render/direct3d/SDL_render_d3d.c \
  src/render/direct3d/SDL_shaders_d3d.c \
  src/render/direct3d11/SDL_render_d3d11.c \
  src/render/direct3d11/SDL_shaders_d3d11.c \
  src/render/direct3d12/SDL_render_d3d12.c \
  src/render/direct3d12/SDL_shaders_d3d12.c \
  src/render/gpu/SDL_pipeline_gpu.c \
  src/render/gpu/SDL_render_gpu.c \
  src/render/gpu/SDL_shaders_gpu.c \
  src/render/ngage/SDL_render_ngage.c \
  src/render/opengl/SDL_render_gl.c \
  src/render/opengl/SDL_shaders_gl.c \
  src/render/opengles/SDL_render_gles.c \
  src/render/opengles2/SDL_render_gles2.c \
  src/render/opengles2/SDL_shaders_gles2.c \
  src/render/ps2/SDL_render_ps2.c \
  src/render/psp/SDL_render_psp.c \
  src/render/software/SDL_blendfillrect.c \
  src/render/software/SDL_blendline.c \
  src/render/software/SDL_blendpoint.c \
  src/render/software/SDL_drawline.c \
  src/render/software/SDL_drawpoint.c \
  src/render/software/SDL_render_sw.c \
  src/render/software/SDL_triangle.c \
  src/render/vitagxm/SDL_render_vita_gxm.c \
  src/render/vitagxm/SDL_render_vita_gxm_memory.c \
  src/render/vitagxm/SDL_render_vita_gxm_tools.c \
  src/render/vulkan/SDL_render_vulkan.c \
  src/render/vulkan/SDL_shaders_vulkan.c \
  src/sensor/SDL_sensor.c \
  src/sensor/dummy/SDL_dummysensor.c \
  src/stdlib/SDL_crc16.c \
  src/stdlib/SDL_crc32.c \
  src/stdlib/SDL_getenv.c \
  src/stdlib/SDL_iconv.c \
  src/stdlib/SDL_malloc.c \
  src/stdlib/SDL_memcpy.c \
  src/stdlib/SDL_memmove.c \
  src/stdlib/SDL_memset.c \
  src/stdlib/SDL_mslibc.c \
  src/stdlib/SDL_murmur3.c \
  src/stdlib/SDL_qsort.c \
  src/stdlib/SDL_random.c \
  src/stdlib/SDL_stdlib.c \
  src/stdlib/SDL_string.c \
  src/stdlib/SDL_strtokr.c \
  src/storage/SDL_storage.c \
  src/storage/generic/SDL_genericstorage.c \
  src/thread/SDL_thread.c \
  src/thread/dos/SDL_sysmutex.c \
  src/thread/dos/SDL_syssem.c \
  src/thread/dos/SDL_systhread.c \
  src/thread/dos/SDL_systls.c \
  src/thread/generic/SDL_syscond.c \
  src/thread/generic/SDL_sysrwlock.c \
  src/time/SDL_time.c \
  src/time/unix/SDL_systime.c \
  src/timer/SDL_timer.c \
  src/timer/dos/SDL_systimer.c \
  src/tray/SDL_tray_utils.c \
  src/tray/dummy/SDL_tray.c \
  src/video/SDL_RLEaccel.c \
  src/video/SDL_blit.c \
  src/video/SDL_blit_0.c \
  src/video/SDL_blit_1.c \
  src/video/SDL_blit_A.c \
  src/video/SDL_blit_N.c \
  src/video/SDL_blit_auto.c \
  src/video/SDL_blit_copy.c \
  src/video/SDL_blit_slow.c \
  src/video/SDL_bmp.c \
  src/video/SDL_clipboard.c \
  src/video/SDL_egl.c \
  src/video/SDL_fillrect.c \
  src/video/SDL_pixels.c \
  src/video/SDL_rect.c \
  src/video/SDL_rotate.c \
  src/video/SDL_stb.c \
  src/video/SDL_stretch.c \
  src/video/SDL_surface.c \
  src/video/SDL_video.c \
  src/video/SDL_video_unsupported.c \
  src/video/SDL_vulkan_utils.c \
  src/video/SDL_yuv.c \
  src/video/dos/SDL_dosevents.c \
  src/video/dos/SDL_dosframebuffer.c \
  src/video/dos/SDL_dosmodes.c \
  src/video/dos/SDL_dosmouse.c \
  src/video/dos/SDL_dosvideo.c \
  src/video/dummy/SDL_nullevents.c \
  src/video/dummy/SDL_nullframebuffer.c \
  src/video/dummy/SDL_nullvideo.c \
  src/video/yuv2rgb/yuv_rgb_lsx.c \
  src/video/yuv2rgb/yuv_rgb_sse.c \
  src/video/yuv2rgb/yuv_rgb_std.c

SDL_OBJS = $(addprefix $(BUILD)/sdl/,$(SDL_SRCS:.c=.o))

$(BUILD)/sdl/%.o: $(SDL)/%.c
	@mkdir -p $(dir $@)
	$(CC_DOS) $(SDL_CFLAGS) -MMD -MP -c $< -o $@

-include $(SDL_OBJS:.o=.d)

$(SDL3_LIB): $(SDL_OBJS)
	rm -f $@
	$(AR_DOS) rcs $@ $(SDL_OBJS)

sdl3: $(SDL3_LIB)

# ---------------------------------------------------------------- the game
# compat/ comes first: the sources' #include <SDL2/SDL.h>, <SDL2/SDL_ttf.h>,
# <SDL2/SDL_mixer.h> and <pthread.h> find the SDL3-based versions.
# -UMSDOS: DJGPP defines MSDOS, which selects the old Allegro build's code
# paths in beatchess.h/.cpp; this build is the SDL one (SDL_BUILD).
# math_compat.h: DJGPP's libm has no fmin/fmax/fminf.
# DEPTH: the AI's deepest search (MAX_CHESS_DEPTH, 4 as on Linux/Windows).
# It deepens step by step and moves with the deepest finished step, so a slow
# machine just plays from shallower searches.
DEPTH   ?= 4
OPT      = -O2 -march=i486 -mtune=i586 -fomit-frame-pointer
DEFS     = -DSDL_BUILD -UMSDOS -DBEATCHESS_COOP_THREADS -DMAX_CHESS_DEPTH=$(DEPTH)
CXXFLAGS = -std=gnu++17 $(OPT) $(DEFS) -fpermissive -w -include $(SRC)/math_compat.h -Icompat -I$(SDL)/include -I$(SRC)
CFLAGS   = -std=gnu99 $(OPT) $(DEFS) -w -I. -I$(SDL)/include
LDFLAGS  = -s

# The SDL build's sources (see ../Makefile.sdl). xboard.cpp only gives its
# FEN and move parsing on DOS; xboard_dos.cpp runs the engines.
GAME_SRCS = beatchess_sdl.cpp beatchess.cpp chess_ai_move.cpp pgn.cpp chess_sound.cpp xboard.cpp
DOS_CXXSRCS = xboard_dos.cpp dos_stubs.cpp
DOS_CSRCS = dos_compat.c dos_video.c

OBJS = $(addprefix $(BUILD)/obj/,$(GAME_SRCS:.cpp=.o)) \
       $(addprefix $(BUILD)/obj/,$(DOS_CXXSRCS:.cpp=.o)) \
       $(addprefix $(BUILD)/obj/,$(DOS_CSRCS:.c=.o))

$(BUILD)/obj/%.o: $(SRC)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX_DOS) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/obj/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX_DOS) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/obj/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC_DOS) $(CFLAGS) -MMD -MP -c $< -o $@

-include $(OBJS:.o=.d)

ifneq ($(DOCKER),1)
$(BUILD)/beatchess-go32.exe: $(OBJS) $(SDL3_LIB)
	$(CXX_DOS) $(OBJS) $(OPT) $(LDFLAGS) -o $@ $(SDL3_LIB) -lm
endif

ifeq ($(DOCKER),1)
pull-djgpp:
	docker pull $(DJGPP_IMAGE)

# Everything that needs the compiler happens in the container.
$(BUILD)/beatchess-go32.exe $(COFF_TARGET): FORCE | pull-djgpp
	$(RUN) "make DOCKER=0 CROSS= CC_DOS=gcc CXX_DOS=g++ AR_DOS=ar EXE2COFF=exe2coff DEPTH=$(DEPTH) $(COFF_TARGET)"

FORCE:
.PHONY: pull-djgpp FORCE
else
$(COFF_TARGET): $(BUILD)/beatchess-go32.exe
	cp $< $(BUILD)/bchess.exe
	cd $(BUILD) && $(EXE2COFF) bchess.exe && mv bchess beatchess.coff && rm bchess.exe
endif

# ---------------------------------------------------------------- the engines
# Each engine is its own DOS program in ENGINES\ next to BCHESS.EXE; the game
# runs it once per move (xboard_dos.cpp). "make ENGINE_LIST=..." picks which.
#
#   GNUCHESS.EXE  GNU Chess 6.2.7's engine (UCI)   engines/gnuchess  (GPLv3)
#   STOCKFSH.EXE  Stockfish 11 (UCI)               engines/stockfish (GPLv3)
#   CRAFTY.EXE    Crafty 25.6 (XBoard)             fetched, see below
#
# The sources here carry small "DOS (DJGPP)" changes: one thread, no
# Syzygy tablebases (no mmap), a bigger stack, and the search never polled
# for input (the commands come from a file).
#
# Crafty's license lets anyone use it but not redistribute its source, so it
# isn't copied here: it is cloned from GitHub at a fixed commit and
# engines/crafty/crafty-dos.patch applied (needs git and the network once;
# or point CRAFTY_SRC at a checkout of that commit). "make ENGINE_LIST=
# 'gnuchess stockfish'" leaves it out.
ENGINE_LIST ?= gnuchess stockfish crafty
ENG_BUILD    = $(BUILD)/eng
ENG_OUT      = $(BUILD)/engines
engine_exe_gnuchess  = $(ENG_OUT)/GNUCHESS.EXE
engine_exe_stockfish = $(ENG_OUT)/STOCKFSH.EXE
engine_exe_crafty    = $(ENG_OUT)/CRAFTY.EXE
ENGINE_EXES = $(foreach e,$(ENGINE_LIST),$(engine_exe_$(e)))

ENG_OPT = -O2 -march=i486 -mtune=i586 -fomit-frame-pointer -DNDEBUG -w

# Stockfish 11: the last version with the classical evaluation, so no
# multi-megabyte neural network file to load on a DOS machine.
SF_DIR  = engines/stockfish/src
SF_SRCS = $(notdir $(wildcard $(SF_DIR)/*.cpp)) syzygy/tbprobe.cpp
SF_OBJS = $(addprefix $(ENG_BUILD)/obj-sf/,$(SF_SRCS:.cpp=.o))
$(ENG_BUILD)/obj-sf/%.o: $(SF_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX_DOS) -std=gnu++11 $(ENG_OPT) -MMD -MP -c $< -o $@

# GNU Chess 6: its engine part only (Fruit-based, UCI), as "gnuchess --uci".
GC_DIR  = engines/gnuchess
GC_SRCS = $(addprefix engine/,$(notdir $(wildcard $(GC_DIR)/engine/*.cpp))) dos_main.cpp
GC_OBJS = $(addprefix $(ENG_BUILD)/obj-gc/,$(GC_SRCS:.cpp=.o))
$(ENG_BUILD)/obj-gc/%.o: $(GC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX_DOS) -std=gnu++11 $(ENG_OPT) -I$(GC_DIR) -I$(GC_DIR)/engine -MMD -MP -c $< -o $@

# Crafty 25.6 (github.com/MichaelB7/Crafty), one translation unit.
CRAFTY_REPO   = https://github.com/MichaelB7/Crafty
CRAFTY_COMMIT = 5501aa243bcb5fcf170791dd240017675960d152
CRAFTY_SRC   ?= $(BUILD)/crafty-src
$(CRAFTY_SRC)/src/crafty.c:
	rm -rf $(CRAFTY_SRC)
	git clone -q $(CRAFTY_REPO) $(CRAFTY_SRC)
	git -C $(CRAFTY_SRC) checkout -q $(CRAFTY_COMMIT)
	git -C $(CRAFTY_SRC) apply $(abspath engines/crafty/crafty-dos.patch)
$(ENG_BUILD)/obj-crafty/crafty.o: $(CRAFTY_SRC)/src/crafty.c engines/crafty/dos_types.h
	@mkdir -p $(dir $@)
	$(CC_DOS) $(ENG_OPT) -DUNIX -DCPUS=1 -include engines/crafty/dos_types.h -c $< -o $@

-include $(SF_OBJS:.o=.d) $(GC_OBJS:.o=.d)

ifneq ($(DOCKER),1)
$(ENG_BUILD)/stockfsh-go32.exe: $(SF_OBJS)
	$(CXX_DOS) $(SF_OBJS) $(LDFLAGS) -o $@ -lm
$(ENG_BUILD)/gnuchess-go32.exe: $(GC_OBJS)
	$(CXX_DOS) $(GC_OBJS) $(LDFLAGS) -o $@ -lm
$(ENG_BUILD)/crafty-go32.exe: $(ENG_BUILD)/obj-crafty/crafty.o
	$(CC_DOS) $< $(LDFLAGS) -o $@ -lm
$(ENG_BUILD)/%.coff: $(ENG_BUILD)/%-go32.exe
	cp $< $(ENG_BUILD)/$*.exe
	cd $(ENG_BUILD) && $(EXE2COFF) $*.exe && mv $* $*.coff && rm $*.exe
else
# Crafty's source is fetched on the host (git); the compiling happens in the container.
$(ENG_BUILD)/crafty.coff: $(CRAFTY_SRC)/src/crafty.c
$(ENG_BUILD)/%.coff: FORCE | pull-djgpp
	$(RUN) "make DOCKER=0 CROSS= CC_DOS=gcc CXX_DOS=g++ AR_DOS=ar EXE2COFF=exe2coff $@"
endif

# CWSDPMI's stub in front of each (it uses the game's DPMI host when run from it).
$(ENG_OUT)/STOCKFSH.EXE: $(ENG_BUILD)/stockfsh.coff
$(ENG_OUT)/GNUCHESS.EXE: $(ENG_BUILD)/gnuchess.coff
$(ENG_OUT)/CRAFTY.EXE:   $(ENG_BUILD)/crafty.coff
$(ENGINE_EXES):
	@mkdir -p $(ENG_OUT)
	cat cwsdpmi/bin/CWSDSTUB.EXE $< > $@

engines: $(ENGINE_EXES)

# ---------------------------------------------------------------- DPMI host
# Needs CWSDPMI.EXE (or another DPMI host) at run time.
msdos_original: $(BUILD)/beatchess-go32.exe
	cp $(BUILD)/beatchess-go32.exe $(DOS_TARGET)
	cp cwsdpmi/bin/CWSDPMI.EXE .

# CWSDPMI's stub in front: one file that runs on plain DOS.
msdos_embedded: $(COFF_TARGET)
	cat cwsdpmi/bin/CWSDSTUB.EXE $(COFF_TARGET) > $(DOS_TARGET)
	chmod +x $(DOS_TARGET)
	@echo "Created $(DOS_TARGET) with embedded DPMI extender"

msdos: msdos_embedded

# ---------------------------------------------------------------- packaging
# build/dist/BCHESS: the game, ENGINES\ and the texts, to copy to a DOS disk.
dist: msdos_embedded engines
	rm -rf $(BUILD)/dist && mkdir -p $(BUILD)/dist/BCHESS
	cp $(DOS_TARGET) $(BUILD)/dist/BCHESS/BCHESS.EXE
	sed 's/$$/\r/' README.md > $(BUILD)/dist/BCHESS/README.TXT
	if [ -n "$(strip $(ENGINE_EXES))" ]; then \
	  mkdir -p $(BUILD)/dist/BCHESS/ENGINES && cp $(ENGINE_EXES) $(BUILD)/dist/BCHESS/ENGINES/; fi
	sed 's/$$/\r/' engines/README.md > $(BUILD)/dist/BCHESS/ENGINES.TXT
	sed 's/$$/\r/' engines/stockfish/Copying.txt > $(BUILD)/dist/BCHESS/COPYING.TXT
	@echo "Created $(BUILD)/dist/BCHESS"

# DOSBox on the dist folder as C:
run: dist
	printf '[cpu]\ncore=dynamic\ncputype=pentium_slow\ncycles=max\n[dosbox]\nmachine=svga_s3\nmemsize=64\n[sblaster]\nsbtype=sb16\n[autoexec]\nmount c $(abspath $(BUILD)/dist/BCHESS)\nc:\nSET BLASTER=A220 I7 D1 H5 T6\nBCHESS.EXE\n' > $(BUILD)/dosbox.conf
	dosbox -conf $(BUILD)/dosbox.conf

clean:
	rm -rf $(BUILD) $(DOS_TARGET) CWSDPMI.EXE

.PHONY: all sdl3 msdos msdos_original msdos_embedded engines dist run clean
