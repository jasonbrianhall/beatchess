/*
 * xboard_dos.cpp -- external chess engines for the MS-DOS build.
 *
 * On Linux and Windows (xboard.cpp) an engine runs beside the game as a
 * child process, talking over pipes. DOS runs one program at a time, so here
 * each engine is a DOS program run once per move:
 *
 *   1. the position (FEN) and the search limit go into a command file;
 *   2. the engine runs with that file as its input and another as its
 *      output (spawnl, P_WAIT: the game waits);
 *   3. the move is read back from the output ("bestmove" for UCI, "move"
 *      for XBoard; Crafty answers in SAN, which is resolved against the
 *      legal moves).
 *
 * The engines are in ENGINES\ next to BCHESS.EXE, built from msdos/engines:
 *   GNUCHESS.EXE  GNU Chess 6 (its engine, UCI)
 *   STOCKFSH.EXE  Stockfish 11 (UCI)
 *   CRAFTY.EXE    Crafty 25 (XBoard)
 *
 * As on the other systems: a fixed search depth (XBOARD_DEFAULT_DEPTH), or
 * the clock when a time limit is set. The game shows "AI thinking..." for a
 * frame, then waits for the engine (the screen holds still meanwhile).
 */
#include "../xboard_engine.h"
#include "../chess_ai_move.h"

#include <SDL2/SDL.h>
#include <crt0.h>      /* __crt0_argv */
#include <ctype.h>
#include <dos.h>      /* enable, disable */
#include <dpmi.h>
#include <pc.h>
#include <fcntl.h>
#include <io.h>
#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Hash table size for the engines (MB): DOS machines have little memory. */
#define DOS_ENGINE_HASH_MB 8

static bool file_exists(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

/* "C:\BCHESS\" from argv[0] (DJGPP gives the full path). */
static void exe_dir(char *buf, size_t size)
{
    buf[0] = 0;
    const char *argv0 = (__crt0_argv && __crt0_argv[0]) ? __crt0_argv[0] : "";
    snprintf(buf, size, "%s", argv0);
    char *slash = strrchr(buf, '/');
    char *bslash = strrchr(buf, '\\');
    if (bslash > slash) slash = bslash;
    if (slash) slash[1] = 0;
    else buf[0] = 0;
}

/* The 8.3 program name for an engine binary name from the engine list. */
static const char *dos_engine_file(const char *binary)
{
    if (!strcmp(binary, "gnuchess"))  return "GNUCHESS.EXE";
    if (!strcmp(binary, "stockfish")) return "STOCKFSH.EXE";
    if (!strcmp(binary, "crafty"))    return "CRAFTY.EXE";
    return NULL;
}

/* For the engine menu: the engine's program, or NULL if it isn't there.
 * Looked for, relative to the game's own folder, in:
 *   ENGINES\        the layout of "make dist" (build/dist/BCHESS)
 *   .\              the engines copied next to the game
 *   BUILD\ENGINES\  where "make" leaves them, for msdos\BEATCHESS.EXE
 *                   run straight from the source tree */
const char *dos_engine_path(const char *binary)
{
    static const char *const subdirs[] = { "ENGINES\\", "", "BUILD\\ENGINES\\" };
    static char path[3][300];
    static int slot;
    const char *file = binary ? dos_engine_file(binary) : NULL;
    if (!file) return NULL;
    char dir[260];
    exe_dir(dir, sizeof dir);
    char *p = path[slot++ % 3];
    for (size_t i = 0; i < sizeof subdirs / sizeof subdirs[0]; i++) {
        snprintf(p, 300, "%s%s%s", dir, subdirs[i], file);
        if (file_exists(p)) return p;
    }
    return NULL;
}

/* The protocol each bundled engine speaks on DOS; anything else as asked. */
static EngineProtocol protocol_for(const char *cmd, EngineProtocol asked)
{
    char up[260];
    size_t i;
    for (i = 0; cmd[i] && i < sizeof up - 1; i++) up[i] = (char)toupper((unsigned char)cmd[i]);
    up[i] = 0;
    if (strstr(up, "STOCKFSH") || strstr(up, "GNUCHESS")) return ENGINE_PROTOCOL_UCI;
    if (strstr(up, "CRAFTY")) return ENGINE_PROTOCOL_XBOARD;
    return asked;
}

static bool dos_init(XBoardEngine *eng, const char *cmd, EngineProtocol asked)
{
    memset(eng, 0, sizeof(*eng));
    if (!cmd || !cmd[0]) return false;
    /* The program is the first word (no arguments on DOS), without quotes. */
    char prog[256];
    const char *s = cmd;
    while (*s == ' ') s++;
    size_t n = 0;
    if (*s == '"') { s++; while (*s && *s != '"' && n < sizeof prog - 1) prog[n++] = *s++; }
    else           { while (*s && *s != ' ' && n < sizeof prog - 1) prog[n++] = *s++; }
    prog[n] = 0;
    if (!file_exists(prog)) {
        SDL_Log("[engine] %s not found", prog);
        return false;
    }
    snprintf(eng->engine_cmd, sizeof eng->engine_cmd, "%s", prog);
    const char *base = strrchr(prog, '\\');
    snprintf(eng->engine_name, sizeof eng->engine_name, "%s", base ? base + 1 : prog);
    eng->protocol = protocol_for(prog, asked);
    eng->engine_ok = true;
    return true;
}

bool xboard_engine_init(XBoardEngine *eng, const char *cmd)     { return dos_init(eng, cmd, ENGINE_PROTOCOL_XBOARD); }
bool xboard_engine_init_uci(XBoardEngine *eng, const char *cmd) { return dos_init(eng, cmd, ENGINE_PROTOCOL_UCI); }
void xboard_engine_quit(XBoardEngine *eng)                      { eng->engine_ok = false; eng->thinking = eng->has_move = false; }
void xboard_engine_set_depth(XBoardEngine *eng, int depth)      { (void)eng; (void)depth; }

void xboard_engine_set_time(XBoardEngine *eng, int total_ms)
{
    eng->time_limit_ms = total_ms;
    eng->time_remaining_ms = total_ms;
}

void xboard_move_made(XBoardEngine *eng, int elapsed_ms)
{
    if (eng->time_limit_ms > 0) {
        eng->time_remaining_ms -= elapsed_ms;
        if (eng->time_remaining_ms < 0) eng->time_remaining_ms = 0;
    }
}

/* Thinking is "pending" until the game asks for the move twice: the first
 * frame after the request shows "AI thinking...", then the engine runs. */
static int g_pending_polls[2];
static int *pending_of(XBoardEngine *eng) { return &g_pending_polls[eng->last_game.turn == BLACK]; }

void xboard_start_thinking(XBoardEngine *eng, ChessGameState *game)
{
    if (!eng->engine_ok) return;
    eng->last_game = *game;
    eng->has_move = false;
    eng->thinking = true;
    *pending_of(eng) = 0;
}

bool xboard_is_thinking(XBoardEngine *eng) { return eng->thinking; }

/* ---------------------------------------------------------------- SAN */

static PieceType san_piece(char c)
{
    switch (c) {
        case 'N': return KNIGHT;
        case 'B': return BISHOP;
        case 'R': return ROOK;
        case 'Q': return QUEEN;
        case 'K': return KING;
        default:  return EMPTY;
    }
}

/* A move in SAN ("Nf6", "exd5", "O-O", "e8=Q+") among the legal moves. */
static bool resolve_san(ChessGameState *game, const char *san, ChessMove *out)
{
    char t[16];
    size_t n = 0;
    for (const char *s = san; *s && *s != ' ' && n < sizeof t - 1; s++)
        if (!strchr("+#!?x=", *s)) t[n++] = *s;
    t[n] = 0;
    if (n < 2) return false;

    ChessMove moves[256];
    int count = chess_get_all_moves(game, game->turn, moves);
    ChessColor me = game->turn;
    int home = (me == WHITE) ? 7 : 0;

    bool castle_k = !strcmp(t, "O-O") || !strcmp(t, "0-0");
    bool castle_q = !strcmp(t, "O-O-O") || !strcmp(t, "0-0-0");

    PieceType piece = PAWN;
    const char *p = t;
    if (san_piece(*p) != EMPTY) piece = san_piece(*p++);
    /* drop a promotion piece letter at the end ("e8Q" after removing '=') */
    size_t len = strlen(p);
    if (piece == PAWN && len >= 3 && san_piece(p[len - 1]) != EMPTY) len--;
    if (!castle_k && !castle_q && len < 2) return false;
    int to_col = 0, to_row = 0, from_col = -1, from_row = -1;
    if (!castle_k && !castle_q) {
        to_col = p[len - 2] - 'a';
        to_row = 8 - (p[len - 1] - '0');
        if (to_col < 0 || to_col > 7 || to_row < 0 || to_row > 7) return false;
        for (size_t i = 0; i + 2 < len; i++) {           /* disambiguation */
            if (p[i] >= 'a' && p[i] <= 'h') from_col = p[i] - 'a';
            if (p[i] >= '1' && p[i] <= '8') from_row = 8 - (p[i] - '0');
        }
    }

    for (int i = 0; i < count; i++) {
        ChessMove m = moves[i];
        ChessPiece pc = game->board[m.from_row][m.from_col];
        if (castle_k || castle_q) {
            if (pc.type != KING || m.from_row != home || m.to_row != home || m.from_col != 4) continue;
            if (m.to_col != (castle_k ? 6 : 2)) continue;
        } else {
            if (pc.type != piece || m.to_row != to_row || m.to_col != to_col) continue;
            if (from_col >= 0 && m.from_col != from_col) continue;
            if (from_row >= 0 && m.from_row != from_row) continue;
        }
        ChessGameState tmp = *game;
        chess_make_move(&tmp, m);
        if (chess_is_in_check(&tmp, me)) continue;
        *out = m;
        return true;
    }
    return false;
}

/* ---------------------------------------------------------------- running it */

static void temp_path(char *buf, size_t size, const char *name)
{
    const char *dir = getenv("TEMP");
    if (!dir || !*dir) dir = getenv("TMP");
    if (dir && *dir) {
        size_t l = strlen(dir);
        bool sep = dir[l - 1] == '\\' || dir[l - 1] == '/';
        snprintf(buf, size, "%s%s%s", dir, sep ? "" : "\\", name);
    } else {
        snprintf(buf, size, "%s", name);
    }
}

static bool write_commands(XBoardEngine *eng, const char *path)
{
    FILE *f = fopen(path, "w");
    if (!f) return false;
    char fen[128];
    chess_game_to_fen(&eng->last_game, fen, sizeof fen);
    bool timed = eng->time_limit_ms > 0;
    int ms = eng->time_remaining_ms > 0 ? eng->time_remaining_ms : 1000;
    if (eng->protocol == ENGINE_PROTOCOL_UCI) {
        fprintf(f, "uci\n");
        fprintf(f, "setoption name Hash value %d\n", DOS_ENGINE_HASH_MB);
        fprintf(f, "isready\n");
        fprintf(f, "position fen %s\n", fen);
        if (timed) fprintf(f, "go wtime %d btime %d\n", ms, ms);
        else       fprintf(f, "go depth %d\n", XBOARD_DEFAULT_DEPTH);
    } else {
        fprintf(f, "xboard\nprotover 2\n");
        fprintf(f, "log off\n");                 /* Crafty: no log files */
        fprintf(f, "easy\n");                    /* no pondering: nobody would stop it */
        fprintf(f, "hash %dM\n", DOS_ENGINE_HASH_MB);
        fprintf(f, "force\n");
        fprintf(f, "setboard %s\n", fen);
        if (timed) {
            int minutes = eng->time_limit_ms / 60000, seconds = (eng->time_limit_ms % 60000) / 1000;
            if (seconds) fprintf(f, "level 0 %d:%02d 0\n", minutes, seconds);
            else         fprintf(f, "level 0 %d 0\n", minutes);
            fprintf(f, "time %d\notim %d\n", ms / 10, ms / 10);
        } else {
            fprintf(f, "sd %d\n", XBOARD_DEFAULT_DEPTH);
        }
        fprintf(f, "go\n");
    }
    fprintf(f, "quit\n");
    return fclose(f) == 0;
}

/* The game's interrupt handlers (SDL3's keyboard and Sound Blaster handlers)
 * sit directly on the protected-mode IRQ vectors. A DJGPP program run from
 * here (each engine is one) changes vectors and PIC masks on the way in and
 * out, and the game's keyboard was dead afterwards. So all 16 IRQ vectors and
 * both masks are saved before an engine runs and put back after. */
struct IrqState {
    __dpmi_paddr vec[16];
    unsigned char mask1, mask2;
    int base1, base2;
};

static void irq_save(IrqState *st)
{
    __dpmi_version_ret v;
    st->base1 = 0x08;
    st->base2 = 0x70;
    if (__dpmi_get_version(&v) == 0) { st->base1 = v.master_pic; st->base2 = v.slave_pic; }
    for (int i = 0; i < 16; i++)
        __dpmi_get_protected_mode_interrupt_vector(i < 8 ? st->base1 + i : st->base2 + i - 8, &st->vec[i]);
    st->mask1 = inportb(0x21);
    st->mask2 = inportb(0xA1);
}

static void irq_restore(const IrqState *st)
{
    disable();
    for (int i = 0; i < 16; i++) {
        __dpmi_paddr a = st->vec[i];
        __dpmi_set_protected_mode_interrupt_vector(i < 8 ? st->base1 + i : st->base2 + i - 8, &a);
    }
    outportb(0x21, st->mask1);
    outportb(0xA1, st->mask2);
    enable();
}

/* Run the engine with stdin/stdout/stderr on the two files; waits for it. */
static int run_engine(const char *prog, const char *in_path, const char *out_path)
{
    int in = open(in_path, O_RDONLY | O_TEXT);
    int out = open(out_path, O_WRONLY | O_CREAT | O_TRUNC | O_TEXT, 0666);
    if (in < 0 || out < 0) {
        if (in >= 0) close(in);
        if (out >= 0) close(out);
        return -1;
    }
    fflush(stdout);
    fflush(stderr);
    int s0 = dup(0), s1 = dup(1), s2 = dup(2);
    dup2(in, 0);
    dup2(out, 1);
    dup2(out, 2);   /* a crash report would otherwise be drawn over the screen */
    close(in);
    close(out);
    IrqState irqs;
    irq_save(&irqs);
    int rc = spawnl(P_WAIT, prog, prog, (char *)NULL);
    irq_restore(&irqs);
    dup2(s0, 0);
    dup2(s1, 1);
    dup2(s2, 2);
    close(s0);
    close(s1);
    close(s2);
    return rc;
}

static bool read_move(XBoardEngine *eng, const char *out_path, ChessMove *mv)
{
    FILE *f = fopen(out_path, "r");
    if (!f) return false;
    char line[512];
    bool found = false;
    while (fgets(line, sizeof line, f)) {
        size_t len = strlen(line);
        while (len && (line[len - 1] == '\n' || line[len - 1] == '\r' || line[len - 1] == ' ')) line[--len] = 0;
        if (!strncmp(line, "id name ", 8)) {
            snprintf(eng->engine_name, sizeof eng->engine_name, "%s", line + 8);
        } else if (const char *fn = strstr(line, "myname=\"")) {
            fn += 8;
            size_t k = 0;
            while (fn[k] && fn[k] != '"' && k < sizeof eng->engine_name - 1) k++;
            memcpy(eng->engine_name, fn, k);
            eng->engine_name[k] = 0;
        }
        const char *tok = NULL;
        if (!strncmp(line, "bestmove ", 9)) tok = line + 9;
        else if (!strncmp(line, "move ", 5)) tok = line + 5;
        if (!tok || !strncmp(tok, "(none)", 6)) continue;
        ChessMove m;
        if (xboard_parse_move(tok, &m) || resolve_san(&eng->last_game, tok, &m)) {
            *mv = m;
            found = true;
        }
    }
    fclose(f);
    return found;
}

bool xboard_has_move(XBoardEngine *eng)
{
    if (eng->has_move) return true;
    if (!eng->thinking || !eng->engine_ok) return false;
    if (++*pending_of(eng) < 2) return false;   /* let "AI thinking..." show */

    char in_path[300], out_path[300];
    temp_path(in_path, sizeof in_path, "BCENGIN.TXT");
    temp_path(out_path, sizeof out_path, "BCENGOUT.TXT");
    eng->thinking = false;
    if (!write_commands(eng, in_path)) {
        SDL_Log("[engine] can't write %s", in_path);
        eng->engine_ok = false;
        return false;
    }
    Uint32 t0 = SDL_GetTicks();
    int rc = run_engine(eng->engine_cmd, in_path, out_path);
    /* The game is stopped while the engine runs, so its clock can't tick
     * frame by frame as on other systems: charge the time here. */
    if (eng->time_limit_ms > 0) {
        eng->time_remaining_ms -= (int)(SDL_GetTicks() - t0);
        if (eng->time_remaining_ms < 0) eng->time_remaining_ms = 0;
    }
    ChessMove mv;
    if (rc < 0 || !read_move(eng, out_path, &mv)) {
        /* The engine failed (missing, out of memory, crashed): keep its
         * output for a look, and play this move with the built-in AI so
         * the game goes on. */
        SDL_Log("[engine] %s gave no move (exit %d); see %s", eng->engine_cmd, rc, out_path);
        mv = chess_ai_compute_move(&eng->last_game, chess_ai_get_default_config()).move;
    } else {
        remove(out_path);
    }
    remove(in_path);
    eng->best_move = mv;
    eng->has_move = true;
    return true;
}

ChessMove xboard_get_best_move_now(XBoardEngine *eng)
{
    ChessMove mv;
    if (eng->has_move) {
        mv = eng->best_move;
        eng->has_move = false;
    } else {
        memset(&mv, 0, sizeof mv);
        mv.from_row = -1;
    }
    return mv;
}
