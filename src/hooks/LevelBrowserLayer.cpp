// Copyright 2025 GDSRWave
#include <Geode/cocos/support/zip_support/ZipUtils.h>
#include <fmt/core.h>
#include <cmath>
#include <random>
#include <string>
#include <Geode/Geode.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/binding/LocalLevelManager.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/utils/cocos.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/base64.hpp>
#include "../utils/shared.hpp"
#include "../utils/StringGen.hpp"
#include "../ui/JFPMenuLayer.hpp"

#include "../utils/paths.hpp"

using namespace geode::prelude;
// Builds a level object from the generated level keys. Replaces the GMD API
// dependency and mirrors what its importer did for .gmd files.
static GJGameLevel* jfpImportLevel(std::string data) {
    std::replace(data.begin(), data.end(), '\0', ' ');
    data = "<?xml version=\"1.0\"?><plist version=\"1.0\" gjver=\"2.0\">"
        "<dict><k>root</k>" + data + "</dict></plist>";

    auto dict = std::make_unique<DS_Dictionary>();
    if (!dict->loadRootSubDictFromString(data)) return nullptr;
    dict->stepIntoSubDictWithKey("root");

    auto level = GJGameLevel::create();
    level->dataLoaded(dict.get());

    level->m_isEditable = true;
    level->m_levelType = GJLevelType::Editor;
    level->m_stars = 0;
    level->m_demon = 0;
    level->m_dailyID = 0;
    level->m_gauntletLevel = false;
    level->m_gauntletLevel2 = false;

    // the description is base64 encoded twice by jfpStringGen
    if (!level->m_levelDesc.empty()) {
        auto res = geode::utils::base64::decodeString(level->m_levelDesc);
        if (res.isOk()) level->m_levelDesc = res.unwrap();
    }
    if (level->m_levelString.empty()) {
        level->m_levelString = dict->getStringForKey("k4");
    }
    return level;
}

#include <Geode/modify/LevelBrowserLayer.hpp>
class $modify(LBGenerateLevelLayer, LevelBrowserLayer) {
    bool init(GJSearchObject* s) {
        if (!LevelBrowserLayer::init(s)) {
            return false;
        }

        if (Mod::get()->getSavedValue<bool>("opt-u-waveman-button-shown")) {
            if (s->m_searchType != SearchType::MyLevels) return true;
            auto genButton = CCMenuItemSpriteExtra::create(
                CircleButtonSprite::createWithSpriteFrameName(
                    "waveman_s.png"_spr, .90f,
                    CircleBaseColor::Cyan,
                    CircleBaseSize::Medium),
                this,
                menu_selector(LBGenerateLevelLayer::onGenButton));

            auto menu = this->getChildByID("my-levels-menu");
            menu->addChild(genButton);
            genButton->setID("generate-level-button"_spr);
            menu->updateLayout();
        }

        return true;
    }

    // waveman button callback -- return type here must be void and parameter
    // must be CCObject*
    void onGenButton(CCObject*) {
        // Special thanks to HJFod for their work on GDShare and GMD-API,
        // which was used as reference here - https://github.com/HJfod
        std::srand(std::time(0));
        auto waveman = toStdPath(Mod::get()->getSaveDir()) / "waveman.gmd";
        std::string levelString = JFPGen::jfpStringGen(true);
        if (levelString.empty()) return;
        JFPGen::exportLvlStringGMD(waveman, levelString);

        // convert to GJGameLevel
        auto level = jfpImportLevel(levelString);
        if (!level) return FLAlertLayer::create(
            "Import Error", "Unable to parse level data", "Sure thing...")->show();

        // Insert level object into local list
        LocalLevelManager::get()->m_localLevels->insertObject(level, 0);

        // create new scene
        auto newScene = CCScene::create();
        auto newLayer = LevelBrowserLayer::create(
            GJSearchObject::create(SearchType::MyLevels));
        newScene->addChild(newLayer);
        CCDirector::sharedDirector()->replaceScene(newScene);
    }
};
