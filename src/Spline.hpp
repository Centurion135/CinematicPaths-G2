// Pure math, no game API (port of spline.lua). Testable outside the game.
// ZenGin space: Y is up, left handed, units are cm. Camera basis: right, up, at.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace cp {

constexpr float DEG = 3.14159265f / 180.0f;

struct V3 { float x = 0, y = 0, z = 0; };
inline float lim(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
inline int lim(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
inline V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
inline V3 operator-(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
inline V3 operator*(V3 a, float s) { return { a.x * s, a.y * s, a.z * s }; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float len(V3 a) { return std::sqrt(dot(a, a)); }
inline V3 lerp(V3 a, V3 b, float t) { return a + (b - a) * t; }

struct Basis { V3 r{ 1, 0, 0 }, u{ 0, 1, 0 }, a{ 0, 0, 1 }; };
struct Quat { float x = 0, y = 0, z = 0, w = 1; };
struct Pose { V3 p; Quat q; float fov = 90; };

inline Basis basisFromEuler(float yaw, float pitch, float roll) {
    float sy = std::sin(yaw * DEG), cy = std::cos(yaw * DEG);
    float sp = std::sin(pitch * DEG), cpi = std::cos(pitch * DEG);
    float sr = std::sin(roll * DEG), cr = std::cos(roll * DEG);
    V3 a{ sy * cpi, sp, cy * cpi };
    V3 r0{ cy, 0, -sy };
    V3 u0{ -sy * sp, cpi, -cy * sp };
    return { r0 * cr + u0 * sr, u0 * cr - r0 * sr, a };
}

inline void eulerFromBasis(const Basis& b, float& yaw, float& pitch, float& roll) {
    pitch = std::asin(lim(b.a.y, -1.0f, 1.0f)) / DEG;
    yaw = std::atan2(b.a.x, b.a.z) / DEG;
    roll = std::atan2(b.r.y, b.u.y) / DEG;
}

inline float qdot(Quat a, Quat b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }
inline Quat qalign(Quat q, Quat ref) { return qdot(q, ref) < 0 ? Quat{ -q.x, -q.y, -q.z, -q.w } : q; }
inline Quat qnorm(Quat q) {
    float l = std::sqrt(qdot(q, q));
    if (l < 1e-9f) return {};
    return { q.x / l, q.y / l, q.z / l, q.w / l };
}

inline Quat quatFromBasis(const Basis& b) {
    float m00 = b.r.x, m01 = b.u.x, m02 = b.a.x;
    float m10 = b.r.y, m11 = b.u.y, m12 = b.a.y;
    float m20 = b.r.z, m21 = b.u.z, m22 = b.a.z;
    Quat q;
    float tr = m00 + m11 + m22;
    if (tr > 0) {
        float s = std::sqrt(tr + 1) * 2;
        q = { (m21 - m12) / s, (m02 - m20) / s, (m10 - m01) / s, s / 4 };
    } else if (m00 > m11 && m00 > m22) {
        float s = std::sqrt(1 + m00 - m11 - m22) * 2;
        q = { s / 4, (m01 + m10) / s, (m02 + m20) / s, (m21 - m12) / s };
    } else if (m11 > m22) {
        float s = std::sqrt(1 + m11 - m00 - m22) * 2;
        q = { (m01 + m10) / s, s / 4, (m12 + m21) / s, (m02 - m20) / s };
    } else {
        float s = std::sqrt(1 + m22 - m00 - m11) * 2;
        q = { (m02 + m20) / s, (m12 + m21) / s, s / 4, (m10 - m01) / s };
    }
    return qnorm(q);
}

inline Basis basisFromQuat(Quat q) {
    float x = q.x, y = q.y, z = q.z, w = q.w;
    return {
        { 1 - 2 * (y * y + z * z), 2 * (x * y + w * z), 2 * (x * z - w * y) },
        { 2 * (x * y - w * z), 1 - 2 * (x * x + z * z), 2 * (y * z + w * x) },
        { 2 * (x * z + w * y), 2 * (y * z - w * x), 1 - 2 * (x * x + y * y) } };
}

inline float crUniform(float p0, float p1, float p2, float p3, float t) {
    float t2 = t * t, t3 = t2 * t;
    return 0.5f * (2 * p1 + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2 + (-p0 + 3 * p1 - 3 * p2 + p3) * t3);
}

// Barry-Goldman centripetal Catmull-Rom: no loops or overshoot on uneven spacing
inline V3 crCentripetal(V3 p0, V3 p1, V3 p2, V3 p3, float t) {
    float t0 = 0;
    float t1 = t0 + std::sqrt((std::max)(len(p1 - p0), 1e-4f));
    float t2 = t1 + std::sqrt((std::max)(len(p2 - p1), 1e-4f));
    float t3 = t2 + std::sqrt((std::max)(len(p3 - p2), 1e-4f));
    float tt = t1 + (t2 - t1) * t;
    auto mix = [tt](V3 a, V3 b, float ta, float tb) { return a * ((tb - tt) / (tb - ta)) + b * ((tt - ta) / (tb - ta)); };
    V3 a1 = mix(p0, p1, t0, t1), a2 = mix(p1, p2, t1, t2), a3 = mix(p2, p3, t2, t3);
    V3 b1 = mix(a1, a2, t0, t2), b2 = mix(a2, a3, t1, t3);
    return mix(b1, b2, t1, t2);
}

struct Sample { float s; Pose pose; };
struct Path { std::vector<Sample> samples; float length = 0; };

inline Path build(const std::vector<Pose>& m, bool closed, int perSeg) {
    Path out;
    int n = static_cast<int>(m.size());
    if (n < 2) return out;
    auto wrap = [&](int i) { return closed ? (i % n + n) % n : lim(i, 0, n - 1); };
    auto pt = [&](int i) -> V3 {
        if (closed || (i >= 0 && i < n)) return m[wrap(i)].p;
        // reflect the neighbour, so the ends are straight
        return i < 0 ? m[0].p * 2 - m[1].p : m[n - 1].p * 2 - m[n - 2].p;
    };
    int segs = closed ? n : n - 1;
    float s = 0;
    for (int seg = 0; seg < segs; ++seg) {
        int kmax = seg == segs - 1 ? perSeg : perSeg - 1;
        for (int k = 0; k <= kmax; ++k) {
            float t = static_cast<float>(k) / perSeg;
            const Pose& a = m[wrap(seg - 1)];
            const Pose& b = m[wrap(seg)];
            const Pose& c = m[wrap(seg + 1)];
            const Pose& d = m[wrap(seg + 2)];
            Pose p;
            p.p = crCentripetal(pt(seg - 1), pt(seg), pt(seg + 1), pt(seg + 2), t);
            Quat q0 = qalign(a.q, b.q), q2 = qalign(c.q, b.q), q3 = qalign(d.q, q2);
            p.q = qnorm({ crUniform(q0.x, b.q.x, q2.x, q3.x, t), crUniform(q0.y, b.q.y, q2.y, q3.y, t),
                          crUniform(q0.z, b.q.z, q2.z, q3.z, t), crUniform(q0.w, b.q.w, q2.w, q3.w, t) });
            p.fov = lim(crUniform(a.fov, b.fov, c.fov, d.fov, t), 5.0f, 150.0f);
            if (!out.samples.empty()) s += len(p.p - out.samples.back().pose.p);
            out.samples.push_back({ s, p });
        }
    }
    out.length = s;
    return out;
}

// state at distance s along the path
inline Pose evaluate(const Path& path, float s) {
    const auto& S = path.samples;
    s = lim(s, 0.0f, path.length);
    size_t lo = 0, hi = S.size() - 1;
    while (hi - lo > 1) {
        size_t mid = (lo + hi) / 2;
        if (S[mid].s <= s) lo = mid; else hi = mid;
    }
    const Sample& a = S[lo];
    const Sample& b = S[hi];
    float span = b.s - a.s;
    float u = span > 1e-6f ? (s - a.s) / span : 0;
    Quat q = a.pose.q, r = qalign(b.pose.q, a.pose.q);
    Pose p;
    p.p = lerp(a.pose.p, b.pose.p, u);
    p.q = qnorm({ q.x + (r.x - q.x) * u, q.y + (r.y - q.y) * u, q.z + (r.z - q.z) * u, q.w + (r.w - q.w) * u });
    p.fov = a.pose.fov + (b.pose.fov - a.pose.fov) * u;
    return p;
}

// World segment -> screen pixels, clipped by the near plane and the screen rectangle.
inline bool projectSegment(const Pose& cam, float fovH, float fovV, int w, int h,
                           V3 wa, V3 wb, int& x1, int& y1, int& x2, int& y2) {
    Basis b = basisFromQuat(cam.q);
    auto toCam = [&](V3 p) { V3 d = p - cam.p; return V3{ dot(d, b.r), dot(d, b.u), dot(d, b.a) }; };
    V3 a = toCam(wa), c = toCam(wb);
    const float nearZ = 20;
    if (a.z < nearZ && c.z < nearZ) return false;
    if (a.z < nearZ) a = lerp(a, c, (nearZ - a.z) / (c.z - a.z));
    if (c.z < nearZ) c = lerp(c, a, (nearZ - c.z) / (a.z - c.z));
    float kx = (w / 2.0f) / std::tan(fovH * DEG / 2), ky = (h / 2.0f) / std::tan(fovV * DEG / 2);
    float ax = w / 2.0f + a.x / a.z * kx, ay = h / 2.0f - a.y / a.z * ky;
    float cx = w / 2.0f + c.x / c.z * kx, cy = h / 2.0f - c.y / c.z * ky;
    // Liang-Barsky
    float dx = cx - ax, dy = cy - ay, t0 = 0, t1 = 1;
    float P[4] = { -dx, dx, -dy, dy };
    float Q[4] = { ax, (w - 1) - ax, ay, (h - 1) - ay };
    for (int i = 0; i < 4; ++i) {
        if (P[i] == 0) { if (Q[i] < 0) return false; continue; }
        float t = Q[i] / P[i];
        if (P[i] < 0) t0 = (std::max)(t0, t); else t1 = (std::min)(t1, t);
        if (t0 > t1) return false;
    }
    x1 = static_cast<int>(ax + dx * t0); y1 = static_cast<int>(ay + dy * t0);
    x2 = static_cast<int>(ax + dx * t1); y2 = static_cast<int>(ay + dy * t1);
    return true;
}

} // namespace cp
