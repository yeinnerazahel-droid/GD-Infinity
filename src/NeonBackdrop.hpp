#pragma once

#include <Geode/Geode.hpp>

namespace infinity::visual {
    inline void addNeonBackdrop(cocos2d::CCNode* parent) {
        if (!parent || !geode::Mod::get()->getSettingValue<bool>("neon-background")) return;

        auto size = cocos2d::CCDirector::sharedDirector()->getWinSize();
        auto intensity = geode::Mod::get()->getSettingValue<int64_t>("neon-intensity");

        auto base = cocos2d::CCLayerColor::create(cocos2d::ccc4(5, 7, 22, 255));
        base->setContentSize(size);
        parent->addChild(base, -100);

        auto addGlowBand = [parent, size, intensity](float y, float width, cocos2d::ccColor4B color, float duration) {
            auto band = cocos2d::CCLayerColor::create(
                color,
                width,
                intensity == 1 ? 2.f : (intensity == 2 ? 3.f : 4.f)
            );
            band->setPosition((size.width - width) * 0.5f, y);
            band->setOpacity(intensity == 1 ? 24 : (intensity == 2 ? 42 : 62));
            parent->addChild(band, -99);
            band->runAction(cocos2d::CCRepeatForever::create(
                cocos2d::CCSequence::create(
                    cocos2d::CCFadeTo::create(duration, intensity == 1 ? 48 : (intensity == 2 ? 82 : 120)),
                    cocos2d::CCFadeTo::create(duration, intensity == 1 ? 18 : (intensity == 2 ? 28 : 42)),
                    nullptr
                )
            ));
        };

        addGlowBand(size.height * 0.25f, size.width * 0.82f, cocos2d::ccc4(0, 220, 255, 255), 2.8f);
        addGlowBand(size.height * 0.72f, size.width * 0.68f, cocos2d::ccc4(190, 35, 255, 255), 3.4f);
        addGlowBand(size.height * 0.48f, size.width * 0.92f, cocos2d::ccc4(20, 90, 255, 255), 4.1f);
    }
}
