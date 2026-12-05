#include "app/app.h"

#define DEFINE_STUB_SCREEN(name) \
    static void name##_enter(app *a) {} \
    static void name##_update(app *a, float dt, const frame_input *in, nav_request_t *out) {} \
    static void name##_draw(app *a, float dt) {} \
    static void name##_leave(app *a) {} \
    static const screen_vtable name##_vtable_instance = { \
        .name = #name, \
        .enter = name##_enter, \
        .update = name##_update, \
        .draw = name##_draw, \
        .leave = name##_leave \
    }; \
    const screen_vtable *screen_##name##_vtable(void) { \
        return &name##_vtable_instance; \
    }

DEFINE_STUB_SCREEN(menu)
DEFINE_STUB_SCREEN(settings)
DEFINE_STUB_SCREEN(theme_selector)
DEFINE_STUB_SCREEN(language_selector)
DEFINE_STUB_SCREEN(input_remap)
DEFINE_STUB_SCREEN(store)
