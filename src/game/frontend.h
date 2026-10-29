#ifndef FA18_NATIVE_FRONTEND_H
#define FA18_NATIVE_FRONTEND_H
#include "game/storage.h"
#include "platform/counter.h"
#include "menu/menu_start.h"
#include "audio/mixer.h"
#include "input/input_display_setup.h"
#include "assets/ilbm.h"
#include "platform/host_compat.h"
#include "flight/cadence.h"
#include "flight/simulation_time.h"
#include "input/analog_flight.h"
#include "flight/carrier_sub.h"
enum NativeScreen { NATIVE_SPLASH,NATIVE_CREDITS,NATIVE_ENLISTMENT,NATIVE_CALLSIGN,NATIVE_MENU,
    NATIVE_MODE_INTRO,NATIVE_MISSIONS,NATIVE_PILOT_LOG,NATIVE_SCENE_SETUP,NATIVE_GRAPHICS_OPTIONS };
typedef struct NativeFrontend NativeFrontend;
typedef struct NativePresentation NativePresentation;
struct NativeChunky;
struct NativeDemoCorrections;
enum NativeInputReturnOwner { NATIVE_INPUT_RETURN_UNKNOWN, NATIVE_INPUT_RETURN_MESSAGE,
                              NATIVE_INPUT_RETURN_PAGE_CLEAR, NATIVE_INPUT_RETURN_HUD_BAR,
                              NATIVE_INPUT_RETURN_HUD_TEXT, NATIVE_INPUT_RETURN_REDRAW,
                              NATIVE_INPUT_RETURN_DEBUG_TEXT, NATIVE_INPUT_RETURN_SCENE_LABEL,
                              NATIVE_INPUT_RETURN_HUD_LINE, NATIVE_INPUT_RETURN_GRID_MARKER,
                              NATIVE_INPUT_RETURN_VIEW_KEY, NATIVE_INPUT_RETURN_COMMAND_SELECTION,
                              NATIVE_INPUT_RETURN_COMMAND_QUEUE, NATIVE_INPUT_RETURN_FLIGHT_ACTION,
                              NATIVE_INPUT_RETURN_VIEW_ACTION,NATIVE_INPUT_RETURN_INDEXED_ACTION,
                              NATIVE_INPUT_RETURN_CONTEXT_ACTION,NATIVE_INPUT_RETURN_HUD_FORMAT };
typedef struct { uint8_t value; enum NativeInputReturnOwner owner; } NativeInputReturn;
enum NativeFrameBoundary { NATIVE_FRAME_BODY_BEGIN, NATIVE_FRAME_BODY_END, NATIVE_FRAME_INPUT_BEGIN,
                           NATIVE_FRAME_OWNER_EXIT, NATIVE_STARTUP_SCENE_BEGIN,
                           NATIVE_STARTUP_SCENE_END };
typedef void (*NativeFrameObserver)(NativeFrontend *game,enum NativeFrameBoundary boundary,
                                    uint16_t saved_tick,void *context);
struct NativeFrontend {
    NativeStorage storage;
    AmigaOfs disk;
    AmigaHostCompat files;
    uint8_t original_config[78]; /* Immutable startup-loaded ADF log. */
    AmigaIlbm splash;
    enum NativeScreen screen;
    unsigned ticks,screen_ticks;
    unsigned enlist_done; /* tick the enlistment text finished on (0: not yet) */
    struct { int key,down; unsigned due; } menu_keys[8]; /* menu keys on their way to the main loop, oldest first */
    unsigned menu_key_count;
    unsigned menu_updates; /* main-loop runs per tick while the menu types */
    unsigned credits_exit; /* 1 + ticks since a key left the credits (0: not leaving). */
    uint32_t stage_prev; /* the routine before stage_seen */
    uint32_t stage_seen; /* STAGE_CALLBACK as of the last update batch, and the tick it was first seen on */
    unsigned stage_since;
    unsigned intro_linger; /* tick the intro countdown reached zero on (0: not yet) */
    /* lockstep: the stage routine the original is in, and the ones this build has been through (newest first) */
    uint32_t lockstep_stage,lockstep_seen,lockstep_history[8];
    unsigned splash_fade; /* 1 + ticks since a key started the title's fade-out (0: not fading). */
    NativeMenuSetup menu_setup;
    unsigned graphics_menu_chars;
    NativeAudio audio;
    uint16_t palette[32];
    uint8_t indices[320*256];
    unsigned glyphs;
    uint32_t glyph_log[64]; /* destination offsets of the glyphs written since the last lockstep step */
    uint8_t glyph_chars[64]; /* the character index of each logged glyph */
    unsigned glyph_log_count;
    unsigned last_glyph_tick; /* tick of the latest glyph */
    unsigned record_updates;
    unsigned scene_frames,terrain_polygons,model_calls,hud_frames,control_frames;
    unsigned shift_keys;
    int name_finished;
    int scene_selected;
    int flight_timer_pending;
    NativeFlightCadence flight_cadence;
    NativeSimulationTime simulation_time;
    struct NativeDemoCorrections *demo_corrections; /* Original demonstration only. */
    NativeCounter simulation_us; /* Absolute fixed-service time, including menus. */
    int simulation_draw;
    uint16_t flight_saved_tick;
    unsigned timer_yields;
    OuterDisplayState display;
    int display_pending,display_drawing,display_wait_pending;
    unsigned display_wait_tick,displayed_page,display_publications,display_yields;
    unsigned postflight_callbacks,postflight_resets;
    uint8_t input_keys[256];
    uint8_t input_modifiers[256],input_dispatch_modifier;
    unsigned input_read,input_count,input_passes,input_events;
    /* Completed domain return for the next first pending command. Drawing
     * paths without reconstructed return contracts leave UNKNOWN. */
    NativeInputReturn completed_input_return;
    uint16_t mouse_buttons,joystick_directions;
    NativeAnalogFlight analog_flight;
    uint64_t keyboard_actions,controller_actions;
    uint8_t mouse_x_counter,mouse_y_counter;
    int input_server_installed;
    unsigned update_iterations;
    void (*begin_update)(NativeFrontend *game,void *context);
    void *update_context;
    /* Optional read-only diagnostics around initial C08F26, before input,
     * at C0EFEA/C0F3C0 or C0DA38's exit. */
    NativeFrameObserver observe_frame;
    void *frame_context;
    NativePresentation *presentation;
    /* Isolated image only: births later than the interpolated scene time. */
    uint16_t render_hidden_records;
    char config_path[4096];
    char graphics_path[4096];
    int fog_enabled;
    int enhanced; /* Host-only graphics options; vanilla keeps original menu/input. */
    NativeCarrierSub carrier_sub;
    struct NativeChunky *chunky;
};
int native_frontend_open(NativeFrontend *game,const char *adf,const char *save_dir,char *error,size_t capacity);
/* Attach read-only diagnostics before the initial C0F812/C08F26 scene,
 * rather than losing that interval while ordinary open initializes it. */
int native_frontend_open_observed(NativeFrontend *game,const char *adf,const char *save_dir,
                                 char *error,size_t capacity,NativeFrameObserver observer,void *context);
void native_frontend_mouse(NativeFrontend *game,int dx,int dy);
void native_frontend_button(NativeFrontend *game,unsigned button,int down);
void native_frontend_close(NativeFrontend *game);
void native_frontend_tick(NativeFrontend *game);
/* Optional desktop diagnostic storage, allocated before the gameplay lock. */
int native_lockstep_capture_open(size_t budget);
void native_lockstep_capture_close(void);
/* Separate original PAL services from simulation: a 60 Hz simulation must
 * not advance music, palette fades or PAL menu waits sixty times/sec. */
int native_frontend_pal_tick(NativeFrontend *game);
void native_frontend_update(NativeFrontend *game);
/* Every selected 50/60 Hz step; original menu, viewport and audio owners
 * advance only when pal_due is set. */
void native_frontend_step(NativeFrontend *game,int pal_due,NativeCounter microseconds);
/* Independent service and flight clocks. Services run at least 50 Hz;
 * simulation_due selects a complete physics step without dropping PAL work. */
void native_frontend_service(NativeFrontend *game,int pal_due,int simulation_due,NativeCounter microseconds);
void native_frontend_key(NativeFrontend *game,int key);
void native_frontend_event(NativeFrontend *game,int key,int down);
/* Raw Amiga events from recordings retain their original key identities. */
void native_frontend_raw_event(NativeFrontend *game,uint8_t raw,int down);
/* Source C11312 reset and native work-buffer ownership. */
void native_frontend_clear_text(void);
void native_frontend_start_menu(NativeFrontend *game);
/* Startup-only shortcut through the original menu/demo setup owners. */
void native_frontend_start_demo(NativeFrontend *game);
void native_frontend_enlist(NativeFrontend *game);
void native_frontend_save_log(NativeFrontend *game);
const char *native_frontend_screen(const NativeFrontend *game);
/* Native-only graphics menu, outside the original MODE_SELECT command table. */
int native_frontend_graphics_key(NativeFrontend *game,uint8_t raw);
#endif
