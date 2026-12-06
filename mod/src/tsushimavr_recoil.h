#pragma once
/*
MIT License

Copyright (c) 2026 endynamoo

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
// Ported from endynamoo/tsushimavr 9ddd89e7c23edc17d029be7d778239dab74da671.
// Recoil.h supplies the spring; NativeWeight.h supplies its two vector operations.
#include <cmath>
#include <cstring>
namespace tsushimavr_recoil {
namespace nativeweight {
inline float Dot(const float a[3], const float b[3]) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

inline void Cross(const float a[3], const float b[3], float out[3]) {
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}
}
inline constexpr float kSpring = 16.0f;      // rad/s: how fast it comes back
inline constexpr float kDamping = 0.8f;      // it passes the middle by 1.5%
inline constexpr float kPeak = 0.4240f;      // how far a push of 1 rad/s gets, times kSpring
inline constexpr float kMost = 0.4363323f;   // rad (25 degrees), also for several pushes
inline constexpr float kStep = 0.001f;       // s, so that the frame rate does not matter
inline constexpr float kBothHands = 0.6f;    // of the push

class Recoil {
public:
    // `way` is where the blade points, and `move` is how the enemy's moves, both in the
    // world. Pushes it that way by `angle` at the most. False if it cannot be pushed so.
    bool Push(const float way[3], const float move[3], float angle) {
        float axis[3];
        nativeweight::Cross(way, move, axis);
        const float size = std::sqrt(nativeweight::Dot(axis, axis));
        const float all =
            std::sqrt(nativeweight::Dot(way, way) * nativeweight::Dot(move, move));
        // Along the blade there is no way for it to turn.
        if (!(angle > 0.0f && angle <= kMost) || !std::isfinite(size + all) ||
            !(size > 0.05f * all) || !(size > 1.0e-6f)) {
            return false;
        }
        for (int k = 0; k < 3; ++k) {
            spin_[k] += axis[k] / size * angle * kSpring / kPeak;
        }
        return true;
    }

    // How it is turned now (an axis times an angle, in the world). False if it is not.
    bool Update(float dt, float out[3]) {
        out[0] = out[1] = out[2] = 0.0f;
        if (!(dt >= 0.0f && dt <= 0.1f)) {
            *this = Recoil();  // a gap: a menu or a load
            return false;
        }
        const int steps = static_cast<int>(std::ceil(dt / kStep));
        const float h = steps > 0 ? dt / static_cast<float>(steps) : 0.0f;
        for (int n = 0; n < steps; ++n) {
            for (int k = 0; k < 3; ++k) {
                spin_[k] +=
                    (-kSpring * kSpring * turn_[k] - 2.0f * kDamping * kSpring * spin_[k]) * h;
                turn_[k] += spin_[k] * h;
            }
            const float angle = std::sqrt(nativeweight::Dot(turn_, turn_));
            if (angle > kMost) {
                float outward = 0.0f;
                for (int k = 0; k < 3; ++k) {
                    turn_[k] *= kMost / angle;
                    outward += spin_[k] * turn_[k] / kMost;
                }
                for (int k = 0; k < 3 && outward > 0.0f; ++k) {
                    spin_[k] -= outward * turn_[k] / kMost;
                }
            }
        }
        if (nativeweight::Dot(turn_, turn_) < 1.0e-7f &&
            nativeweight::Dot(spin_, spin_) < 1.0e-4f) {
            *this = Recoil();
            return false;
        }
        std::memcpy(out, turn_, sizeof(turn_));
        return true;
    }

private:
    float turn_[3] = {};
    float spin_[3] = {};  // rad/s
};

}
