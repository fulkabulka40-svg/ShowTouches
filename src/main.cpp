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

        auto color = Mod::get()->getSettingValue<ccColor4B>("color");
        float scale = static_cast<float>(Mod::get()->getSettingValue<double>("scale"));
        float borderWidth = static_cast<float>(Mod::get()->getSettingValue<double>("outline-width"));
        int fillAlpha = static_cast<int>(Mod::get()->getSettingValue<int64_t>("fill-opacity"));

        // Базовый радиус 15.0 * scale (при scale = 0.7 получается компактное кольцо 10.5px)
        float radius = 15.0f * scale;

        auto drawNode = CCDrawNode::create();

        if (fillAlpha > 0) {
            drawNode->drawDot(ccp(0, 0), radius, ccc4f(
                color.r / 255.f,
                color.g / 255.f,
                color.b / 255.f,
                fillAlpha / 255.f
            ));
        }

        if (color.a > 0) {
            ccColor4F borderColor = {
                color.r / 255.f,
                color.g / 255.f,
                color.b / 255.f,
                color.a / 255.f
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
    void touchesBegan(CCSet* touches, CCEvent* event) {
        CCTouchDispatcher::touchesBegan(touches, event);

        if (!Mod::get()->getSettingValue<bool>("enabled")) return;

        auto director = CCDirector::sharedDirector();
        auto target = director->getNotificationNode();
        if (!target) target = director->getRunningScene();
        if (!target || !touches) return;

        for (CCSetIterator it = touches->begin(); it != touches->end(); ++it) {
            if (auto touch = static_cast<CCTouch*>(*it)) {
                int id = touch->getID();
                if (s_activeRings.count(id) && s_activeRings[id]) {
                    s_activeRings[id]->removeFromParentAndCleanup(true);
                }

                auto ring = TouchRingNode::create(touch->getLocation());
                target->addChild(ring);
                s_activeRings[id] = ring;
            }
        }
    }

    void touchesMoved(CCSet* touches, CCEvent* event) {
        CCTouchDispatcher::touchesMoved(touches, event);

        if (!touches || !Mod::get()->getSettingValue<bool>("follow-finger")) return;

        for (CCSetIterator it = touches->begin(); it != touches->end(); ++it) {
            if (auto touch = static_cast<CCTouch*>(*it)) {
                int id = touch->getID();
                if (s_activeRings.count(id) && s_activeRings[id]) {
                    s_activeRings[id]->setPosition(touch->getLocation());
                }
            }
        }
    }

    void touchesEnded(CCSet* touches, CCEvent* event) {
        CCTouchDispatcher::touchesEnded(touches, event);

        if (!touches) return;
        for (CCSetIterator it = touches->begin(); it != touches->end(); ++it) {
            if (auto touch = static_cast<CCTouch*>(*it)) {
                int id = touch->getID();
                if (s_activeRings.count(id)) {
                    if (s_activeRings[id]) {
                        s_activeRings[id]->removeFromParentAndCleanup(true);
                    }
                    s_activeRings.erase(id);
                }
            }
        }
    }

    void touchesCancelled(CCSet* touches, CCEvent* event) {
        CCTouchDispatcher::touchesCancelled(touches, event);
        this->touchesEnded(touches, event);
    }
};
