#include "physics/CharacterController.hpp"

namespace orange::physics {

CharacterController::CharacterController(IPhysicsWorld* world, int bodyId)
    : world_(world), bodyId_(bodyId) {
}

void CharacterController::move(float direction) {
    world_->getBody(bodyId_).velocity.x = direction * moveSpeed_;
}

void CharacterController::jump() {
    Body& body = world_->getBody(bodyId_);
    if (!body.grounded) return;
    body.velocity.y = -jumpSpeed_;
    body.grounded = false;
}

}
