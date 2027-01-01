#pragma once

#include "physics/Physics.hpp"

namespace orange::physics {

class CharacterController {
public:
    CharacterController(IPhysicsWorld* world, int bodyId);

    void move(float direction);
    void jump();

private:
    IPhysicsWorld* world_;
    int bodyId_;
    float moveSpeed_ = 220.0f;
    float jumpSpeed_ = 420.0f;
};

}
