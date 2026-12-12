#include "IconImport.hpp"

#include <Geode/ui/ColorPickPopup.hpp>
#include <Geode/ui/Popup.hpp>

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace xmas {

namespace {
    enum Row {
        RowOutline = 0,
        RowPixelate = 1,
        RowHue = 2,
        RowSaturation = 3,
        RowBrightness = 4,
        RowCount = 5,
    };

    class IconEditorPopup : public geode::Popup {
    protected:
        Image m_src;
        Image m_small;
        std::string m_baseName;
        IconType m_type = IconType::Cube;
        EditOptions m_opts;

        CCNode* m_previewHolder = nullptr;
        CCLayerColor* m_swatch = nullptr;
        CCLabelBMFont* m_labels[RowCount] = {};
        Slider* m_sliders[RowCount] = {};

        bool init(Image src, std::string baseName, IconType type) {
            if (!Popup::init(380.f, 250.f)) return false;
            this->setTitle("Editar icono");

            m_src = std::move(src);
            m_small = downscale(m_src, 384);
            m_baseName = std::move(baseName);
            m_type = type;

            // Cuadro de la vista previa.
            auto frame = CCScale9Sprite::create("square02_001.png", { 0, 0, 80, 80 });
            frame->setContentSize({ 120.f, 120.f });
            frame->setOpacity(120);
            m_mainLayer->addChildAtPosition(frame, Anchor::BottomLeft, ccp(90.f, 140.f));

            m_previewHolder = CCNode::create();
            m_mainLayer->addChildAtPosition(m_previewHolder, Anchor::BottomLeft, ccp(90.f, 140.f));

            // Sliders: valor inicial = sin cambios.
            this->addRow(RowOutline, 203.f, "Borde", 0.f);
            this->addRow(RowPixelate, 169.f, "Pixelado", 0.f);
            this->addRow(RowHue, 135.f, "Tono", .5f);
            this->addRow(RowSaturation, 101.f, "Saturacion", .5f);
            this->addRow(RowBrightness, 67.f, "Brillo", .5f);
            for (int i = 0; i < RowCount; i++) this->updateLabel(i);

            // Color del borde.
            auto colorSpr = ButtonSprite::create("Color borde");
            colorSpr->setScale(.55f);
            auto colorBtn = CCMenuItemSpriteExtra::create(colorSpr, this, menu_selector(IconEditorPopup::onColor));
            m_buttonMenu->addChildAtPosition(colorBtn, Anchor::BottomLeft, ccp(78.f, 55.f));

            m_swatch = CCLayerColor::create(ccc4(0, 0, 0, 255), 16.f, 16.f);
            m_mainLayer->addChildAtPosition(m_swatch, Anchor::BottomLeft, ccp(130.f, 47.f));

            // Botones de abajo.
            auto cancelBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Cancelar"), this, menu_selector(IconEditorPopup::onCancel)
            );
            m_buttonMenu->addChildAtPosition(cancelBtn, Anchor::BottomLeft, ccp(115.f, 22.f));

            auto addBtn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Anadir"), this, menu_selector(IconEditorPopup::onAdd)
            );
            m_buttonMenu->addChildAtPosition(addBtn, Anchor::BottomLeft, ccp(265.f, 22.f));

            this->refresh();
            return true;
        }

        void addRow(int idx, float y, char const* text, float value) {
            auto label = CCLabelBMFont::create(text, "bigFont.fnt");
            label->setScale(.4f);
            label->setAnchorPoint({ 0.f, .5f });
            m_mainLayer->addChildAtPosition(label, Anchor::BottomLeft, ccp(160.f, y + 10.f));

            auto slider = Slider::create(this, menu_selector(IconEditorPopup::onSlider), .7f);
            slider->getThumb()->setTag(idx);
            slider->setValue(value);
            m_mainLayer->addChildAtPosition(slider, Anchor::BottomLeft, ccp(268.f, y - 6.f));

            m_labels[idx] = label;
            m_sliders[idx] = slider;
        }

        void updateLabel(int idx) {
            std::string text;
            switch (idx) {
                case RowOutline:
                    text = m_opts.outline > 0 ? fmt::format("Borde: {} px", m_opts.outline) : "Borde: no";
                    break;
                case RowPixelate:
                    text = m_opts.pixelate > 0 ? fmt::format("Pixelado: {} px", m_opts.pixelate) : "Pixelado: no";
                    break;
                case RowHue:
                    text = fmt::format("Tono: {:+d}", static_cast<int>(std::round(m_opts.hue)));
                    break;
                case RowSaturation:
                    text = fmt::format("Saturacion: {}%", static_cast<int>(std::round(m_opts.saturation * 100.f)));
                    break;
                default:
                    text = fmt::format("Brillo: {:+d}", static_cast<int>(std::round(m_opts.brightness * 100.f)));
                    break;
            }
            m_labels[idx]->setString(text.c_str());
        }

        void onSlider(CCObject* sender) {
            auto thumb = static_cast<SliderThumb*>(sender);
            int idx = thumb->getTag();
            float v = std::clamp(thumb->getValue(), 0.f, 1.f);

            switch (idx) {
                case RowOutline:
                    m_opts.outline = static_cast<int>(std::round(v * 8.f));
                    break;
                case RowPixelate:
                    m_opts.pixelate = v < .03f ? 0 : 64 - static_cast<int>(std::round(v * 58.f));
                    break;
                case RowHue:
                    m_opts.hue = (v - .5f) * 360.f;
                    break;
                case RowSaturation:
                    m_opts.saturation = v * 2.f;
                    break;
                case RowBrightness:
                    m_opts.brightness = (v - .5f) * 2.f;
                    break;
                default:
                    return;
            }
            this->updateLabel(idx);
            this->refresh();
        }

        void onColor(CCObject*) {
            auto popup = ColorPickPopup::create(m_opts.outlineColor);
            popup->setCallback([this](ccColor4B const& c) {
                m_opts.outlineColor = { c.r, c.g, c.b };
                m_swatch->setColor(m_opts.outlineColor);
                this->refresh();
            });
            popup->show();
        }

        void onCancel(CCObject*) {
            this->onClose(nullptr);
        }

        void onAdd(CCObject*) {
            auto res = saveIcon(m_src, m_baseName, m_type, m_opts);
            if (res.isErr()) {
                Notification::create(res.unwrapErr(), NotificationIcon::Error)->show();
                return;
            }
            Notification::create(fmt::format("Icono \"{}\" anadido", res.unwrap()), NotificationIcon::Success)->show();
            this->onClose(nullptr);
            CCDirector::get()->replaceScene(CCTransitionFade::create(0.25f, GJGarageLayer::scene()));
        }

        // Vuelve a dibujar la vista previa (escala 2x).
        void refresh() {
            m_previewHolder->removeAllChildren();
            auto img = renderIcon(m_small, m_type, m_opts, 2);

            auto tex = new CCTexture2D();
            if (!tex->initWithData(
                    img.px.data(), kCCTexture2DPixelFormat_RGBA8888,
                    img.w, img.h, CCSize { static_cast<float>(img.w), static_cast<float>(img.h) }
                )) {
                tex->release();
                return;
            }
            tex->autorelease();

            auto spr = CCSprite::createWithTexture(tex);
            spr->setScale(std::min(1.9f, std::min(108.f / img.w, 108.f / img.h)));
            m_previewHolder->addChild(spr);
        }

    public:
        static IconEditorPopup* create(Image src, std::string baseName, IconType type) {
            auto ret = new IconEditorPopup();
            if (ret->init(std::move(src), std::move(baseName), type)) {
                ret->autorelease();
                return ret;
            }
            delete ret;
            return nullptr;
        }
    };
}

void openIconEditor(Image src, std::string baseName, IconType type) {
    if (auto popup = IconEditorPopup::create(std::move(src), std::move(baseName), type)) popup->show();
}

}
