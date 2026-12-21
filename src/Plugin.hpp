// Game side. Included once per engine inside GOTHIC_NAMESPACE (see Plugin.cpp).
namespace GOTHIC_NAMESPACE
{
    namespace CinematicPaths
    {
        static cp::State S;
        static zCVob* camVob = nullptr;
        static oCWorld* world = nullptr;
        static float origFovH = 90, origFovV = 75;
        static int origHud = 1, origColStatic = 0, origColDynamic = 0;
        static bool held = false;

        static std::string SystemDir()
        {
            char path[MAX_PATH] = {};
            GetModuleFileNameA(nullptr, path, MAX_PATH);
            std::string s = path;
            return s.substr(0, s.find_last_of("\\/") + 1);
        }

        static std::string SaveFile() { return SystemDir() + "CinematicPaths_" + S.world + ".txt"; }

        static cp::Pose ReadView()
        {
            const zMAT4& m = ogame->GetCameraVob()->trafoObjToWorld;
            cp::Basis b{ { m.v[0][0], m.v[1][0], m.v[2][0] },
                         { m.v[0][1], m.v[1][1], m.v[2][1] },
                         { m.v[0][2], m.v[1][2], m.v[2][2] } };
            float h = 90, v = 75;
            ogame->GetCamera()->GetFOV(h, v);
            return { { m.v[0][3], m.v[1][3], m.v[2][3] }, cp::quatFromBasis(b), h };
        }

        static void Apply(zCVob* vob)
        {
            cp::Basis b = cp::basisFromQuat(S.pose.q);
            zMAT4 m = vob->trafoObjToWorld; // keeps the old position, SetPositionWorld moves the vob properly
            m.v[0][0] = b.r.x; m.v[1][0] = b.r.y; m.v[2][0] = b.r.z;
            m.v[0][1] = b.u.x; m.v[1][1] = b.u.y; m.v[2][1] = b.u.z;
            m.v[0][2] = b.a.x; m.v[1][2] = b.a.y; m.v[2][2] = b.a.z;
            vob->SetTrafo(m);
            vob->SetPositionWorld(zVEC3(S.pose.p.x, S.pose.p.y, S.pose.p.z));

            float v = 2 * std::atan(std::tan(S.pose.fov * cp::DEG / 2) * std::tan(origFovV * cp::DEG / 2)
                                    / std::tan(origFovH * cp::DEG / 2)) / cp::DEG;
            ogame->GetCamera()->SetFOV(S.pose.fov, v);
        }

        // Take the camera from the game
        static void Grab()
        {
            if (held) return;
            camVob = ogame->GetCameraVob();
            ogame->GetCamera()->GetFOV(origFovH, origFovV);
            origColStatic = camVob->collDetectionStatic;
            origColDynamic = camVob->collDetectionDynamic;
            camVob->collDetectionStatic = 0;
            camVob->collDetectionDynamic = 0;
            S.pose = ReadView();
            held = true;
        }

        // Give the camera back
        static void Release()
        {
            if (!held) return;
            camVob->collDetectionStatic = origColStatic;
            camVob->collDetectionDynamic = origColDynamic;
            ogame->GetCamera()->SetFOV(origFovH, origFovV);
            held = false;
        }

        static void StartFreecam()
        {
            Grab();
            S.freecam = true;
            cp::eulerFromBasis(cp::basisFromQuat(S.pose.q), S.yaw, S.pitch, S.roll);
        }

        static void Stop(const char* reason)
        {
            if (!S.playing) return;
            S.playing = false;
            if (S.cfg.hideHud) ogame->SetShowPlayerStatus(origHud);
            if (S.freecam) StartFreecam(); else Release();
            S.say(std::string("stopped (") + reason + ")");
        }

        static void Play()
        {
            if (S.markers.size() < 2) return S.say("need at least 2 markers");
            S.path = cp::build(S.markers, S.closed, 24);
            if (S.path.length < 1) return S.say("path too short");
            Grab();
            origHud = ogame->GetShowPlayerStatus();
            if (S.cfg.hideHud) ogame->SetShowPlayerStatus(0);
            S.dist = 0;
            S.playing = true;
            S.pose = cp::evaluate(S.path, 0);
        }

        // Detects a new game / loaded save / level change
        static void CheckWorld()
        {
            oCWorld* now = ogame->GetGameWorld();
            if (now == world && (!held || camVob == ogame->GetCameraVob())) return;
            if (held) ogame->GetCamera()->SetFOV(origFovH, origFovV);
            if (S.playing && S.cfg.hideHud) ogame->SetShowPlayerStatus(origHud);
            held = S.playing = S.freecam = false; // old vob pointers are not touched
            world = now;
            std::string name = ogame->GetGameWorld()->GetWorldName().ToChar();
            for (char& ch : name) if (ch == '\\' || ch == '/' || ch == ':') ch = '_';
            if (name != S.world)
            {
                S.world = name;
                S.markers.clear(); S.undo.clear(); S.redo.clear();
                S.dirty = true;
            }
        }

        static void Hotkeys()
        {
            bool shift = zinput->KeyPressed(KEY_LSHIFT) || zinput->KeyPressed(KEY_RSHIFT);
            bool ctrl = zinput->KeyPressed(KEY_LCONTROL) || zinput->KeyPressed(KEY_RCONTROL);
            auto hit = [](int key) { return zinput->KeyToggled(key) != 0; };
            auto busy = []() { if (S.playing) S.say("stop the flight first"); return S.playing; };

            if (ctrl && hit(KEY_Z) && !busy()) S.step(S.undo, S.redo, "undo");
            if (ctrl && hit(KEY_Y) && !busy()) S.step(S.redo, S.undo, "redo");
            if (!shift) return;

            if (hit(KEY_F6) && !busy())
            {
                S.pushUndo();
                S.markers.push_back(S.freecam ? S.pose : ReadView());
                S.dirty = true;
                S.say("marker #" + std::to_string(S.markers.size()));
            }
            if (hit(KEY_F7)) { if (S.playing) Stop("by user"); else Play(); }
            if (hit(KEY_F8))
            {
                S.closed = !S.closed;
                S.dirty = true;
                if (S.playing) Stop("loop mode changed");
                S.say(S.closed ? "closed loop: on" : "closed loop: off");
            }
            bool faster = hit(KEY_PRIOR), slower = hit(KEY_NEXT);
            if (faster || slower)
            {
                S.cfg.speed = cp::lim(S.cfg.speed + (faster ? S.cfg.speedStep : -S.cfg.speedStep), S.cfg.minSpeed, S.cfg.maxSpeed);
                S.say("speed " + std::to_string(static_cast<int>(S.cfg.speed)) + " cm/s");
            }
            if (hit(KEY_DELETE) && !busy() && !S.markers.empty())
            {
                S.pushUndo(); S.markers.pop_back(); S.dirty = true;
                S.say("removed last marker, left " + std::to_string(S.markers.size()));
            }
            if (hit(KEY_Z) && !busy() && !S.markers.empty())
            {
                S.pushUndo(); S.markers.clear(); S.dirty = true;
                S.say("all markers cleared (Ctrl+Z restores)");
            }
            if (hit(KEY_F10)) S.say(S.save(SaveFile()) ? "saved " + std::to_string(S.markers.size()) + " markers" : "save failed");
            if (hit(KEY_HOME) && !busy()) S.say(S.load(SaveFile()) ? "loaded " + std::to_string(S.markers.size()) + " markers" : "no save file for this world");
            if (hit(KEY_INSERT))
            {
                Stop("free camera toggled");
                if (S.freecam) { S.freecam = false; Release(); } else StartFreecam();
                S.say(S.freecam ? "free camera: on" : "free camera: off");
            }
            if (hit(KEY_O)) { S.overlay = !S.overlay; S.say(S.overlay ? "overlay: on" : "overlay: off"); }
            if (hit(KEY_F11))
            {
                cp::Pose v = S.controlling() ? S.pose : ReadView();
                char text[256];
                std::snprintf(text, sizeof text, "%s pos(%.0f %.0f %.0f) fov %.0f markers %d speed %.0f",
                              S.world.c_str(), v.p.x, v.p.y, v.p.z, v.fov, static_cast<int>(S.markers.size()), S.cfg.speed);
                S.say(text);
            }
        }

        static void FreeCamera(float dt)
        {
            float mx = 0, my = 0, wheel = 0;
            zinput->GetMousePos(mx, my, wheel);
            auto down = [](int key) { return zinput->KeyPressed(key) ? 1.0f : 0.0f; };

            S.yaw += mx * S.cfg.mouseSens + (down(KEY_RIGHT) - down(KEY_LEFT)) * 60 * dt;
            S.pitch += my * S.cfg.mouseSens * (S.cfg.invertY ? 1.0f : -1.0f) + (down(KEY_UP) - down(KEY_DOWN)) * 45 * dt;
            S.pitch = cp::lim(S.pitch, -89.0f, 89.0f);
            S.roll += (down(KEY_COMMA) - down(KEY_PERIOD)) * 30 * dt;
            if (down(KEY_X) > 0) S.roll = 0;
            S.pose.fov = cp::lim(S.pose.fov + (down(KEY_EQUALS) - down(KEY_MINUS)) * 30 * dt, 10.0f, 140.0f);

            bool boost = zinput->KeyPressed(KEY_LSHIFT) != 0;
            float v = S.cfg.freeSpeed * (boost ? 4.0f : 1.0f) * dt;
            cp::Basis b = cp::basisFromEuler(S.yaw, S.pitch, S.roll);
            cp::V3 up{ 0, 1, 0 };
            S.pose.p = S.pose.p + b.a * ((down(KEY_W) - down(KEY_S)) * v)
                                + b.r * ((down(KEY_D) - down(KEY_A)) * v)
                                + up * ((down(KEY_E) - down(KEY_Q)) * v);
            S.pose.q = cp::quatFromBasis(b);
        }

        static void Line(const cp::Pose& cam, float h, float v, cp::V3 a, cp::V3 b, zCOLOR color)
        {
            zCCamera* c = ogame->GetCamera();
            int x1, y1, x2, y2;
            if (cp::projectSegment(cam, h, v, c->vpData.xdim, c->vpData.ydim, a, b, x1, y1, x2, y2))
                zlineCache->Line(x1, y1, x2, y2, color);
        }

        static void DrawOverlay()
        {
            if (!S.overlay || S.playing || S.markers.empty()) return;
            if (S.dirty) { S.preview = cp::build(S.markers, S.closed, 12); S.dirty = false; }

            cp::Pose cam = S.freecam ? S.pose : ReadView();
            float h = 90, v = 75;
            ogame->GetCamera()->GetFOV(h, v);

            for (size_t i = 1; i < S.preview.samples.size(); ++i)
                Line(cam, h, v, S.preview.samples[i - 1].pose.p, S.preview.samples[i].pose.p, zCOLOR(50, 200, 255));

            for (size_t i = 0; i < S.markers.size(); ++i)
            {
                const cp::Pose& m = S.markers[i];
                zCOLOR col = i == 0 ? zCOLOR(50, 255, 50) : i + 1 == S.markers.size() ? zCOLOR(255, 60, 60) : zCOLOR(255, 215, 30);
                cp::V3 x{ 12, 0, 0 }, y{ 0, 12, 0 }, z{ 0, 0, 12 };
                cp::V3 pts[6] = { m.p + x, m.p - x, m.p + y, m.p - y, m.p + z, m.p - z };
                for (int a = 0; a < 2; ++a)          // octahedron
                    for (int b = 2; b < 6; ++b) Line(cam, h, v, pts[a], pts[b], col);
                for (int a = 2; a < 4; ++a)
                    for (int b = 4; b < 6; ++b) Line(cam, h, v, pts[a], pts[b], col);
                Line(cam, h, v, m.p, m.p + cp::basisFromQuat(m.q).a * 100, zCOLOR(255, 255, 255));
            }
        }

        // Before the game renders the frame
        static void Update()
        {
            CheckWorld();
            auto now = std::chrono::steady_clock::now();
            float dt = (std::min)(std::chrono::duration<float>(now - S.last).count(), 0.1f);
            S.last = now;

            Hotkeys();

            if (S.playing)
            {
                S.dist += S.cfg.speed * dt;
                bool done = false;
                if (S.dist >= S.path.length)
                {
                    if (S.closed) S.dist = std::fmod(S.dist, S.path.length);
                    else done = true;
                }
                S.pose = cp::evaluate(S.path, S.dist);
                if (done) Stop("finished");
            }
            else if (S.freecam) FreeCamera(dt);

            if (S.controlling()) Apply(camVob);
            DrawOverlay();
        }

        // After the game renders the frame: text
        static void Text()
        {
            if (std::chrono::steady_clock::now() < S.messageUntil)
                screen->Print(200, 600, zSTRING(S.message.c_str()));

            if (!S.overlay || S.playing) return;
            cp::Pose cam = S.freecam ? S.pose : ReadView();
            float h = 90, v = 75;
            zCCamera* c = ogame->GetCamera();
            c->GetFOV(h, v);
            for (size_t i = 0; i < S.markers.size(); ++i)
            {
                int x1, y1, x2, y2;
                cp::V3 p = S.markers[i].p + cp::V3{ 0, 20, 0 };
                if (cp::projectSegment(cam, h, v, c->vpData.xdim, c->vpData.ydim, p, p, x1, y1, x2, y2))
                    screen->Print((std::min)(screen->anx(x1), 7900), (std::min)(screen->any(y1), 7900),
                                  zSTRING(std::to_string(i + 1).c_str()));
            }
        }

        static bool Ready() { return ogame && ogame->GetGameWorld() && ogame->GetCameraVob() && ogame->GetCamera(); }
    }

    auto Hook_Render = Union::CreateHook(reinterpret_cast<void*>(ADDR_RENDER), &oCGame::Render_CinematicPaths);
    void oCGame::Render_CinematicPaths()
    {
        static bool configured = false;
        if (!configured)
        {
            CinematicPaths::S.readConfig(CinematicPaths::SystemDir() + "CinematicPaths.ini");
            configured = true;
        }
        if (CinematicPaths::Ready()) CinematicPaths::Update();
        (this->*Hook_Render)();
        if (CinematicPaths::Ready()) CinematicPaths::Text();
    }

    // While we control the camera the game's camera AI must not move it
    auto Hook_CameraAI = Union::CreateHook(reinterpret_cast<void*>(ADDR_CAMERA_AI), &zCAICamera::DoAI_CinematicPaths);
    void zCAICamera::DoAI_CinematicPaths(zCVob* vob, int& moveFinished)
    {
        if (CinematicPaths::held && vob == CinematicPaths::camVob) return CinematicPaths::Apply(vob);
        (this->*Hook_CameraAI)(vob, moveFinished);
    }

    // ... and the hero must not react to WASD / mouse
    auto Hook_HumanAI = Union::CreateHook(reinterpret_cast<void*>(ADDR_HUMAN_AI), &oCAIHuman::DoAI_CinematicPaths);
    void oCAIHuman::DoAI_CinematicPaths(zCVob* vob, int& moveFinished)
    {
        if (CinematicPaths::held && vob == static_cast<zCVob*>(player)) return;
        (this->*Hook_HumanAI)(vob, moveFinished);
    }
}
