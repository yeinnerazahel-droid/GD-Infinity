#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include "AIService.hpp"
#include "NeonBackdrop.hpp"

using namespace geode::prelude;

class $modify(GDInfinityMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        infinity::visual::addNeonBackdrop(this);
        return true;
    }
};

$on_mod(Loaded) {
    log::info("GD Infinity 0.2.0 loaded. AI transport and neon backdrop initialized.");
}
