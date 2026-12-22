#include <Geode/Geode.hpp>
#include <Geode/modify/CCTouchDispatcher.hpp>
#include <cmath>
#include <unordered_map>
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

        auto outlineColor = Mod::get()->getSettingValue<ccColor4B>("color");
        bool enableFill = Mod::get()->getSettingValue<bool>("enable-fill");
        auto fillColor = Mod::get()->getSettingValue<ccColor4B>("fill-color");
        float scale = Mod::get()->getSettingValue<float>("scale");
        float borderWidth = Mod::get()->getSettingValue<float>("outline-width");

        if (scale <= 0.01f || scale > 10.0f) scale = 1.0f;
        if (borderWidth <= 0.01f || borderWidth > 20.0f) borderWidth = 2.0f;

        float radius = 10.0f * scale;
        constexpr int segments = 64;

        std::vector<CCPoint> vertices(segments);
        for (int i = 0; i < segments; ++i) {
            float angle = 2.0f * 3.14159265f * i / segments;
            vertices[i] = ccp(radius * std::cos(angle), radius * std::sin(angle));
        }

        auto drawNode = CCDrawNode::create();

        // Круглая заливка через 64-угольник (вместо квадратного drawDot)
        if (enableFill && fillColor.a > 0) {
            ccColor4F fillCol = {
                fillColor.r / 255.f,
                fillColor.g / 255.f,
                fillColor.b / 255.f,
                fillColor.a / 255.f
            };
            drawNode->drawPolygon(vertices.data(), segments, fillCol, 0.f, ccc4f(0, 0, 0, 0));
        }

        // Внешняя круглая обводка
        if (outlineColor.a > 0) {
            ccColor4F borderColor = {
                outlineColor.r / 255.f,
                outlineColor.g / 255.f,
                outlineColor.b / 255.f,
                outlineColor.a / 255.f
            };

            float halfWidth = borderWidth * 0.5f;
            for (int i = 0; i < segments; ++i) {
                const CCPoint& p1 = vertices[i];
                const CCPoint& p2 = vertices[(i + 1) % segments];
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
