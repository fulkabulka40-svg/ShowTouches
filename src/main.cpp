#include <Geode/Geode.hpp>
#include <Geode/modify/CCTouchDispatcher.hpp>
#include <cmath>
#include <vector>

using namespace geode::prelude;

class TouchRingNode : public CCNode {
protected:
    ccColor4B m_color;
    float m_radius;
    float m_borderWidth;
    int m_fillAlpha;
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

        m_color = Mod::get()->getSettingValue<ccColor4B>("color");
        m_radius = static_cast<float>(Mod::get()->getSettingValue<double>("scale"));
        m_borderWidth = static_cast<float>(Mod::get()->getSettingValue<double>("outline-width"));
        m_fillAlpha = static_cast<int>(Mod::get()->getSettingValue<int64_t>("fill-opacity"));
        m_duration = static_cast<float>(Mod::get()->getSettingValue<double>("duration"));

        this->scheduleUpdate();
        return true;
    }

    void update(float dt) override {
        m_elapsed += dt;
        if (m_elapsed >= m_duration) {
            this->removeFromParentAndCleanup(true);
        }
    }

    void draw() override {
        CCNode::draw();

        float progress = std::min(m_elapsed / m_duration, 1.0f);
        float alphaMult = 1.0f - progress;

        constexpr int segments = 64;
        std::vector<CCPoint> vertices(segments);
        for (int i = 0; i < segments; ++i) {
            float angle = 2.0f * 3.14159265f * i / segments;
            vertices[i] = ccp(m_radius * std::cos(angle), m_radius * std::sin(angle));
        }

        if (m_fillAlpha > 0) {
            GLubyte currentFillAlpha = static_cast<GLubyte>(m_fillAlpha * alphaMult);
            ccDrawSolidPoly(vertices.data(), segments, ccc4f(
                m_color.r / 255.f,
                m_color.g / 255.f,
                m_color.b / 255.f,
                currentFillAlpha / 255.f
            ));
        }

        GLubyte currentBorderAlpha = static_cast<GLubyte>(m_color.a * alphaMult);
        if (currentBorderAlpha > 0) {
            glLineWidth(m_borderWidth);
            ccDrawColor4B(m_color.r, m_color.g, m_color.b, currentBorderAlpha);
            ccDrawPoly(vertices.data(), segments, true);
            glLineWidth(1.0f);
        }
    }
};

class $modify(ShowTouchesDispatcher, CCTouchDispatcher) {
    void touches(CCSet* touches, CCEvent* event, unsigned int index) {
        CCTouchDispatcher::touches(touches, event, index);

        // 0 = CCTOUCHBEGAN
        if (index != 0) return;
        if (!Mod::get()->getSettingValue<bool>("enabled")) return;

        auto scene = CCDirector::sharedDirector()->getRunningScene();
        if (!scene || !touches) return;

        for (CCSetIterator it = touches->begin(); it != touches->end(); ++it) {
            if (auto touch = static_cast<CCTouch*>(*it)) {
                auto ring = TouchRingNode::create(touch->getLocation());
                scene->addChild(ring);
            }
        }
    }
};
