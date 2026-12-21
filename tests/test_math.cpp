#include <cassert>
#include <cstdio>
#include "../src/Common.hpp"
using namespace cp;
static bool near(float a, float b, float e = 0.01f) { return std::fabs(a - b) < e; }
int main() {
    for (float yaw = -170; yaw <= 170; yaw += 34)
        for (float pitch = -80; pitch <= 80; pitch += 32)
            for (float roll = -90; roll <= 90; roll += 45) {
                float y, p, r;
                eulerFromBasis(basisFromQuat(quatFromBasis(basisFromEuler(yaw, pitch, roll))), y, p, r);
                assert(near(y, yaw) && near(p, pitch) && near(r, roll));
            }
    std::vector<Pose> m;
    float pos[4][3] = { { 0, 0, 0 }, { 100, 50, 0 }, { 900, 0, 300 }, { 1000, 0, 1000 } };
    for (int i = 0; i < 4; ++i)
        m.push_back({ { pos[i][0], pos[i][1], pos[i][2] }, quatFromBasis(basisFromEuler(i * 100.0f, 0, 0)), 90 });
    for (bool closed : { false, true }) {
        Path path = build(m, closed, 24);
        Pose a = evaluate(path, 0), b = evaluate(path, path.length);
        assert(near(len(a.p - m[0].p), 0, 0.1f));
        assert(near(len(b.p - m[closed ? 0 : 3].p), 0, 0.1f));
        float step = path.length / 500;
        for (int i = 1; i <= 500; ++i) { // constant speed, no jumps
            float d = len(evaluate(path, i * step).p - evaluate(path, (i - 1) * step).p);
            assert(d <= step * 1.01f && d > step * 0.9f);
        }
    }
    int x1, y1, x2, y2;
    Pose cam;
    assert(projectSegment(cam, 90, 75, 800, 600, { 0, 0, 100 }, { 0, 0, 100 }, x1, y1, x2, y2) && x1 == 400 && y1 == 300);
    assert(!projectSegment(cam, 90, 75, 800, 600, { 0, 0, -100 }, { 0, 0, -50 }, x1, y1, x2, y2));
    assert(projectSegment(cam, 90, 75, 800, 600, { -9000, 0, 100 }, { 9000, 0, 100 }, x1, y1, x2, y2));
    assert(x1 >= 0 && x1 < 800 && x2 >= 0 && x2 < 800);
    State s;
    s.markers = m; s.closed = true;
    assert(s.save("t.txt"));
    s.markers.clear(); s.closed = false;
    assert(s.load("t.txt") && s.markers.size() == 4 && s.closed);
    s.step(s.undo, s.redo, "undo"); assert(s.markers.empty());
    s.step(s.redo, s.undo, "redo"); assert(s.markers.size() == 4);
    std::remove("t.txt");
    std::puts("ALL TESTS PASSED");
}
