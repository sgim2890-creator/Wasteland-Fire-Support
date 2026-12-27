#pragma once
#include <algorithm>
#include <cmath>
namespace pd04 {
struct Vec {
  float x{}, y{}, z{};
  Vec operator+(Vec b) const { return {x + b.x, y + b.y, z + b.z}; }
  Vec operator-(Vec b) const { return {x - b.x, y - b.y, z - b.z}; }
  Vec operator*(float s) const { return {x * s, y * s, z * s}; }
  float dot(Vec b) const { return x * b.x + y * b.y + z * b.z; }
  float length() const { return sqrtf(dot(*this)); }
  Vec unit() const { return *this * (1.f / std::max(.00001f, length())); }
  Vec cross(Vec b) const {
    return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x};
  }
};
// Store a basis as the world directions of the local axes. WPDAO uses +Y forward and +Z up.
struct Basis {
  Vec x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1};
  Vec apply(Vec v) const { return x * v.x + y * v.y + z * v.z; }
  Vec inverse(Vec v) const { return {x.dot(v), y.dot(v), z.dot(v)}; }
  Basis apply(Basis b) const { return {apply(b.x), apply(b.y), apply(b.z)}; }
  Basis inverse(Basis b) const {
    return {inverse(b.x), inverse(b.y), inverse(b.z)};
  }
  bool ok() const {
    return fabsf(x.length() - 1) < .02f && fabsf(y.length() - 1) < .02f &&
           fabsf(z.length() - 1) < .02f && x.cross(y).dot(z) > .98f;
  }
};
struct Transform {
  Basis axes{};
  Vec p{};
  float scale = 1;
  Vec point(Vec v) const { return p + axes.apply(v) * scale; }
  Transform relative(const Transform &parent) const {
    return {parent.axes.inverse(axes),
            parent.axes.inverse(p - parent.p) * (1 / parent.scale),
            scale / parent.scale};
  }
  Transform child(const Transform &local) const {
    return {axes.apply(local.axes), point(local.p), scale * local.scale};
  }
  bool ok() const {
    return axes.ok() && scale > .001f && scale < 100 && p.length() < 1e7f;
  }
};
inline Basis rotate(float pitch, float yaw, float roll) {
  constexpr float padRad = .01745329252f;
  float a = pitch * padRad, b = yaw * padRad, c = roll * padRad;
  Basis rx{{1, 0, 0}, {0, cosf(a), sinf(a)}, {0, -sinf(a), cosf(a)}};
  Basis ry{{cosf(b), 0, -sinf(b)}, {0, 1, 0}, {sinf(b), 0, cosf(b)}};
  Basis rz{{cosf(c), sinf(c), 0}, {-sinf(c), cosf(c), 0}, {0, 0, 1}};
  return rz.apply(ry.apply(rx));
}
}
