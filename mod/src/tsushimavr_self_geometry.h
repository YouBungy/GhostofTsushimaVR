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
// SelfTouch.h / Apart from endynamoo/tsushimavr 9ddd89e7c23edc17d029be7d778239dab74da671.
#include <cmath>
namespace tsushimavr_self_geometry {
struct Capsule {
    float a[3];
    float b[3];
    float radius;
};

inline float Dot(const float a[3], const float b[3]) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

inline float Length(const float v[3]) { return std::sqrt(Dot(v, v)); }

// From the capsule's surface to the ball's, and the way out of it.
inline float Apart(const float p[3], float radius, const Capsule& c, float way[3]) {
    float ab[3], ap[3];
    for (int k = 0; k < 3; ++k) {
        ab[k] = c.b[k] - c.a[k];
        ap[k] = p[k] - c.a[k];
    }
    const float size = Dot(ab, ab);
    const float t = size > 1.0e-6f ? std::fmax(0.0f, std::fmin(1.0f, Dot(ap, ab) / size)) : 0.0f;
    for (int k = 0; k < 3; ++k) {
        way[k] = ap[k] - ab[k] * t;
    }
    const float distance = Length(way);
    if (distance > 1.0e-4f) {
        for (int k = 0; k < 3; ++k) {
            way[k] /= distance;
        }
    } else {  // exactly on its line: any way that is across it
        const float other[3] = {std::fabs(ab[0]) < std::fabs(ab[2]) ? 1.0f : 0.0f, 0.0f,
                                std::fabs(ab[0]) < std::fabs(ab[2]) ? 0.0f : 1.0f};
        way[0] = ab[1] * other[2] - ab[2] * other[1];
        way[1] = ab[2] * other[0] - ab[0] * other[2];
        way[2] = ab[0] * other[1] - ab[1] * other[0];
        const float length = Length(way);
        for (int k = 0; k < 3; ++k) {
            way[k] = length > 1.0e-6f ? way[k] / length : (k == 2 ? 1.0f : 0.0f);
        }
    }
    return distance - radius - c.radius;
}

}
