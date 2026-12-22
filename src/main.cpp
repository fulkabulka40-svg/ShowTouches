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
        float scale = Mod::get()->getSettingValue<float>("scale");
        float borderWidth = Mod::get()->getSettingValue<float>("outline-width");
        int fillAlpha = Mod::get()->getSettingValue<int>("fill-opacity");

        if (scale <= 0.01f || scale > 10.0f) scale = 1.0f;
        if (borderWidth <= 0.01f || borderWidth > 20.0f) borderWidth = 2.0f;

        // Базовый радиус 10.0f * scale (при дефолтном scale = 1.0 даёт компактное кольцо 10px)
        float radius = 10.0f * scale;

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
    void touches(CCSet* touches, CCEvent* event, unsigned int index) {
        // Сначала запоминаем тачи ДО того, как игра/меню их обработают и очистят
        if (touches && Mod::get()->getSettingValue<bool>("enabled")) {
            auto scene = CCDirector::sharedDirector()->getRunningScene();
            bool follow = Mod::get()->getSettingValue<bool>("follow-finger");

            for (CCSetIterator it = touches->begin(); it != touches->end(); ++it) {
                if (auto touch = static_cast<CCTouch*>(*it)) {
                    int id = touch->getID();

                    if (index == 0) { // CCTOUCHBEGAN (нажатие в любом месте: меню, уровень, редактор)
                        if (s_activeRings.count(id) && s_activeRings[id]) {
                            s_activeRings[id]->removeFromParentAndCleanup(true);
                        }
                        if (scene) {
                            auto ring = TouchRingNode::create(touch->getLocation());
                            scene->addChild(ring, 999999);
                            s_activeRings[id] = ring;
                        }
                    } else if (index == 1) { // CCTOUCHMOVED (ведение пальцем)
                        if (follow && s_activeRings.count(id) && s_activeRings[id]) {
                            if (scene && s_activeRings[id]->getParent() != scene) {
                                s_activeRings[id]->removeFromParentAndCleanup(false);
                                scene->addChild(s_activeRings[id], 999999);
                            }
                            s_activeRings[id]->setPosition(touch->getLocation());
                        }
                    } else if (index == 2 || index == 3) { // CCTOUCHENDED / CCTOUCHCANCELLED (отрыв пальца)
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
