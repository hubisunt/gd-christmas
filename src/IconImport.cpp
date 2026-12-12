#include "IconImport.hpp"

#include <Geode/utils/async.hpp>
#include <Geode/utils/file.hpp>
#include <more_icons/MoreIcons.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <system_error>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_PSD
#define STBI_NO_HDR
#define STBI_NO_PIC
#define STBI_NO_PNM
#include <stb_image.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

using namespace geode::prelude;
namespace fs = std::filesystem;

namespace xmas {

namespace {
    struct BundledIcon {
        char const* name;
        char const* folder;
    };

    constexpr BundledIcon BUNDLED[] = {
        { "xmas_santa", "icon" },
        { "xmas_muneco", "icon" },
        { "xmas_regalo", "icon" },
        { "xmas_arbol", "icon" },
        { "xmas_pasa", "icon" },
        { "xmas_ola", "icon" },
        { "xmas_bola", "ball" },
        { "xmas_trineo", "ship" },
        { "xmas_ovni", "ufo" },
        { "xmas_baston", "wave" },
    };

    constexpr char const* SUFFIXES[] = { "-uhd", "-hd", "" };
    constexpr int SCALES[] = { 4, 2, 1 };


    std::optional<fs::path> moreIconsDir() {
        auto mod = Loader::get()->getLoadedMod(MORE_ICONS_ID);
        if (!mod) return std::nullopt;
        return mod->getConfigDir().toStdPath().unwrapOr(fs::path{});
    }

    char const* folderFor(IconType type) {
        switch (type) {
            case IconType::Cube: return "icon";
            case IconType::Ship: return "ship";
            case IconType::Ball: return "ball";
            case IconType::Ufo: return "ufo";
            case IconType::Wave: return "wave";
            case IconType::Swing: return "swing";
            case IconType::Jetpack: return "jetpack";
            default: return nullptr;
        }
    }

    // Tamaño máximo del icono en puntos (como los iconos normales de GD).
    CCSize boxFor(IconType type) {
        switch (type) {
            case IconType::Ship: return { 42.f, 28.f };
            case IconType::Ufo: return { 38.f, 28.f };
            case IconType::Wave: return { 24.f, 22.f };
            case IconType::Swing: return { 32.f, 32.f };
            case IconType::Jetpack: return { 34.f, 36.f };
            default: return { 30.f, 30.f };
        }
    }

    // Reescalado por media de área con alfa premultiplicado (sin halos oscuros).
    Image resize(Image const& src, int dw, int dh) {
        Image out;
        out.w = dw;
        out.h = dh;
        out.px.assign(static_cast<size_t>(dw) * dh * 4, 0);
        double sx = static_cast<double>(src.w) / dw;
        double sy = static_cast<double>(src.h) / dh;

        for (int y = 0; y < dh; y++) {
            double fy0 = y * sy, fy1 = (y + 1) * sy;
            for (int x = 0; x < dw; x++) {
                double fx0 = x * sx, fx1 = (x + 1) * sx;
                double r = 0, g = 0, b = 0, a = 0, wsum = 0;
                for (int iy = static_cast<int>(fy0); iy < static_cast<int>(std::ceil(fy1)) && iy < src.h; iy++) {
                    double wy = std::min<double>(iy + 1, fy1) - std::max<double>(iy, fy0);
                    if (wy <= 0) continue;
                    for (int ix = static_cast<int>(fx0); ix < static_cast<int>(std::ceil(fx1)) && ix < src.w; ix++) {
                        double wx = std::min<double>(ix + 1, fx1) - std::max<double>(ix, fx0);
                        if (wx <= 0) continue;
                        double wgt = wx * wy;
                        auto p = &src.px[(static_cast<size_t>(iy) * src.w + ix) * 4];
                        double pa = p[3] / 255.0;
                        r += p[0] * pa * wgt;
                        g += p[1] * pa * wgt;
                        b += p[2] * pa * wgt;
                        a += pa * wgt;
                        wsum += wgt;
                    }
                }
                auto q = &out.px[(static_cast<size_t>(y) * dw + x) * 4];
                if (wsum > 0 && a > 0) {
                    q[0] = static_cast<uint8_t>(std::clamp(r / a, 0.0, 255.0));
                    q[1] = static_cast<uint8_t>(std::clamp(g / a, 0.0, 255.0));
                    q[2] = static_cast<uint8_t>(std::clamp(b / a, 0.0, 255.0));
                    q[3] = static_cast<uint8_t>(std::clamp(a / wsum * 255.0, 0.0, 255.0));
                }
            }
        }
        return out;
    }

    void writeToVector(void* ctx, void* data, int size) {
        auto vec = static_cast<std::vector<uint8_t>*>(ctx);
        auto bytes = static_cast<uint8_t*>(data);
        vec->insert(vec->end(), bytes, bytes + size);
    }

    std::string frameXml(std::string const& key, int x, int y, int w, int h, int sw, int sh) {
        return fmt::format(
            "<key>{}</key><dict><key>aliases</key><array/>"
            "<key>spriteOffset</key><string>{{0,0}}</string>"
            "<key>spriteSize</key><string>{{{},{}}}</string>"
            "<key>spriteSourceSize</key><string>{{{},{}}}</string>"
            "<key>textureRect</key><string>{{{{{},{}}},{{{},{}}}}}</string>"
            "<key>textureRotated</key><false/></dict>",
            key, w, h, sw, sh, x, y, w, h
        );
    }

    Result<> writeFile(fs::path const& path, std::span<uint8_t const> data) {
        return file::writeBinary(asp::fs::Path::fromStdPath(path), data).mapErr([](file::FileError err) {
            return err.toString();
        });
    }

    // Guarda una resolución del icono: atlas PNG + plist. La imagen va en la capa "extra"
    // (no se tiñe) y las demás capas quedan vacías pero con el mismo tamaño.
    Result<> saveSheet(Image const& art, fs::path const& dir, std::string const& name, std::string const& suffix, IconType type) {
        int aw = art.w + 6;
        int ah = std::max(art.h, 2) + 2;
        std::vector<uint8_t> atlas(static_cast<size_t>(aw) * ah * 4, 0);
        for (int y = 0; y < art.h; y++) {
            std::copy_n(&art.px[static_cast<size_t>(y) * art.w * 4], art.w * 4, &atlas[(static_cast<size_t>(y + 1) * aw + 1) * 4]);
        }

        std::vector<uint8_t> png;
        if (!stbi_write_png_to_func(writeToVector, &png, aw, ah, 4, atlas.data(), aw * 4)) {
            return Err("No se pudo codificar el PNG");
        }

        auto fileName = name + suffix;
        std::string frames = frameXml(name + "_extra_001.png", 1, 1, art.w, art.h, art.w, art.h);
        std::vector<std::string> empty = { "", "_2", "_glow" };
        if (type == IconType::Ufo) empty.push_back("_3");
        for (auto const& layer : empty) {
            frames += frameXml(name + layer + "_001.png", art.w + 3, 1, 2, 2, art.w, art.h);
        }

        auto plist = fmt::format(
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
            "<plist version=\"1.0\"><dict><key>frames</key><dict>{}</dict>"
            "<key>metadata</key><dict><key>format</key><integer>3</integer>"
            "<key>pixelFormat</key><string>RGBA8888</string><key>premultiplyAlpha</key><false/>"
            "<key>realTextureFileName</key><string>{}.png</string>"
            "<key>size</key><string>{{{},{}}}</string>"
            "<key>textureFileName</key><string>{}.png</string></dict></dict></plist>\n",
            frames, fileName, aw, ah, fileName
        );

        GEODE_UNWRAP(writeFile(dir / (fileName + ".png"), png));
        return writeFile(dir / (fileName + ".plist"), std::span<uint8_t const>(reinterpret_cast<uint8_t const*>(plist.data()), plist.size()));
    }

    std::string sanitize(fs::path const& file) {
        auto raw = file.stem().u8string();
        std::string out;
        for (auto c8 : raw) {
            auto c = static_cast<unsigned char>(c8);
            if (std::isalnum(c) && c < 128) out += static_cast<char>(std::tolower(c));
            else if (!out.empty() && out.back() != '_') out += '_';
            if (out.size() >= 24) break;
        }
        while (!out.empty() && out.back() == '_') out.pop_back();
        return out.empty() ? "icono" : out;
    }

    int qualityIndex() {
        switch (CCDirector::get()->getLoadedTextureQuality()) {
            case kTextureQualityHigh: return 0;
            case kTextureQualityMedium: return 1;
            default: return 2;
        }
    }

    Result<Image> loadImage(fs::path const& source) {
        auto bytes = file::readBinary(asp::fs::Path::fromStdPath(source));
        if (bytes.isErr()) return Err("No se pudo leer el archivo: {}", bytes.unwrapErr().toString());
        auto data = std::move(bytes).unwrap();

        int w = 0, h = 0, channels = 0;
        auto pixels = stbi_load_from_memory(data.data(), static_cast<int>(data.size()), &w, &h, &channels, 4);
        if (!pixels) return Err("Formato de imagen no soportado ({})", stbi_failure_reason());
        Image img;
        img.w = w;
        img.h = h;
        img.px.assign(pixels, pixels + static_cast<size_t>(w) * h * 4);
        stbi_image_free(pixels);
        return Ok(std::move(img));
    }

    // Ampliación sin suavizar (para el efecto pixelado).
    Image nearest(Image const& src, int dw, int dh) {
        Image out;
        out.w = dw;
        out.h = dh;
        out.px.assign(static_cast<size_t>(dw) * dh * 4, 0);
        for (int y = 0; y < dh; y++) {
            int sy = std::min(src.h - 1, static_cast<int>(static_cast<long long>(y) * src.h / dh));
            for (int x = 0; x < dw; x++) {
                int sx = std::min(src.w - 1, static_cast<int>(static_cast<long long>(x) * src.w / dw));
                std::copy_n(&src.px[(static_cast<size_t>(sy) * src.w + sx) * 4], 4, &out.px[(static_cast<size_t>(y) * dw + x) * 4]);
            }
        }
        return out;
    }

    // Tono / saturación / brillo.
    void recolor(Image& img, EditOptions const& o) {
        if (o.hue == 0.f && o.saturation == 1.f && o.brightness == 0.f) return;
        for (size_t i = 0; i + 3 < img.px.size(); i += 4) {
            if (img.px[i + 3] == 0) continue;
            float r = img.px[i] / 255.f, g = img.px[i + 1] / 255.f, b = img.px[i + 2] / 255.f;
            float mx = std::max({ r, g, b });
            float mn = std::min({ r, g, b });
            float d = mx - mn;

            float h = 0.f;
            if (d > 0.f) {
                if (mx == r) h = std::fmod((g - b) / d, 6.f);
                else if (mx == g) h = (b - r) / d + 2.f;
                else h = (r - g) / d + 4.f;
                h *= 60.f;
                if (h < 0.f) h += 360.f;
            }
            float s = mx > 0.f ? d / mx : 0.f;
            float v = mx;

            h = std::fmod(h + o.hue, 360.f);
            if (h < 0.f) h += 360.f;
            s = std::clamp(s * o.saturation, 0.f, 1.f);
            v = o.brightness >= 0.f ? v + (1.f - v) * o.brightness : v * (1.f + o.brightness);
            v = std::clamp(v, 0.f, 1.f);

            float c = v * s;
            float hp = h / 60.f;
            float x = c * (1.f - std::fabs(std::fmod(hp, 2.f) - 1.f));
            float m = v - c;
            float rr = 0.f, gg = 0.f, bb = 0.f;
            switch (static_cast<int>(hp)) {
                case 0: rr = c; gg = x; break;
                case 1: rr = x; gg = c; break;
                case 2: gg = c; bb = x; break;
                case 3: gg = x; bb = c; break;
                case 4: rr = x; bb = c; break;
                default: rr = c; bb = x; break;
            }
            img.px[i] = static_cast<uint8_t>(std::clamp((rr + m) * 255.f + .5f, 0.f, 255.f));
            img.px[i + 1] = static_cast<uint8_t>(std::clamp((gg + m) * 255.f + .5f, 0.f, 255.f));
            img.px[i + 2] = static_cast<uint8_t>(std::clamp((bb + m) * 255.f + .5f, 0.f, 255.f));
        }
    }

    // Borde de color alrededor de la silueta (dilatación circular con borde suave).
    Image addOutline(Image const& art, int pad, ccColor3B col) {
        struct Off {
            int dx, dy;
            float w;
        };
        std::vector<Off> offs;
        for (int dy = -pad; dy <= pad; dy++) {
            for (int dx = -pad; dx <= pad; dx++) {
                float dist = std::sqrt(static_cast<float>(dx * dx + dy * dy));
                float wgt = std::clamp(static_cast<float>(pad) + .5f - dist, 0.f, 1.f);
                if (wgt > 0.f) offs.push_back({ dx, dy, wgt });
            }
        }

        Image out;
        out.w = art.w + pad * 2;
        out.h = art.h + pad * 2;
        out.px.assign(static_cast<size_t>(out.w) * out.h * 4, 0);

        for (int y = 0; y < out.h; y++) {
            for (int x = 0; x < out.w; x++) {
                int ax = x - pad, ay = y - pad;
                float ca = 0.f, cr = 0.f, cg = 0.f, cb = 0.f;
                if (ax >= 0 && ay >= 0 && ax < art.w && ay < art.h) {
                    auto p = &art.px[(static_cast<size_t>(ay) * art.w + ax) * 4];
                    ca = p[3] / 255.f;
                    cr = p[0];
                    cg = p[1];
                    cb = p[2];
                }

                float oa = 0.f;
                if (ca < 1.f) {
                    for (auto const& o : offs) {
                        int nx = ax + o.dx, ny = ay + o.dy;
                        if (nx < 0 || ny < 0 || nx >= art.w || ny >= art.h) continue;
                        auto na = art.px[(static_cast<size_t>(ny) * art.w + nx) * 4 + 3];
                        if (!na) continue;
                        oa = std::max(oa, na / 255.f * o.w);
                        if (oa >= 1.f) break;
                    }
                }

                float outA = ca + oa * (1.f - ca);
                if (outA <= 0.f) continue;
                float k = oa * (1.f - ca);
                auto q = &out.px[(static_cast<size_t>(y) * out.w + x) * 4];
                q[0] = static_cast<uint8_t>(std::clamp((cr * ca + col.r * k) / outA + .5f, 0.f, 255.f));
                q[1] = static_cast<uint8_t>(std::clamp((cg * ca + col.g * k) / outA + .5f, 0.f, 255.f));
                q[2] = static_cast<uint8_t>(std::clamp((cb * ca + col.b * k) / outA + .5f, 0.f, 255.f));
                q[3] = static_cast<uint8_t>(std::clamp(outA * 255.f + .5f, 0.f, 255.f));
            }
        }
        return out;
    }
}

Image downscale(Image const& src, int maxSide) {
    int side = std::max(src.w, src.h);
    if (side <= maxSide) return src;
    float f = static_cast<float>(maxSide) / side;
    return resize(src, std::max(1, static_cast<int>(std::round(src.w * f))), std::max(1, static_cast<int>(std::round(src.h * f))));
}

Image renderIcon(Image const& src, IconType type, EditOptions const& o, int scale) {
    auto box = boxFor(type);
    int pad = std::max(0, o.outline) * scale;
    int maxW = std::max(4, static_cast<int>(box.width * scale) - pad * 2);
    int maxH = std::max(4, static_cast<int>(box.height * scale) - pad * 2);
    float fit = std::min(static_cast<float>(maxW) / src.w, static_cast<float>(maxH) / src.h);
    int dw = std::max(1, static_cast<int>(std::round(src.w * fit)));
    int dh = std::max(1, static_cast<int>(std::round(src.h * fit)));

    Image art;
    if (o.pixelate > 0) {
        int cw, ch;
        if (src.w >= src.h) {
            cw = o.pixelate;
            ch = std::max(1, static_cast<int>(std::round(static_cast<float>(o.pixelate) * src.h / src.w)));
        }
        else {
            ch = o.pixelate;
            cw = std::max(1, static_cast<int>(std::round(static_cast<float>(o.pixelate) * src.w / src.h)));
        }
        auto cells = resize(src, cw, ch);
        for (size_t i = 3; i < cells.px.size(); i += 4) cells.px[i] = cells.px[i] >= 128 ? 255 : 0;
        art = nearest(cells, dw, dh);
    }
    else {
        art = resize(src, dw, dh);
    }

    recolor(art, o);
    if (pad > 0) art = addOutline(art, pad, o.outlineColor);
    return art;
}

Result<std::string> saveIcon(Image const& src, std::string const& baseName, IconType type, EditOptions const& opts) {
    auto base = moreIconsDir();
    if (!base) return Err("More Icons no esta cargado");

    auto folder = folderFor(type);
    if (!folder) return Err("Tipo de icono no soportado");
    auto dir = *base / folder;
    std::error_code ec;
    fs::create_directories(dir, ec);
    if (ec) return Err("No se pudo crear la carpeta de iconos: {}", ec.message());

    auto name = baseName;
    for (int i = 2; more_icons::hasIcon(name, type) || fs::exists(dir / (name + "-uhd.png"), ec); i++) {
        name = fmt::format("{}_{}", baseName, i);
    }

    for (int i = 0; i < 3; i++) {
        GEODE_UNWRAP(saveSheet(renderIcon(src, type, opts, SCALES[i]), dir, name, SUFFIXES[i], type));
    }

    auto q = qualityIndex();
    auto png = dir / (name + SUFFIXES[q] + ".png");
    auto plist = dir / (name + SUFFIXES[q] + ".plist");
    auto info = more_icons::addIcon(
        name, name, type,
        asp::fs::Path::fromStdPath(png), asp::fs::Path::fromStdPath(plist),
        CCDirector::get()->getLoadedTextureQuality()
    );
    if (!info) return Err("More Icons no pudo cargar el icono");
    more_icons::setIcon(info, type);
    return Ok(name);
}

void installBundledIcons() {
    auto base = moreIconsDir();
    if (!base) {
        log::warn("More Icons no esta cargado; no se instalan los iconos navidenos");
        return;
    }
    auto resources = Mod::get()->getResourcesDir().toStdPath().unwrapOr(fs::path{});
    std::error_code ec;

    for (auto const& icon : BUNDLED) {
        auto dir = *base / icon.folder;
        fs::create_directories(dir, ec);
        for (auto suffix : SUFFIXES) {
            for (auto ext : { ".png", ".plist" }) {
                auto fileName = std::string(icon.name) + suffix + ext;
                auto from = resources / fileName;
                auto to = dir / fileName;
                if (!fs::exists(from, ec) || fs::exists(to, ec)) continue;
                fs::copy_file(from, to, ec);
                if (ec) log::warn("No se pudo copiar {}: {}", fileName, ec.message());
            }
        }
    }
}

void pickAndImportIcon(IconType type) {
    if (!folderFor(type)) {
        Notification::create("Robot y spider no se pueden importar; se guardara como cubo", NotificationIcon::Warning)->show();
        type = IconType::Cube;
    }

    file::FilePickOptions options;
    options.filters = { file::FilePickOptions::Filter {
        .description = "Imagenes",
        .files = { "*.png", "*.jpg", "*.jpeg", "*.gif", "*.bmp" },
    } };

    async::spawn(file::pick(file::PickMode::OpenFile, std::move(options)), [type](Result<std::optional<asp::fs::Path>> result) {
        if (result.isErr()) {
            auto err = result.unwrapErr();
            queueInMainThread([err] {
                Notification::create(fmt::format("No se pudo abrir el selector: {}", err), NotificationIcon::Error)->show();
            });
            return;
        }
        auto picked = std::move(result).unwrap();
        if (!picked) return;
        auto path = picked->toStdPath().unwrapOr(fs::path{});

        queueInMainThread([path, type] {
            auto img = loadImage(path);
            if (img.isErr()) {
                Notification::create(img.unwrapErr(), NotificationIcon::Error)->show();
                return;
            }
            openIconEditor(std::move(img).unwrap(), sanitize(path), type);
        });
    });
}

}
