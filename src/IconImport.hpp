#pragma once

#include "Common.hpp"

namespace xmas {
    // Copia el pack de iconos navideños a la carpeta de More Icons (solo los que falten).
    void installBundledIcons();

    // Abre el explorador de archivos y añade la imagen elegida como icono del tipo indicado.
    void pickAndImportIcon(IconType type);
}
