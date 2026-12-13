/*
 * dos_stubs.cpp -- what the MS-DOS build links in place of xboard.cpp and
 * beatchess_draw.cpp.
 *
 * External engines (GNU Chess, Stockfish, Crafty) run as child processes
 * talking over pipes, which DOS doesn't have; every side uses the built-in
 * BeatChess AI. The engine menu still opens and lists the engines as not
 * available.
 */
#include "../xboard_engine.h"
#include <string.h>

bool xboard_engine_init(XBoardEngine *eng, const char *cmd)     { (void)cmd; memset(eng, 0, sizeof(*eng)); return false; }
bool xboard_engine_init_uci(XBoardEngine *eng, const char *cmd) { (void)cmd; memset(eng, 0, sizeof(*eng)); return false; }
void xboard_engine_quit(XBoardEngine *eng)                      { eng->engine_ok = false; }
void xboard_engine_set_depth(XBoardEngine *eng, int depth)      { (void)eng; (void)depth; }
void xboard_engine_set_time(XBoardEngine *eng, int total_ms)    { eng->time_limit_ms = eng->time_remaining_ms = total_ms; }
void xboard_start_thinking(XBoardEngine *eng, ChessGameState *g){ (void)eng; (void)g; }
void xboard_move_made(XBoardEngine *eng, int elapsed_ms)        { (void)eng; (void)elapsed_ms; }
bool xboard_has_move(XBoardEngine *eng)                         { (void)eng; return false; }
bool xboard_is_thinking(XBoardEngine *eng)                      { (void)eng; return false; }
ChessMove xboard_get_best_move_now(XBoardEngine *eng)
{
    (void)eng;
    ChessMove m = { -1, -1, -1, -1, 0 };
    return m;
}

/* beatchess.cpp's Zenamp visualizer entry points (not used by the SDL
 * frontend) refer to the piece-sprite cache in beatchess_draw.cpp, which
 * needs GTK/Cairo. Other builds drop them with --gc-sections; DJGPP's COFF
 * linker can't, so they get empty bodies here. */
void init_sprite_cache() {}
void toggle_sprite_mode() {}
