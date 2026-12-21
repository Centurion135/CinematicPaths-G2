// Engine independent state: settings, markers, undo/redo, files.
#pragma once
#include <chrono>
#include <cstdio>
#include <string>
#include "Spline.hpp"

namespace cp {

struct Config {
    float speed = 300, speedStep = 50, minSpeed = 25, maxSpeed = 5000; // cm per second
    float freeSpeed = 500, mouseSens = 0.1f;
    int invertY = 0, hideHud = 1;
};

struct State {
    Config cfg;
    std::vector<Pose> markers;
    std::vector<std::vector<Pose>> undo, redo;
    bool closed = false, overlay = true, playing = false, freecam = false, dirty = true;
    Path path, preview;
    float dist = 0;
    float yaw = 0, pitch = 0, roll = 0; // free camera
    Pose pose;                          // what the camera shows while we control it
    std::string world, message;
    std::chrono::steady_clock::time_point last{}, messageUntil{};

    bool controlling() const { return playing || freecam; }

    void say(const std::string& text) {
        message = "CinematicPaths: " + text;
        messageUntil = std::chrono::steady_clock::now() + std::chrono::milliseconds(2500);
    }
    void pushUndo() {
        undo.push_back(markers);
        if (undo.size() > 200) undo.erase(undo.begin());
        redo.clear();
    }
    void step(std::vector<std::vector<Pose>>& from, std::vector<std::vector<Pose>>& to, const char* name) {
        if (from.empty()) return say(std::string("nothing to ") + name);
        to.push_back(markers);
        markers = from.back();
        from.pop_back();
        dirty = true;
        say(std::string(name) + ": " + std::to_string(markers.size()) + " markers");
    }
    bool save(const std::string& file) const {
        FILE* f = std::fopen(file.c_str(), "w");
        if (!f) return false;
        std::fprintf(f, "# closed=%d speed=%.1f\n", closed ? 1 : 0, cfg.speed);
        for (const Pose& m : markers)
            std::fprintf(f, "%.3f %.3f %.3f %.6f %.6f %.6f %.6f %.3f\n",
                         m.p.x, m.p.y, m.p.z, m.q.x, m.q.y, m.q.z, m.q.w, m.fov);
        return std::fclose(f) == 0;
    }
    bool load(const std::string& file) {
        FILE* f = std::fopen(file.c_str(), "r");
        if (!f) return false;
        std::vector<Pose> loaded;
        char line[256];
        while (std::fgets(line, sizeof line, f)) {
            int c = 0; float sp = 0; Pose m;
            if (std::sscanf(line, "# closed=%d speed=%f", &c, &sp) == 2) {
                closed = c != 0;
                cfg.speed = lim(sp, cfg.minSpeed, cfg.maxSpeed);
            } else if (std::sscanf(line, "%f %f %f %f %f %f %f %f",
                           &m.p.x, &m.p.y, &m.p.z, &m.q.x, &m.q.y, &m.q.z, &m.q.w, &m.fov) == 8) {
                loaded.push_back(m);
            }
        }
        std::fclose(f);
        pushUndo();
        markers = loaded;
        dirty = true;
        return true;
    }
    void readConfig(const std::string& file) {
        if (FILE* f = std::fopen(file.c_str(), "r")) {
            char line[256];
            while (std::fgets(line, sizeof line, f)) {
                std::sscanf(line, "Speed=%f", &cfg.speed);
                std::sscanf(line, "SpeedStep=%f", &cfg.speedStep);
                std::sscanf(line, "FreeCameraSpeed=%f", &cfg.freeSpeed);
                std::sscanf(line, "MouseSensitivity=%f", &cfg.mouseSens);
                std::sscanf(line, "InvertY=%d", &cfg.invertY);
                std::sscanf(line, "HideHudInFlight=%d", &cfg.hideHud);
            }
            std::fclose(f);
        } else if (FILE* out = std::fopen(file.c_str(), "w")) {
            std::fprintf(out, "Speed=300\nSpeedStep=50\nFreeCameraSpeed=500\nMouseSensitivity=0.1\nInvertY=0\nHideHudInFlight=1\n");
            std::fclose(out);
        }
    }
};

} // namespace cp
