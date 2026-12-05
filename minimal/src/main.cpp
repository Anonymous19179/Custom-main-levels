#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/modify/GameLevelManager.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

std::vector<int> getOrder() {
    std::vector<int> res;
    auto str = Mod::get()->getSettingValue<std::string>("level-order");
    for (auto p : geode::utils::string::split(str, ",")) {
        if (auto n = geode::utils::numFromString<int>(geode::utils::string::trim(p))) {
            res.push_back(n.unwrap());
        }
    }
    if (res.empty()) {
        res = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, -2, -1};
    }
    return res;
}

void saveOrder(const std::vector<int>& ord) {
    std::string out;
    for (size_t i = 0; i < ord.size(); ++i) {
        if (i > 0) out += ", ";
        out += std::to_string(ord[i]);
    }
    Mod::get()->setSettingValue<std::string>("level-order", out);
}

struct DiffOption {
    const char* name;
    GJDifficulty diff;
    int demonDiff;
};

static const std::vector<DiffOption> kDifficulties = {
    {"Auto", GJDifficulty::Auto, 0},
    {"Easy", GJDifficulty::Easy, 0},
    {"Normal", GJDifficulty::Normal, 0},
    {"Hard", GJDifficulty::Hard, 0},
    {"Harder", GJDifficulty::Harder, 0},
    {"Insane", GJDifficulty::Insane, 0},
    {"Easy Demon", GJDifficulty::DemonEasy, 1},
    {"Medium Demon", GJDifficulty::DemonMedium, 2},
    {"Hard Demon", GJDifficulty::Demon, 3},
    {"Insane Demon", GJDifficulty::DemonInsane, 4},
    {"Extreme Demon", GJDifficulty::DemonExtreme, 5}
};

class IdPopup : public geode::Popup {
protected:
    GJGameLevel* m_lvl = nullptr;
    geode::TextInput* m_inId = nullptr;
    geode::TextInput* m_inStars = nullptr;
    CCLabelBMFont* m_diffLabel = nullptr;
    int m_diffIndex = 3;

    bool init(GJGameLevel* l) {
        if (!Popup::init(290.f, 205.f)) return false;
        m_lvl = l;
        this->setTitle("Configurar Main Level");
        auto s = m_mainLayer->getContentSize();

        auto lblId = CCLabelBMFont::create("ID (>22):", "goldFont.fnt");
        lblId->setScale(0.55f);
        lblId->setPosition({85.f, s.height - 55.f});
        m_mainLayer->addChild(lblId);

        m_inId = geode::TextInput::create(95.f, "23", "bigFont.fnt");
        m_inId->setFilter("0123456789");
        m_inId->setString("23");
        m_inId->setPosition({195.f, s.height - 55.f});
        m_mainLayer->addChild(m_inId);

        auto lblStars = CCLabelBMFont::create("Estrellas:", "goldFont.fnt");
        lblStars->setScale(0.55f);
        lblStars->setPosition({85.f, s.height - 92.f});
        m_mainLayer->addChild(lblStars);

        m_inStars = geode::TextInput::create(95.f, "5", "bigFont.fnt");
        m_inStars->setFilter("0123456789");
        m_inStars->setString("5");
        m_inStars->setPosition({195.f, s.height - 92.f});
        m_mainLayer->addChild(m_inStars);

        auto leftSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        leftSpr->setScale(0.6f);
        auto leftBtn = CCMenuItemSpriteExtra::create(leftSpr, this, menu_selector(IdPopup::onPrevDiff));
        leftBtn->setPosition({55.f, s.height - 130.f});
        m_buttonMenu->addChild(leftBtn);

        m_diffLabel = CCLabelBMFont::create(kDifficulties[m_diffIndex].name, "bigFont.fnt");
        m_diffLabel->setScale(0.55f);
        m_diffLabel->setPosition({s.width / 2.f, s.height - 130.f});
        m_mainLayer->addChild(m_diffLabel);

        auto rightSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        rightSpr->setScale(0.6f);
        rightSpr->setFlipX(true);
        auto rightBtn = CCMenuItemSpriteExtra::create(rightSpr, this, menu_selector(IdPopup::onNextDiff));
        rightBtn->setPosition({s.width - 55.f, s.height - 130.f});
        m_buttonMenu->addChild(rightBtn);

        auto saveBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Guardar", "goldFont.fnt", "GJ_button_01.png", 0.8f),
            this,
            menu_selector(IdPopup::onSave)
        );
        saveBtn->setPosition({s.width / 2.f - 58.f, 30.f});
        m_buttonMenu->addChild(saveBtn);

        auto delBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Eliminar", "goldFont.fnt", "GJ_button_06.png", 0.8f),
            this,
            menu_selector(IdPopup::onDelete)
        );
        delBtn->setPosition({s.width / 2.f + 58.f, 30.f});
        m_buttonMenu->addChild(delBtn);

        return true;
    }

    void onPrevDiff(CCObject*) {
        int total = kDifficulties.size();
        m_diffIndex = (m_diffIndex - 1 + total) % total;
        m_diffLabel->setString(kDifficulties[m_diffIndex].name);
    }

    void onNextDiff(CCObject*) {
        int total = kDifficulties.size();
        m_diffIndex = (m_diffIndex + 1) % total;
        m_diffLabel->setString(kDifficulties[m_diffIndex].name);
    }
    void onSave(CCObject*) {
                auto r = geode::utils::numFromString<int>(m_inId->getString());
        if (!r || r.unwrap() <= 22 || (r.unwrap() >= 3000 && r.unwrap() <= 5999)) {
            return FLAlertLayer::create("Error", "Usa una ID mayor a 22 (excepto 3000-5999, reservadas por el juego).", "OK")->show();
        }

        int id = r.unwrap();

        int stars = 5;
        if (auto sr = geode::utils::numFromString<int>(m_inStars->getString())) {
            stars = std::clamp(sr.unwrap(), 0, 99);
        }

        std::string lvlStr = std::string(m_lvl->m_levelString);
        if (lvlStr.empty()) {
            return FLAlertLayer::create("Error", "El nivel no tiene datos guardados. Entra al editor, dale a Save and Exit e intentalo de nuevo.", "OK")->show();
        }

        auto m = Mod::get();
        std::string p = fmt::format("lvl_{}_", id);
        m->setSavedValue<bool>(p + "on", true);
        m->setSavedValue<std::string>(p + "name", std::string(m_lvl->m_levelName));
        m->setSavedValue<std::string>(p + "str", lvlStr);
        m->setSavedValue<int64_t>(p + "song", m_lvl->m_audioTrack);
        m->setSavedValue<int64_t>(p + "songID", m_lvl->m_songID);
        m->setSavedValue<int64_t>(p + "stars", stars);
        m->setSavedValue<int64_t>(p + "diffIdx", m_diffIndex);

        auto ord = getOrder();
        if (std::find(ord.begin(), ord.end(), id) == ord.end()) {
            ord.push_back(id);
            saveOrder(ord);
        }

        FLAlertLayer::create("Listo", fmt::format("Nivel guardado con ID {} ({} estrellas)!", id, stars), "OK")->show();
        this->onClose(nullptr);
    }

    void onDelete(CCObject*) {
        auto r = geode::utils::numFromString<int>(m_inId->getString());
        if (!r || r.unwrap() <= 22) {
            return FLAlertLayer::create("Error", "Escribe la ID (>22) que quieres eliminar.", "OK")->show();
        }
        int id = r.unwrap();

        auto m = Mod::get();
        std::string p = fmt::format("lvl_{}_", id);
        m->setSavedValue<bool>(p + "on", false);
        m->setSavedValue<std::string>(p + "str", "");

        auto ord = getOrder();
        auto it = std::remove(ord.begin(), ord.end(), id);
        if (it != ord.end()) {
            ord.erase(it, ord.end());
            saveOrder(ord);
        }

        FLAlertLayer::create("Eliminado", fmt::format("Se elimino el Main Level con ID {}.", id), "OK")->show();
        this->onClose(nullptr);
    }

public:
    static IdPopup* create(GJGameLevel* l) {
        auto ret = new IdPopup();
        if (ret && ret->init(l)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(MyLevelSelectLayer, LevelSelectLayer) {
    bool init(int page) {
        if (!LevelSelectLayer::init(page)) return false;

        auto sc = typeinfo_cast<BoomScrollLayer*>(this->getChildByID("levels-list"));
        auto ids = getOrder();
        if (!sc || ids.empty()) return true;

        if (sc->m_dots) {
            for (auto* dot : CCArrayExt<CCNode*>(sc->m_dots)) {
                dot->removeFromParent();
            }
            sc->m_dots->removeAllObjects();
        }

        if (sc->m_dynamicObjects) {
            sc->m_dynamicObjects->removeAllObjects();
            sc->m_dynamic = false;
        }

        auto pages = CCArray::create();
        for (int id : ids) {
            GJGameLevel* l = nullptr;
            if (id > 0) {
                l = GameLevelManager::sharedState()->getMainLevel(id, false);
            } else {
                l = GJGameLevel::create();
                l->m_levelID = id;
            }
            if (l) {
                auto lp = LevelPage::create(l);
                lp->updateDynamicPage(l);
                pages->addObject(lp);
            }
        }

        if (pages->count() > 0) {
            sc->m_extendedLayer->removeAllChildren();
            sc->m_pages->removeAllObjects();
            sc->m_pages->addObjectsFromArray(pages);

            auto winSize = CCDirector::sharedDirector()->getWinSize();
            float spacing = 12.f;
            float totalWidth = (pages->count() - 1) * spacing;
            float startX = (winSize.width - totalWidth) / 2.f;

            for (unsigned int i = 0; i < pages->count(); ++i) {
                auto dot = CCSprite::createWithSpriteFrameName("gj_navDotBtn_off_001.png");
                if (!dot) dot = CCSprite::create("smallDot.png");
                if (dot) {
                    dot->setPosition({startX + i * spacing, 16.f});
                    sc->addChild(dot, 5);
                    if (sc->m_dots) sc->m_dots->addObject(dot);
                }
            }

            sc->updatePages();

            int totalPages = pages->count();
            int target = (page >= 0 && page < totalPages) ? page : 0;
            sc->moveToPage(target);
            this->scrollLayerMoved(sc->m_extendedLayer->getPosition());
        }

        return true;
    }

    ccColor3B colorForPage(int page) {
        auto ids = getOrder();
        int totalIds = ids.size();
        if (page >= 0 && page < totalIds) {
            int id = ids[page];
            if (id > 22) return {40, 125, 255};
            if (id == -2) return LevelSelectLayer::colorForPage(22);
            if (id == -1) return LevelSelectLayer::colorForPage(23);
            if (id >= 1 && id <= 22) return LevelSelectLayer::colorForPage(id - 1);
        }
        return {40, 125, 255};
    }
};

class $modify(MyGameLevelManager, GameLevelManager) {
    GJGameLevel* getMainLevel(int id, bool noStr) {
        std::string p = fmt::format("lvl_{}_", id);
        auto m = Mod::get();
        if (m->getSavedValue<bool>(p + "on", false)) {
            auto l = GJGameLevel::create();
            l->m_levelID = id;
            l->m_levelName = m->getSavedValue<std::string>(p + "name", "Custom");
            l->m_stars = m->getSavedValue<int64_t>(p + "stars", 5);
            l->m_audioTrack = m->getSavedValue<int64_t>(p + "song", 0);
            l->m_songID = m->getSavedValue<int64_t>(p + "songID", 0);

            int maxIdx = kDifficulties.size() - 1;
            int diffIdx = std::clamp(int(m->getSavedValue<int64_t>(p + "diffIdx", 3)), 0, maxIdx);
            const auto& opt = kDifficulties[diffIdx];
            l->m_difficulty = opt.diff;
            if (opt.demonDiff > 0) {
                l->m_demon = 1;
                l->m_demonDifficulty = opt.demonDiff;
            }

            l->m_levelType = GJLevelType::Main;
            l->m_levelString = m->getSavedValue<std::string>(p + "str", "");
            return l;
        }
        return GameLevelManager::getMainLevel(id, noStr);
    }
};

class $modify(MyPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (level && level->m_levelID > 22) {
            std::string p = fmt::format("lvl_{}_", level->m_levelID);
            auto m = Mod::get();
            if (m->getSavedValue<bool>(p + "on", false)) {
                auto savedStr = m->getSavedValue<std::string>(p + "str", "");
                if (!savedStr.empty()) {
                    level->m_levelString = savedStr;
                }
            }
        }
        return PlayLayer::init(level, dontCreateObjects);
    }
};

class $modify(MyEditLevelLayer, EditLevelLayer) {
    bool init(GJGameLevel* l) {
        if (!EditLevelLayer::init(l)) return false;
        if (auto menu = this->getChildByID("level-actions-menu")) {
            auto spr = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
            spr->setScale(0.75f);
            auto btn = CCMenuItemSpriteExtra::create(
                spr,
                this,
                menu_selector(MyEditLevelLayer::onIdBtn)
            );
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }

    void onIdBtn(CCObject*) {
        if (m_level) {
            IdPopup::create(m_level)->show();
        }
    }
};
