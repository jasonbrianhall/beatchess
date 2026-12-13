/*
 * dos_stubs.cpp -- beatchess.cpp's Zenamp visualizer entry points (not used
 * by the SDL frontend) refer to the piece-sprite cache in beatchess_draw.cpp,
 * which needs GTK/Cairo. Other builds drop them with --gc-sections; DJGPP's
 * COFF linker can't, so they get empty bodies here.
 */
void init_sprite_cache() {}
void toggle_sprite_mode() {}
