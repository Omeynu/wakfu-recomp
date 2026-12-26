// Verrou D3D générique des textures : le CPU va écrire la ressource (génération de la texture native, N1).
#include "guest.h"
#ifdef WAKFU_HAS_SHADERGEN
#include "natif/textures.h"
#endif

// LockRect générique (texture, surface) : (pBaseTex, ArrayIndex, Face, Level, D3DLOCKED_RECT*, pRect, Flags)
PPC_FUNC_IMPL(__imp__sub_821A99D0);
PPC_FUNC(sub_821A99D0) {
    [[maybe_unused]] const uint32_t tex = ctx.r3.u32;
    __imp__sub_821A99D0(ctx, base);
#ifdef WAKFU_HAS_SHADERGEN
    wk::natif::TextureEcrite(tex);
#endif
}
