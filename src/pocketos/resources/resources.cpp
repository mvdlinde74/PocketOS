#include "pocketos/resource.h"

#include "pocketos/resources/fonts/font_freesans_2bpp_32px.h"
#include "pocketos/resources/images/texture_crown_64x64.h"

const PocketOSFont& pocket_os_system_font() {
    return font_freesans_2bpp_32px;
}

const PocketOSImage& pocket_os_crown_image() {
    return texture_crown;
}

