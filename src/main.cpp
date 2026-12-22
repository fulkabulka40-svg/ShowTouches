#include <Geode/Geode.hpp>
#include <Geode/modify/CCEGLViewProtocol.hpp>
#include <cmath>
#include <vector>

using namespace geode::prelude;

class TouchRingNode : public CCNode {
protected:
    float m_duration;
    float m_elapsed = 0.f;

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
        m_duration = static_cast<float>(Mod::get()->getSettingValue<double>("duration"));

        auto drawNode = CCDrawNode::create();

        // Заливка (если fill-opacity > 0)
        if (fillAlpha > 0) {
            drawNode->drawDot(ccp(0, 0), radius, ccc4f(
                color.r / 255.f,
                color.g / 255.f,
                color.b / 255.f,
                fillAlpha / 255.f
            ));
        }

        // Обводка через drawSegment (работает на OpenGL ES 2.0 на Android с любой толщиной)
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
        this->scheduleUpdate();
        return true;
    }

    void update(float dt) override {
        m_elapsed += dt;
        if (m_elapsed >= m_duration) {
            this->removeFromParentAndCleanup(true);
        }
    }
};

void spawnTouchRings(int num, float xs[], float ys[]) {
    if (!Mod::get()->getSettingValue<bool>("enabled")) return;

    auto director = CCDirector::sharedDirector();
    auto target = director->getNotificationNode();
    if (!target) {
        target = director->getRunningScene();
    }
    if (!target) return;

    for (int i = 0; i < num; ++i) {
        CCPoint pos = director->convertToGL(ccp(xs[i], ys[i]));
        auto ring = TouchRingNode::create(pos);
        target->addChild(ring);
    }
}

class $modify(ShowTouchesEGLView, CCEGLViewProtocol) {
#ifdef GEODE_IS_ANDROID
    void handleTouchesBegin(int num, int ids[], float xs[], float ys[], double timestamp) {
        CCEGLViewProtocol::handleTouchesBegin(num, ids, xs, ys, timestamp);
        spawnTouchRings(num, xs, ys);
    }
#else
    void handleTouchesBegin(int num, int ids[], float xs[], float ys[]) {
        CCEGLViewProtocol::handleTouchesBegin(num, ids, xs, ys);
        spawnTouchRings(num, xs, ys);
    }
#endif
};
