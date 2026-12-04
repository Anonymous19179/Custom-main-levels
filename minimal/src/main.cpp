#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/modify/GameLevelManager.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
using namespace geode::prelude;

std::vector<int> getOrder() {
    std::vector<int> res;
    for (auto p : geode::utils::string::split(Mod::get()->getSettingValue<std::string>("level-order"), ",")) {
        if (auto n = geode::utils::numFromString<int>(geode::utils::string::trim(p))) res.push_back(n.unwrap());
    }
    return res;
}

class IdPopup : public geode::Popup {
protected:
    GJGameLevel* m_lvl = nullptr;
    geode::TextInput* m_in = nullptr;
    bool init(GJGameLevel* l) {
        if (!Popup::init(240.f, 145.f)) return false;
        m_lvl = l;
        this->setTitle("ID del Main Level (>22)");
        auto s = m_mainLayer->getContentSize();
        m_in = geode::TextInput::create(130.f, "100", "bigFont.fnt");
        m_in->setFilter("0123456789");
        m_in->setString("100");
        m_in->setPosition({s.width / 2, s.height / 2 + 5.f});
        m_mainLayer->addChild(m_in);
        auto btn = CCMenuItemSpriteExtra::create(ButtonSprite::create("Guardar"), this, menu_selector(IdPopup::onSave));
        btn->setPosition({s.width / 2, 30.f});
        m_buttonMenu->addChild(btn);
        return true;
    }
    void onSave(CCObject*) {
        auto r = geode::utils::numFromString<int>(m_in->getString());
        if (!r || r.unwrap() <= 22) return FLAlertLayer::create("Error", "Usa un numero mayor a 22", "OK")->show();
        int id = r.unwrap();
        auto m = Mod::get();
        std::string p = fmt::format("lvl_{}_", id);
        m->setSavedValue<bool>(p + "on", true);
        m->setSavedValue<std::string>(p + "name", std::string(m_lvl->m_levelName));
        m->setSavedValue<std::string>(p + "str", std::string(m_lvl->m_levelString));
        m->setSavedValue<int64_t>(p + "song", m_lvl->m_audioTrack);
        m->setSavedValue<int64_t>(p + "songID", m_lvl->m_songID);
        auto ord = getOrder();
        if (std::find(ord.begin(), ord.end(), id) == ord.end()) {
            auto cur = m->getSettingValue<std::string>("level-order");
            m->setSettingValue<std::string>("level-order", cur.empty() ? std::to_string(id) : cur + ", " + std::to_string(id));
        }
        FLAlertLayer::create("Listo", "Nivel guardado como Main Level!", "OK")->show();
        this->onClose(nullptr);
    }
public:
    static IdPopup* create(GJGameLevel* l) {
        auto ret = new IdPopup();
        if (ret && ret->init(l)) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret); return nullptr;
    }
};

class $modify(MyLevelSelectLayer, LevelSelectLayer) {
    bool init(int page) {
        if (!LevelSelectLayer::init(page)) return false;
        auto sc = typeinfo_cast<BoomScrollLayer*>(this->getChildByID("levels-list"));
        auto ids = getOrder();
        if (!sc || ids.empty()) return true;
        auto pages = CCArray::create();
        for (int id : ids) {
            GJGameLevel* l = id > 0 ? GameLevelManager::sharedState()->getMainLevel(id, false) : GJGameLevel::create();
            if (id <= 0) l->m_levelID = id;
            if (l) pages->addObject(LevelPage::create(l));
        }
        if (pages->count() > 0) {
            sc->m_pages->removeAllObjects();
            sc->m_pages->addObjectsFromArray(pages);
            sc->updatePages();
            sc->moveToPage(page < (int)pages->count() ? page : 0);
        }
        return true;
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
            l->m_stars = 5;
            l->m_audioTrack = m->getSavedValue<int64_t>(p + "song", 0);
            l->m_songID = m->getSavedValue<int64_t>(p + "songID", 0);
            l->m_difficulty = GJDifficulty::Hard;
            l->m_levelType = GJLevelType::Main;
            if (!noStr) l->m_levelString = m->getSavedValue<std::string>(p + "str", "");
            return l;
        }
        return GameLevelManager::getMainLevel(id, noStr);
    }
};

class $modify(MyEditLevelLayer, EditLevelLayer) {
    bool init(GJGameLevel* l) {
        if (!EditLevelLayer::init(l)) return false;
        if (auto menu = this->getChildByID("level-actions-menu")) {
            auto spr = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
            spr->setScale(0.75f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(MyEditLevelLayer::onIdBtn));
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }
    void onIdBtn(CCObject*) { if (m_level) IdPopup::create(m_level)->show(); }
};
