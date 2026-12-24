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

        if (scale <= 0.01f || scale > 10.0f) scale = 1.15f;
        if (borderWidth <= 0.01f || borderWidth > 20.0f) borderWidth = 1.5f;

        float radius = 10.0f * scale;
        constexpr int segments = 64;

        std::vector<CCPoint> vertices(segments);
        for (int i = 0; i < segments; ++i) {
            float angle = 2.0f * 3.14159265f * i / segments;
            vertices[i] = ccp(radius * std::cos(angle), radius * std::sin(angle));
        }

        auto drawNode = CCDrawNode::create();

        if (enableFill && fillColor.a > 0) {
            ccColor4F fillCol = {
                fillColor.r / 255.f,
                fillColor.g / 255.f,
                fillColor.b / 255.f,
                fillColor.a / 255.f
            };
            drawNode->drawPolygon(vertices.data(), segments, fillCol, 0.f, ccc4f(0, 0, 0, 0));
        }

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
        if (!Mod::get()->getSettingValue<bool>("enabled")) {
            if (!s_activeRings.empty()) {
                for (auto& [id, ring] : s_activeRings) {
                    if (ring) ring->removeFromParentAndCleanup(true);
                }
                s_activeRings.clear();
            }
            CCTouchDispatcher::touches(touches, event, index);
            return;
        }

        if (touches) {
            auto scene = CCDirector::sharedDirector()->getRunningScene();

            for (CCSetIterator it = touches->begin(); it != touches->end(); ++it) {
                auto touch = static_cast<CCTouch*>(*it);
                if (!touch) continue;

                int id = touch->getID();
                CCPoint pos = touch->getLocation();

                if (index == 0) { // Touch Began
                    if (s_activeRings.count(id) && s_activeRings[id]) {
                        s_activeRings[id]->removeFromParentAndCleanup(true);
                    }
                    if (scene) {
                        auto ring = TouchRingNode::create(pos);
                        scene->addChild(ring, 999999);
                        s_activeRings[id] = ring;
                    }
                } else if (index == 1) { // Touch Moved — всегда следует за пальцем
                    auto ringIt = s_activeRings.find(id);
                    if (ringIt != s_activeRings.end() && ringIt->second) {
                        if (scene && ringIt->second->getParent() != scene) {
                            ringIt->second->removeFromParentAndCleanup(false);
                            scene->addChild(ringIt->second, 999999);
                        }
                        ringIt->second->setPosition(pos);
                    } else if (scene) {
                        auto ring = TouchRingNode::create(pos);
                        scene->addChild(ring, 999999);
                        s_activeRings[id] = ring;
                    }
                } else if (index == 2 || index == 3) { // Touch Ended / Cancelled
                    auto ringIt = s_activeRings.find(id);
                    if (ringIt != s_activeRings.end()) {
                        if (ringIt->second) {
                            ringIt->second->removeFromParentAndCleanup(true);
                        }
                        s_activeRings.erase(ringIt);
                    }
                }
            }
        }

        CCTouchDispatcher::touches(touches, event, index);
    }
};
