#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

enum class DecoStyle {
    Kocmoc,
    KocmocUnleashed,
    NineCircles,
    Bloodbath,
    Sunshine
};

struct StylePalette {
    ccColor3B bgFill;
    ccColor3B borderGlow;
    ccColor3B innerDetail;
    ccColor3B spikeCore;
    int innerObjectID;
    int glowObjectID;
    bool useBlending;
};

static StylePalette getPaletteForStyle(DecoStyle style) {
    switch (style) {
        case DecoStyle::Kocmoc:
            return {
                {18, 10, 42},     // Глубокий фиолетово-синий фон блока
                {155, 85, 255},   // Фиолетово-неоновая обводка
                {90, 45, 190},    // Внутренние космические панели
                {210, 140, 255},  // Подсветка шипов
                1705,             // Tech панель
                503,              // Glow
                true
            };
        case DecoStyle::KocmocUnleashed:
            return {
                {10, 10, 12},     // Почти чёрный обсидиан
                {255, 255, 255},  // Контрастная белая обводка
                {55, 55, 62},     // Стальные внутренние элементы
                {240, 240, 255},  // Белый неон шипов
                1889,             // Готическая/техно арка
                503,
                true
            };
        case DecoStyle::NineCircles:
            return {
                {25, 0, 0},       // Тёмно-красная основа
                {255, 20, 20},    // Ярко-красная NC-обводка
                {180, 10, 10},    // Внутренний узор
                {255, 60, 60},    // Контур шипов
                693,              // Диагональный NC-скос
                503,
                true
            };
        case DecoStyle::Bloodbath:
            return {
                {32, 4, 4},       // Кроваво-чёрный камень
                {210, 15, 15},    // Багровое свечение
                {110, 10, 10},    // Тёмно-алые вставки
                {255, 30, 30},    // Огненно-красные шипы
                1706,             // Индустриальный узор
                503,
                true
            };
        case DecoStyle::Sunshine:
        default:
            return {
                {255, 195, 45},   // Тёплый солнечно-жёлтый блок
                {255, 250, 210},  // Мягкий белый/кремовый блик
                {255, 140, 30},   // Оранжево-персиковый узор
                {255, 110, 60},   // Яркий коралловый контур шипов
                468,              // Геометрическая рамка
                503,
                false
            };
    }
}

class AutoDecoPopup : public geode::Popup<EditorUI*> {
protected:
    EditorUI* m_editorUI = nullptr;

    bool setup(EditorUI* editorUI) override {
        m_editorUI = editorUI;
        this->setTitle("AutoDeco — Выбор стиля");

        auto winSize = m_mainLayer->getContentSize();
        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        m_mainLayer->addChild(menu);

        struct ButtonInfo {
            const char* label;
            DecoStyle style;
            const char* sprite;
        };

        std::vector<ButtonInfo> buttons = {
            {"KOCMOC", DecoStyle::Kocmoc, "GJ_button_05.png"},
            {"KOCMOC Unleashed", DecoStyle::KocmocUnleashed, "GJ_button_04.png"},
            {"Nine Circles", DecoStyle::NineCircles, "GJ_button_06.png"},
            {"Bloodbath", DecoStyle::Bloodbath, "GJ_button_06.png"},
            {"Sunshine", DecoStyle::Sunshine, "GJ_button_02.png"}
        };

        float startY = winSize.height - 65.f;
        float gapY = 36.f;

        for (size_t i = 0; i < buttons.size(); ++i) {
            auto spr = ButtonSprite::create(buttons[i].label, 180, true, "bigFont.fnt", buttons[i].sprite, 28.f, 0.75f);
            auto btn = CCMenuItemSpriteExtra::create(
                spr,
                this,
                menu_selector(AutoDecoPopup::onSelectStyle)
            );
            btn->setTag(static_cast<int>(buttons[i].style));
            btn->setPosition({winSize.width / 2.f, startY - gapY * i});
            menu->addChild(btn);
        }

        return true;
    }

    void onSelectStyle(CCObject* sender) {
        if (!m_editorUI) return;
        auto style = static_cast<DecoStyle>(sender->getTag());
        applyDecoToSelection(style);
        this->onClose(nullptr);
    }

    void applyDecoToSelection(DecoStyle style) {
        auto selected = m_editorUI->getSelectedObjects();
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create("AutoDeco", "Сначала выдели блоки или шипы в редакторе!", "ОК")->show();
            return;
        }

        auto editorLayer = m_editorUI->m_editorLayer;
        if (!editorLayer) return;

        StylePalette pal = getPaletteForStyle(style);
        auto createdObjects = CCArray::create();

        for (auto* obj : CCArrayExt<GameObject*>(selected)) {
            if (!obj) continue;

            CCPoint pos = obj->getPosition();
            float rot = obj->getRotation();
            bool isHazard = (obj->m_objectType == GameObjectType::Hazard || obj->m_objectType == GameObjectType::AnimatedHazard);

            // 1. Внутренняя подложка без коллизии (No Touch)
            if (!isHazard) {
                if (auto baseFill = editorLayer->createObject(211, pos, false)) {
                    baseFill->setRotation(rot);
                    baseFill->setScale(obj->getScale() * 0.96f);
                    baseFill->m_isNoTouch = true;
                    baseFill->setObjectColor(pal.bgFill);
                    baseFill->m_zLayer = ZLayer::B2;
                    baseFill->m_zOrder = 1;
                    createdObjects->addObject(baseFill);
                }

                // 2. Внутренний узор стиля
                if (auto inner = editorLayer->createObject(pal.innerObjectID, pos, false)) {
                    inner->setRotation(rot);
                    inner->setScale(obj->getScale() * 0.85f);
                    inner->m_isNoTouch = true;
                    inner->setObjectColor(pal.innerDetail);
                    inner->m_zLayer = ZLayer::B1;
                    inner->m_zOrder = 2;
                    createdObjects->addObject(inner);
                }
            }

            // 3. Внешнее свечение / обводка по краю
            if (auto glow = editorLayer->createObject(pal.glowObjectID, pos, false)) {
                glow->setRotation(rot);
                glow->setScale(obj->getScale() * (isHazard ? 0.75f : 1.05f));
                glow->m_isNoTouch = true;
                glow->setObjectColor(isHazard ? pal.spikeCore : pal.borderGlow);
                glow->m_zLayer = ZLayer::T1;
                glow->m_zOrder = 5;
                createdObjects->addObject(glow);
            }
        }

        if (createdObjects->count() > 0) {
            m_editorUI->selectObjects(createdObjects, true);
            m_editorUI->updateButtons();
            Notification::create("Декор применён!", NotificationIcon::Success)->show();
        }
    }

public:
    static AutoDecoPopup* create(EditorUI* editorUI) {
        auto ret = new AutoDecoPopup();
        if (ret && ret->initAnchored(260.f, 250.f, editorUI)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(AutoDecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        if (auto rightMenu = this->getChildByID("editor-buttons-menu")) {
            auto spr = ButtonSprite::create("Deco", 40, true, "bigFont.fnt", "GJ_button_01.png", 30.f, 0.5f);
            auto btn = CCMenuItemSpriteExtra::create(
                spr,
                this,
                menu_selector(AutoDecoEditorUI::onOpenAutoDeco)
            );
            btn->setID("autodeco-button"_spr);
            rightMenu->addChild(btn);
            rightMenu->updateLayout();
        }

        return true;
    }

    void onOpenAutoDeco(CCObject*) {
        AutoDecoPopup::create(this)->show();
    }
};
