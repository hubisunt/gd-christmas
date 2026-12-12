#pragma once

#include "Common.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace xmas {
    // Imagen RGBA de 8 bits (sin premultiplicar).
    struct Image {
        std::vector<uint8_t> px;
        int w = 0;
        int h = 0;
    };

    // Ajustes del editor de iconos.
    struct EditOptions {
        int outline = 0;                            // grosor del borde en px (a escala 1x)
        cocos2d::ccColor3B outlineColor = { 0, 0, 0 };
        int pixelate = 0;                           // celdas en el lado largo (0 = desactivado)
        float hue = 0.f;                            // desplazamiento de tono en grados
        float saturation = 1.f;                     // 0..2
        float brightness = 0.f;                     // -1..1
    };

    // Copia el pack de iconos navideños a la carpeta de More Icons (solo los que falten).
    void installBundledIcons();

    // Abre el explorador de archivos y, tras elegir la imagen, abre el editor de iconos.
    void pickAndImportIcon(IconType type);

    // Reduce la imagen para que su lado largo no pase de maxSide (para la vista previa).
    Image downscale(Image const& src, int maxSide);

    // Aplica los ajustes y devuelve el icono final a la escala indicada (1, 2 o 4).
    Image renderIcon(Image const& src, IconType type, EditOptions const& opts, int scale);

    // Guarda las 3 resoluciones, registra el icono en More Icons y lo equipa.
    geode::Result<std::string> saveIcon(Image const& src, std::string const& baseName, IconType type, EditOptions const& opts);

    // Implementado en IconEditor.cpp
    void openIconEditor(Image src, std::string baseName, IconType type);
}
