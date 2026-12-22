#include <Geode/Geode.hpp>
#include <Geode/modify/CCTouchDispatcher.hpp>
#include <cmath>
#include <unordered_map>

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

        auto outlineColor = Mod::get()->getSettingValue<ccColor4B>("color");
        bool enableFill = Mod::get()->getSettingValue<bool>("enable-fill");
        auto fillColor = Mod::get()->getSettingValue<ccColor4B>("fill-color");
        float scale = Mod::get()->getSettingValue<float>("scale");
        float borderWidth = Mod::get()->getSettingValue<float>("outline-width");

        if (scale <= 0.01f || scale > 10.0f) scale = 1.0f;
        if (borderWidth <= 0.01f || borderWidth > 20.0f) borderWidth = 2.0f;

        float radius = 10.0f * scale;

        auto drawNode = CCDrawNode::create();

        // Внутренняя заливка (включена по умолчанию, настраивается свой цвет и прозрачность)
        if (enableFill && fillColor.a > 0) {
            drawNode->drawDot(ccp(0, 0), radius, ccc4f(
                fillColor.r / 255.f,
                fillColor.g / 255.f,
                fillColor.b / 255.f,
                fillColor.a / 255.f
            ));
        }

        // Внешняя обводка
        if (outlineColor.a > 0) {
            ccColor4F borderColor = {
                outlineColor.r / 255.f,
                outlineColor.g / 255.f,
                outlineColor.b / 255.f,
                outlineColor.a / 255.f
            };

            constexpr int segments = 64;
            float halfWidth = borderWidth * 0.5f;
            for (int i = 0; i < segments; ++i) {
                float a1 = 2.0f * 3.14159265f * i / segments;
                float a2 = 2.0f * 3.14159265f * (i + 1) / segments;
                CCPoint p1 = ccp(radius * std::cos(a1), radius * std::sin(a1));
                CCPoint p2 = ccp(radius * std::cos(a2), radius * std::sin(a2));
                drawNode->drawSegment(p1, p2, halfWidth, borderColor);
            }
        }

        this->addChild(drawNode);
        return true;
    }
};

static std::unordered_map<int, Ref<TouchRingNode>> s_activeRings;

class $modify(ShowTouchesDispatcher, CCTouchDispatcher) {
    void touches(CCSet* touches, CCEvent* event, unsigned int index) {
        if (touches && Mod::get()->getSettingValue<bool>("enabled")) {
            auto scene = CCDirector::sharedDirector()->getRunningScene();
            bool follow = Mod::get()->getSettingValue<bool>("follow-finger");

            for (CCSetIterator it = touches->begin(); it != touches->end(); ++it) {
                if (auto touch = static_cast<CCTouch*>(*it)) {
                    int id = touch->getID();

                    if (index == 0) {
                        if (s_activeRings.count(id) && s_activeRings[id]) {
                            s_activeRings[id]->removeFromParentAndCleanup(true);
                        }
                        if (scene) {
                            auto ring = TouchRingNode::create(touch->getLocation());
                            scene->addChild(ring, 999999);
                            s_activeRings[id] = ring;
                        }
                    } else if (index == 1) {
                        if (follow && s_activeRings.count(id) && s_activeRings[id]) {
                            if (scene && s_activeRings[id]->getParent() != scene) {
                                s_activeRings[id]->removeFromParentAndCleanup(false);
                                scene->addChild(s_activeRings[id], 999999);
                            }
                            s_activeRings[id]->setPosition(touch->getLocation());
                        }
                    } else if (index == 2 || index == 3) {
                        if (s_activeRings.count(id)) {
                            if (s_activeRings[id]) {
                                s_activeRings[id]->removeFromParentAndCleanup(true);
                            }
                            s_activeRings.erase(id);
                        }
                    }
                }
            }
        }

        CCTouchDispatcher::touches(touches, event, index);
    }
};
