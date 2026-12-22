#include <Geode/Geode.hpp>
#include <Geode/modify/CCTouchDispatcher.hpp>
#include <cmath>
#include <vector>

using namespace geode::prelude;

class TouchRingNode : public CCNode {
public:
    static TouchRingNode* create(CCPoint pos) {
        auto ret = new TouchRingNode();
        if (ret && ret->init(pos)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init(CCPoint pos) {
        if (!CCNode::init()) return false;

        this->setPosition(pos);
        this->setZOrder(999999);

        auto color = Mod::get()->getSettingValue<ccColor4B>("color");
        float radius = static_cast<float>(Mod::get()->getSettingValue<double>("scale"));
        float borderWidth = static_cast<float>(Mod::get()->getSettingValue<double>("outline-width"));
        int fillAlpha = static_cast<int>(Mod::get()->getSettingValue<int64_t>("fill-opacity"));
        float duration = static_cast<float>(Mod::get()->getSettingValue<double>("duration"));

        auto drawNode = CCDrawNode::create();

        ccColor4F fillColor = {
            color.r / 255.f,
            color.g / 255.f,
            color.b / 255.f,
            fillAlpha / 255.f
        };

        ccColor4F borderColor = {
            color.r / 255.f,
            color.g / 255.f,
            color.b / 255.f,
            color.a / 255.f
        };

        constexpr int segments = 64;
        std::vector<CCPoint> vertices(segments);
        for (int i = 0; i < segments; ++i) {
            float angle = 2.0f * static_cast<float>(M_PI) * i / segments;
            vertices[i] = ccp(radius * std::cos(angle), radius * std::sin(angle));
        }

        drawNode->drawPolygon(vertices.data(), segments, fillColor, borderWidth, borderColor);
        this->addChild(drawNode);

        drawNode->runAction(CCSequence::create(
            CCFadeOut::create(duration),
            CCCallFunc::create(this, callfunc_selector(TouchRingNode::removeSelf)),
            nullptr
        ));

        return true;
    }

    void removeSelf() {
        this->removeFromParentAndCleanup(true);
    }
};

class $modify(ShowTouchesDispatcher, CCTouchDispatcher) {
    void touches(CCSet* touches, CCEvent* event, unsigned int index) {
        CCTouchDispatcher::touches(touches, event, index);

        if (index != CCTOUCHBEGAN) return;
        if (!Mod::get()->getSettingValue<bool>("enabled")) return;

        auto scene = CCDirector::sharedDirector()->getRunningScene();
        if (!scene || !touches) return;

        for (CCSetIterator it = touches->begin(); it != touches->end(); ++it) {
            if (auto touch = typeinfo_cast<CCTouch*>(*it)) {
                auto ring = TouchRingNode::create(touch->getLocation());
                scene->addChild(ring);
            }
        }
    }
};
