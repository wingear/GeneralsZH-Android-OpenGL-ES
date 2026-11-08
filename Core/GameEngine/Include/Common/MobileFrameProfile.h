#pragma once

// GeneralsX @feature Codex 03/11/2026 Opt-in frame profiling; rendering and
// simulation behavior are unchanged. CPU scopes are inclusive wall times.
#if defined(__ANDROID__) && defined(RTS_ZEROHOUR)
#include <chrono>
#endif
namespace MobileFrameProfile {
enum Stage { Engine, Client, Logic, Messages, ViewsUpdate, ParticleUpdate,
    WaterRT, ShadowRT, Scene, ShadowPrepare, ShadowDecals, Opaque,
    Occlusion, Trees, ShadowVolumes, WaterDraw, Translucent, Particles,
    UI, Present, LogicScripts, LogicTerrain, LogicCRC, LogicRecorder,
    LogicCommands, LogicNormal, LogicSleepy, LogicAI, LogicBuild,
    LogicPartition, LogicCleanup, Pathfind, ClosestPath, AttackPath, TargetSearch, Count };
#if defined(__ANDROID__) && defined(RTS_ZEROHOUR)
bool enabled();
void beginFrame();
void endFrame();
void record(Stage stage, double milliseconds);
void gpu(Stage stage, bool begin);
void recordModule(unsigned int key, double milliseconds);
class Frame {
public:
    Frame() { beginFrame(); }
    ~Frame() { endFrame(); }
};
class Scope {
    Stage m_stage;
    bool m_active, m_gpu;
    std::chrono::steady_clock::time_point m_start;
public:
    explicit Scope(Stage stage, bool measureGpu = false)
        : m_stage(stage), m_active(enabled()), m_gpu(measureGpu) {
        if (m_active) {
            m_start = std::chrono::steady_clock::now();
            if (m_gpu) gpu(m_stage, true);
        }
    }
    ~Scope() {
        if (m_active) {
            if (m_gpu) gpu(m_stage, false);
            record(m_stage, std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - m_start).count());
        }
    }
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;
};
class ModuleScope {
    unsigned int m_key;
    bool m_active;
    std::chrono::steady_clock::time_point m_start;
public:
    explicit ModuleScope(unsigned int key) : m_key(key), m_active(enabled()) {
        if (m_active) m_start = std::chrono::steady_clock::now();
    }
    ~ModuleScope() {
        if (m_active) recordModule(m_key, std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - m_start).count());
    }
    ModuleScope(const ModuleScope&) = delete;
    ModuleScope& operator=(const ModuleScope&) = delete;
};
#else
inline bool enabled() { return false; }
class ModuleScope { public: explicit ModuleScope(unsigned int) {} };
class Frame {};
class Scope { public: explicit Scope(Stage, bool = false) {} };
#endif
}
