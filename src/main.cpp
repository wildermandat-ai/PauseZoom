#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

class ZoomOverlay : public CCLayer {
protected:
    PlayLayer* m_playLayer = nullptr;
    PauseLayer* m_pauseLayer = nullptr;
    CCMenu* m_controlsMenu = nullptr;
    CCPoint m_lastTouchPos;
    float m_currentScale = 1.0f;
    float m_originalScale = 1.0f;
    CCPoint m_originalPos;

public:
    static ZoomOverlay* create(PlayLayer* playLayer, PauseLayer* pauseLayer) {
        auto ret = new ZoomOverlay();
        if (ret && ret->init(playLayer, pauseLayer)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init(PlayLayer* playLayer, PauseLayer* pauseLayer) {
        if (!CCLayer::init()) return false;

        m_playLayer = playLayer;
        m_pauseLayer = pauseLayer;

        m_originalScale = m_playLayer->getScale();
        m_originalPos = m_playLayer->getPosition();
        m_currentScale = m_originalScale;

        this->setTouchEnabled(true);
        this->setTouchMode(kCCTouchesOneByOne);

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        m_controlsMenu = CCMenu::create();
        m_controlsMenu->setPosition({0, 0});
        this->addChild(m_controlsMenu);

        // Boton Zoom In (+)
        auto zoomInSpr = ButtonSprite::create("+", 30, true, "bigFont.fnt", "GJ_button_01.png", 30.f, 0.8f);
        auto zoomInBtn = CCMenuItemSpriteExtra::create(zoomInSpr, this, menu_selector(ZoomOverlay::onZoomIn));
        zoomInBtn->setPosition({winSize.width - 40.f, winSize.height / 2.f + 25.f});
        m_controlsMenu->addChild(zoomInBtn);

        // Boton Zoom Out (-)
        auto zoomOutSpr = ButtonSprite::create("-", 30, true, "bigFont.fnt", "GJ_button_01.png", 30.f, 0.8f);
        auto zoomOutBtn = CCMenuItemSpriteExtra::create(zoomOutSpr, this, menu_selector(ZoomOverlay::onZoomOut));
        zoomOutBtn->setPosition({winSize.width - 40.f, winSize.height / 2.f - 25.f});
        m_controlsMenu->addChild(zoomOutBtn);

        // Boton Cerrar (X)
        auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        closeSpr->setScale(0.75f);
        auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(ZoomOverlay::onClose));
        closeBtn->setPosition({35.f, winSize.height - 35.f});
        m_controlsMenu->addChild(closeBtn);

        return true;
    }

    void updateZoom(float deltaScale) {
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        CCPoint screenCenter = {winSize.width / 2.f, winSize.height / 2.f};

        float newScale = std::clamp(m_currentScale + deltaScale, 0.5f, 8.0f);
        if (newScale == m_currentScale) return;

        CCPoint currentPos = m_playLayer->getPosition();
        CCPoint offsetFromCenter = currentPos - screenCenter;
        float ratio = newScale / m_currentScale;

        m_playLayer->setScale(newScale);
        m_playLayer->setPosition(screenCenter + offsetFromCenter * ratio);
        m_currentScale = newScale;
    }

    void onZoomIn(CCObject*) {
        this->updateZoom(0.5f);
    }

    void onZoomOut(CCObject*) {
        this->updateZoom(-0.5f);
    }

    void onClose(CCObject*) {
        m_playLayer->setScale(m_originalScale);
        m_playLayer->setPosition(m_originalPos);
        m_pauseLayer->setVisible(true);
        this->removeFromParentAndCleanup(true);
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        m_lastTouchPos = touch->getLocation();
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        CCPoint currentPos = touch->getLocation();
        CCPoint delta = currentPos - m_lastTouchPos;
        m_playLayer->setPosition(m_playLayer->getPosition() + delta);
        m_lastTouchPos = currentPos;
    }

    void registerWithTouchDispatcher() override {
        CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, -500, true);
    }
};

class $modify(ZoomPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto playLayer = PlayLayer::get();
        if (!playLayer) return;

        auto zoomSpr = CCSprite::createWithSpriteFrameName("GJ_zoomInBtn_001.png");
        if (!zoomSpr) {
            zoomSpr = ButtonSprite::create("Zoom", 40, true, "bigFont.fnt", "GJ_button_01.png", 30.f, 0.6f);
        } else {
            zoomSpr->setScale(0.85f);
        }

        auto zoomBtn = CCMenuItemSpriteExtra::create(
            zoomSpr,
            this,
            menu_selector(ZoomPauseLayer::onEnterZoomMode)
        );

        if (auto rightMenu = this->getChildByID("right-button-menu")) {
            rightMenu->addChild(zoomBtn);
            rightMenu->updateLayout();
        } else {
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            auto menu = CCMenu::create();
            menu->setPosition({winSize.width - 40.f, 40.f});
            menu->addChild(zoomBtn);
            this->addChild(menu);
        }
    }

    void onEnterZoomMode(CCObject*) {
        auto playLayer = PlayLayer::get();
        if (!playLayer) return;

        this->setVisible(false);
        auto overlay = ZoomOverlay::create(playLayer, this);
        if (auto scene = CCDirector::sharedDirector()->getRunningScene()) {
            scene->addChild(overlay, 1000);
        }
    }
};
