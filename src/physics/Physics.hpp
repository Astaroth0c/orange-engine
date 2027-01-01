#pragma once

#include "core/Vec2.hpp"

namespace orange::physics {

enum class BodyType {
    Dynamic,
    Kinematic,
    Static,
};

enum class ShapeType {
    AABB,
    Circle,
};

struct Collider {
    ShapeType shape = ShapeType::AABB;
    float halfW = 16.0f;
    float halfH = 16.0f;
    float radius = 16.0f;
};

struct Body {
    orange::Vec2 position;
    orange::Vec2 velocity;
    BodyType type = BodyType::Dynamic;
    Collider collider;
    float mass = 1.0f;
    float restitution = 0.0f;
    float friction = 0.2f;
    bool grounded = false;
};

class IPhysicsWorld {
public:
    virtual ~IPhysicsWorld() = default;

    virtual int addBody(const Body& body) = 0;
    virtual void removeBody(int id) = 0;
    virtual Body& getBody(int id) = 0;
    virtual void setGravity(const orange::Vec2& gravity) = 0;
    virtual void step(float dt) = 0;
};

IPhysicsWorld* createPhysicsWorld();

}
