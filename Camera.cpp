#include "Camera.hpp"
#include <cmath>

namespace gps {

    Camera::Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp) {
        this->cameraPosition = cameraPosition;
        this->worldUp = glm::normalize(cameraUp);
        this->cameraUpDirection = this->worldUp; // initial camera up


        // Treat cameraTarget as a "look-at point" and build a front direction from it.
        // In your main you pass (0,0,-10), so this becomes a valid direction from position.
        this->cameraFrontDirection = glm::normalize(cameraTarget - cameraPosition);

        // Initialize yaw/pitch from the front vector (optional but makes rotate consistent)
        this->yaw = glm::degrees(std::atan2(cameraFrontDirection.z, cameraFrontDirection.x));
        this->pitch = glm::degrees(std::asin(cameraFrontDirection.y));

        updateCameraVectors();
    }

    void Camera::updateCameraVectors() {
        cameraRightDirection = glm::normalize(glm::cross(cameraFrontDirection, worldUp));
        cameraUpDirection = glm::normalize(glm::cross(cameraRightDirection, cameraFrontDirection));
    }


    glm::mat4 Camera::getViewMatrix() {
        return glm::lookAt(cameraPosition, cameraPosition + cameraFrontDirection, cameraUpDirection);
    }

    void Camera::move(MOVE_DIRECTION direction, float speed) {
        if (direction == MOVE_FORWARD) {
            cameraPosition += cameraFrontDirection * speed;
        }
        if (direction == MOVE_BACKWARD) {
            cameraPosition -= cameraFrontDirection * speed;
        }
        if (direction == MOVE_RIGHT) {
            cameraPosition += cameraRightDirection * speed;
        }
        if (direction == MOVE_LEFT) {
            cameraPosition -= cameraRightDirection * speed;
        }
    }

    void Camera::rotate(float pitchDelta, float yawDelta) {
        // Apply deltas
        pitch += pitchDelta;
        yaw += yawDelta;

        // Clamp pitch so camera doesn't flip
        if (pitch > 89.0f) pitch = 89.0f;
        if (pitch < -89.0f) pitch = -89.0f;

        // Build a new front vector from yaw/pitch (degrees -> radians)
        float yawRad = glm::radians(yaw);
        float pitchRad = glm::radians(pitch);

        glm::vec3 front;
        front.x = std::cos(pitchRad) * std::cos(yawRad);
        front.y = std::sin(pitchRad);
        front.z = std::cos(pitchRad) * std::sin(yawRad);

        cameraFrontDirection = glm::normalize(front);
        updateCameraVectors();
    }
}
