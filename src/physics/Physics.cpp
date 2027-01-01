#include "physics/Physics.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace orange::physics {

namespace {

float invMassOf(const Body& body) {
    return body.type == BodyType::Dynamic ? 1.0f / body.mass : 0.0f;
}

float dot(const orange::Vec2& a, const orange::Vec2& b) {
    return a.x * b.x + a.y * b.y;
}

bool collideAABB(const Body& a, const Body& b, orange::Vec2& normal, float& penetration) {
    const float dx = b.position.x - a.position.x;
    const float dy = b.position.y - a.position.y;
    const float overlapX = a.collider.halfW + b.collider.halfW - std::abs(dx);
    const float overlapY = a.collider.halfH + b.collider.halfH - std::abs(dy);
    if (overlapX <= 0.0f || overlapY <= 0.0f) return false;
    if (overlapX < overlapY) {
        penetration = overlapX;
        normal = orange::Vec2{dx < 0.0f ? -1.0f : 1.0f, 0.0f};
    } else {
        penetration = overlapY;
        normal = orange::Vec2{0.0f, dy < 0.0f ? -1.0f : 1.0f};
    }
    return true;
}

bool collideCircleCircle(const Body& a, const Body& b, orange::Vec2& normal, float& penetration) {
    const float dx = b.position.x - a.position.x;
    const float dy = b.position.y - a.position.y;
    const float dist = std::sqrt(dx * dx + dy * dy);
    const float radius = a.collider.radius + b.collider.radius;
    if (dist >= radius) return false;
    penetration = radius - dist;
    if (dist < 1e-6f) {
        normal = orange::Vec2{0.0f, -1.0f};
    } else {
        normal = orange::Vec2{dx / dist, dy / dist};
    }
    return true;
}

bool collideAABBCircle(const Body& box, const Body& circle, orange::Vec2& normal, float& penetration) {
    const float closestX = std::max(box.position.x - box.collider.halfW,
                                    std::min(circle.position.x, box.position.x + box.collider.halfW));
    const float closestY = std::max(box.position.y - box.collider.halfH,
                                    std::min(circle.position.y, box.position.y + box.collider.halfH));
    const float dx = circle.position.x - closestX;
    const float dy = circle.position.y - closestY;
    const float dist = std::sqrt(dx * dx + dy * dy);
    if (dist < 1e-6f) {
        const float centerDx = circle.position.x - box.position.x;
        const float centerDy = circle.position.y - box.position.y;
        const float overlapX = box.collider.halfW + circle.collider.radius - std::abs(centerDx);
        const float overlapY = box.collider.halfH + circle.collider.radius - std::abs(centerDy);
        if (overlapX < overlapY) {
            penetration = overlapX;
            normal = orange::Vec2{centerDx < 0.0f ? -1.0f : 1.0f, 0.0f};
        } else {
            penetration = overlapY;
            normal = orange::Vec2{0.0f, centerDy < 0.0f ? -1.0f : 1.0f};
        }
        return true;
    }
    if (dist >= circle.collider.radius) return false;
    penetration = circle.collider.radius - dist;
    normal = orange::Vec2{dx / dist, dy / dist};
    return true;
}

bool collide(const Body& a, const Body& b, orange::Vec2& normal, float& penetration) {
    if (a.collider.shape == ShapeType::AABB && b.collider.shape == ShapeType::AABB) {
        return collideAABB(a, b, normal, penetration);
    }
    if (a.collider.shape == ShapeType::Circle && b.collider.shape == ShapeType::Circle) {
        return collideCircleCircle(a, b, normal, penetration);
    }
    if (a.collider.shape == ShapeType::AABB && b.collider.shape == ShapeType::Circle) {
        return collideAABBCircle(a, b, normal, penetration);
    }
    if (!collideAABBCircle(b, a, normal, penetration)) return false;
    normal.x = -normal.x;
    normal.y = -normal.y;
    return true;
}

class PhysicsWorld final : public IPhysicsWorld {
public:
    int addBody(const Body& body) override {
        bodies_.push_back(body);
        return (int)bodies_.size() - 1;
    }

    void removeBody(int id) override {
        if (id >= 0 && id < (int)bodies_.size()) bodies_.erase(bodies_.begin() + id);
    }

    Body& getBody(int id) override { return bodies_[id]; }

    void setGravity(const orange::Vec2& gravity) override { gravity_ = gravity; }

    void step(float dt) override {
        for (Body& body : bodies_) {
            if (body.type != BodyType::Dynamic) continue;
            body.grounded = false;
            body.velocity.x += gravity_.x * dt;
            body.velocity.y += gravity_.y * dt;
            body.position.x += body.velocity.x * dt;
            body.position.y += body.velocity.y * dt;
        }
        for (int iteration = 0; iteration < 2; ++iteration) {
            for (size_t i = 0; i < bodies_.size(); ++i) {
                for (size_t j = i + 1; j < bodies_.size(); ++j) {
                    if (invMassOf(bodies_[i]) + invMassOf(bodies_[j]) <= 0.0f) continue;
                    orange::Vec2 normal;
                    float penetration = 0.0f;
                    if (!collide(bodies_[i], bodies_[j], normal, penetration)) continue;
                    resolve((int)i, (int)j, normal, penetration);
                }
            }
        }
    }

private:
    void resolve(int i, int j, const orange::Vec2& normal, float penetration) {
        Body& a = bodies_[i];
        Body& b = bodies_[j];
        const float invA = invMassOf(a);
        const float invB = invMassOf(b);
        const float invSum = invA + invB;
        if (invSum <= 0.0f) return;

        const float correction = std::max(penetration - 0.01f, 0.0f) / invSum * 0.8f;
        a.position.x -= normal.x * correction * invA;
        a.position.y -= normal.y * correction * invA;
        b.position.x += normal.x * correction * invB;
        b.position.y += normal.y * correction * invB;

        if (normal.y < -0.5f && b.type == BodyType::Dynamic) b.grounded = true;
        if (normal.y > 0.5f && a.type == BodyType::Dynamic) a.grounded = true;

        const orange::Vec2 relative{b.velocity.x - a.velocity.x, b.velocity.y - a.velocity.y};
        const float velAlongNormal = dot(relative, normal);
        if (velAlongNormal > 0.0f) return;

        const float restitution = std::min(a.restitution, b.restitution);
        const float impulseSize = -(1.0f + restitution) * velAlongNormal / invSum;
        a.velocity.x -= normal.x * impulseSize * invA;
        a.velocity.y -= normal.y * impulseSize * invA;
        b.velocity.x += normal.x * impulseSize * invB;
        b.velocity.y += normal.y * impulseSize * invB;

        orange::Vec2 tangent{relative.x - normal.x * velAlongNormal,
                             relative.y - normal.y * velAlongNormal};
        const float tangentLength = std::sqrt(dot(tangent, tangent));
        if (tangentLength > 1e-6f) {
            tangent.x /= tangentLength;
            tangent.y /= tangentLength;
            const float friction = (a.friction + b.friction) / 2.0f;
            const float maxFriction = impulseSize * friction;
            const float tangentImpulse = std::max(-maxFriction,
                                                  std::min(maxFriction, -dot(relative, tangent) / invSum));
            a.velocity.x -= tangent.x * tangentImpulse * invA;
            a.velocity.y -= tangent.y * tangentImpulse * invA;
            b.velocity.x += tangent.x * tangentImpulse * invB;
            b.velocity.y += tangent.y * tangentImpulse * invB;
        }
    }

    std::vector<Body> bodies_;
    orange::Vec2 gravity_{0.0f, 980.0f};
};

}

IPhysicsWorld* createPhysicsWorld() {
    return new PhysicsWorld();
}

}
