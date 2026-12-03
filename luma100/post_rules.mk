RGB_MATRIX_CUSTOM_USER = yes
RGBLIGHT_DRIVER = custom
include keyboards/luma100/rgb_record/rgb_record.mk
include keyboards/luma100/wls/wls.mk
include keyboards/linker/wireless/wireless.mk

# Keyboard-specific modules
SRC += modules/luma100_settings.c
SRC += modules/luma100_keys.c
SRC += modules/luma100_lighting.c
SRC += modules/luma100_wireless.c
