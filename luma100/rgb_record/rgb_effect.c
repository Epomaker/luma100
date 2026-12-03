#include "rgb_effect.h"

// Match the original seven-color breathing cycle, using the configured brightness.
void rgblight_effect_breathing(animation_status_t *anim) {
    static const uint8_t colors[] = {1, 2, 4, 5, 3, 6, 7}; // R, G, B, RB, RG, GB, RGB
    static uint8_t color_index;
    static uint8_t level;
    static bool falling;
    (void)anim;

    const uint8_t limit = rgblight_get_val();
    if (!limit) {
        level = 0;
        falling = false;
        rgblight_setrgb(0, 0, 0);
        return;
    }

    // Keep the original two-unit ramp and safely handle run-time brightness changes.
    if (level > limit) level = limit;
    if (!falling) {
        const uint8_t remaining = limit - level;
        level += remaining > 1 ? 2 : remaining;
        if (level == limit) falling = true;
    }
    if (falling) {
        level -= level > 1 ? 2 : level;
        if (!level) {
            falling = false;
            color_index = (color_index + 1) % (sizeof(colors) / sizeof(colors[0]));
        }
    }

    const uint8_t color = colors[color_index];
    rgblight_setrgb(color & 1 ? level : 0, color & 2 ? level : 0, color & 4 ? level : 0);
}

// The original rainbow mood and rainbow swirl used the library defaults.
// Rainbow mood is provided by the core's weak implementation. Returning true
// from this hook lets the core render the original non-mirrored rainbow swirl.
bool rgblight_effect_custom_rainbow_swirl(animation_status_t *anim) {
    (void)anim;
    return true;
}
