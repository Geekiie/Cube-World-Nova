#pragma once
#include <algorithm>
#include <cmath>

namespace cube {
// The body uses Alpha's original head, wing and foot meshes. The world updates this
// pose once per simulation step so the shadow and color draws use the same wingbeat.
// Phases: a walking crow keeps the native alternating steps with folded wings; a
// launch crouches and drives a few fast, deep downstrokes; sustained flight beats
// with the feet tucked and periodically sails on open wings; turns bank, a sudden
// loss of speed flares the wings forward; the descent reaches the feet down for the
// perch and the wings fold once the toes carry the weight.
struct CrowFlightPose {
    float airborne = 0.f;
    float tuck = 0.f;
    float reach = 0.f;
    float bank = 0.f;
    float pitch = 0.f;
    float push = 0.f;
    float brake = 0.f;
    float crouch = 0.f;
    float wingOpening = -9.f;
    float wingSweep = 112.f;
    float phase = 0.f;
    float rhythm = 0.f;
    float previousYaw = 0.f;
    float previousSpeed = 0.f;
    float floorDistance = 0.f;
    int untilFloorSample = 0;
    bool initialized = false;

    void update(unsigned identity, bool flying, float forwardSpeed, float climb,
                float yaw, int elapsed) {
        if (elapsed <= 0) return;
        constexpr float turn = 6.2831853f;
        const float dt = (std::min)(elapsed, 160) * .001f;
        if (!initialized) {
            phase = float(identity % 97) * (turn / 97.f);
            rhythm = float(identity % 53) * (turn / 53.f);
            previousYaw = yaw;
            previousSpeed = forwardSpeed;
            // A crow streamed in mid-flight starts in flight, not with a walking frame.
            airborne = flying ? 1.f : 0.f;
            tuck = airborne;
            initialized = true;
        }
        const float blend = 1.f - std::exp(-dt * 10.f);
        const float airTarget = flying ? 1.f : 0.f;
        // Leaving the ground: one short crouch, then a burst of hard strokes.
        if (flying && airborne < .5f && climb > .2f) push = 1.f;
        push = (std::max)(0.f, push - dt * 1.6f);
        crouch += ((flying && airborne < .35f ? 1.f : 0.f) - crouch) * (1.f - std::exp(-dt * 18.f));
        airborne += (airTarget - airborne) * blend;
        const float landing = flying && climb < -.25f ?
            std::clamp(1.f - floorDistance / 3.6f, 0.f, 1.f) : 0.f;
        // A crow losing speed in the air throws its wings forward to brake.
        const float slowing = (previousSpeed - forwardSpeed) / dt;
        previousSpeed = forwardSpeed;
        const float brakeTarget = flying ? std::clamp((slowing - 1.2f) / 5.f, 0.f, 1.f) : 0.f;
        brake += ((std::max)(brakeTarget, landing * .6f) - brake) * (1.f - std::exp(-dt * 7.f));
        reach += ((std::max)(landing, brake * .45f) - reach) * blend;
        tuck += (airTarget * (1.f - reach) - tuck) * blend;
        const float yawRate = std::remainder(yaw - previousYaw, 360.f) / dt;
        previousYaw = yaw;
        const float targetBank = std::clamp(-.18f * yawRate, -28.f, 28.f) * airborne;
        bank += (targetBank - bank) * (1.f - std::exp(-dt * 5.f));
        pitch = airborne * std::clamp(climb * 3.8f - forwardSpeed * 1.4f, -16.f, 15.f) + reach * 19.f +
                brake * 12.f + push * 7.f * airborne;

        // Individual cadence: each bird of a flock beats at its own rate and
        // sails on its own rhythm, so three crows never flap in unison.
        const float own = 1.f + (float(identity % 11) - 5.f) * .028f;
        const float effort = std::clamp((climb + .35f) * .38f, 0.f, 1.f);
        phase = std::fmod(phase + dt * turn * own * (2.75f + float(identity % 7) * .07f + effort * .95f +
                                                     push * 1.1f + brake * .6f), turn);
        rhythm = std::fmod(rhythm + dt * turn * (.44f + float(identity % 5) * .045f), turn);
        const float gliding = std::clamp((std::sin(rhythm) - .06f) * 2.8f, 0.f, 1.f)
                            * (1.f - effort) * (1.f - reach) * (1.f - push) * (1.f - brake)
                            * std::clamp(forwardSpeed * .5f, 0.f, 1.f);
        // The downstroke is quicker than the recovery.
        const float stroke = std::sin(phase + .22f * std::sin(phase));
        const float depth = 56.f * (1.f - gliding) * (1.f + .25f * push) * (1.f - .3f * brake);
        const float open = -87.f + stroke * depth + 12.f * reach - 10.f * brake;
        wingOpening = -9.f + airborne * (open + 9.f);
        wingSweep = 112.f + airborne * (11.f + 10.f * gliding + 9.f * reach + 16.f * brake - 112.f);
    }
};
}
