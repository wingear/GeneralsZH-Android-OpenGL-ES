#include "d3d8_gles.h"
#include <GLES2/gl2ext.h>
#include <cstdio>

// GeneralsX @feature Codex 03/11/2026 Sparse asynchronous GPU stage timings.
// No result read until AVAILABLE; no glFinish, no waits, bounded query pool.
namespace {
struct Sample {
    GLuint query = 0, controlQuery = 0;
    bool pending = false, valid = true;
    unsigned long long frame = 0;
    char stage[32] = {};
};
Sample samples[64];
SDL_GLContext context = nullptr;
bool checked = false, supported = false;
int current = -1, depth = 0;
PFNGLBEGINQUERYEXTPROC beginQuery = nullptr;
PFNGLENDQUERYEXTPROC endQuery = nullptr;
PFNGLGETQUERYOBJECTUI64VEXTPROC getResult = nullptr;

void initialize() {
    SDL_GLContext now = SDL_GL_GetCurrentContext();
    if (now != context) {
        context = now;
        checked = supported = false;
        current = -1; depth = 0;
        for (auto &sample : samples) sample = Sample{};
    }
    if (checked || !context) return;
    checked = true;
    const char *extensions = (const char *)glGetString(GL_EXTENSIONS);
    if (extensions && strstr(extensions, "GL_EXT_disjoint_timer_query")) {
        beginQuery = (PFNGLBEGINQUERYEXTPROC)SDL_GL_GetProcAddress("glBeginQueryEXT");
        endQuery = (PFNGLENDQUERYEXTPROC)SDL_GL_GetProcAddress("glEndQueryEXT");
        getResult = (PFNGLGETQUERYOBJECTUI64VEXTPROC)SDL_GL_GetProcAddress("glGetQueryObjectui64vEXT");
        GLint bits = 0;
        glGetQueryiv(GL_TIME_ELAPSED_EXT, GL_QUERY_COUNTER_BITS_EXT, &bits);
        supported = beginQuery && endQuery && getResult && bits > 0;
    }
    GXLOG("profile_gpu supported=%d sample_every=15 pool=64", (int)supported);
}
void poll() {
    if (!supported) return;
    GLint disjoint = 0;
    glGetIntegerv(GL_GPU_DISJOINT_EXT, &disjoint);
    if (disjoint) {
        for (auto &sample : samples) if (sample.pending) sample.valid = false;
        GXLOG("profile_gpu disjoint=1 pending_results_discarded=1");
    }
    for (auto &sample : samples) {
        if (!sample.pending) continue;
        GLuint available = 0;
        glGetQueryObjectuiv(sample.query, GL_QUERY_RESULT_AVAILABLE, &available);
        if (!available) continue;
        glGetQueryObjectuiv(sample.controlQuery, GL_QUERY_RESULT_AVAILABLE, &available);
        if (!available) continue;
        GLuint64 nanoseconds = 0, emptyNanoseconds = 0;
        getResult(sample.query, GL_QUERY_RESULT_EXT, &nanoseconds);
        getResult(sample.controlQuery, GL_QUERY_RESULT_EXT, &emptyNanoseconds);
        // A disjoint event during collection also invalidates this batch.
        GLint invalid = 0;
        glGetIntegerv(GL_GPU_DISJOINT_EXT, &invalid);
        if (invalid) {
            for (auto &other : samples) if (other.pending) other.valid = false;
        }
        const double ms = nanoseconds / 1000000.0;
        const double emptyMs = emptyNanoseconds / 1000000.0;
        // The empty interval is issued immediately before this stage, in the
        // same render-target context. Coarse whole-pass timers are unusable.
        const bool valid = sample.valid && emptyMs <= 0.5;
        GXLOG("profile_gpu frame=%llu stage=%s raw_ms=%.3f empty_ms=%.3f valid=%d",
            sample.frame, sample.stage, ms, emptyMs, (int)valid);
        sample.pending = false;
    }
}
}

extern "C" __attribute__((visibility("default")))
void GX_ProfileStage(const char *stage, int operation, unsigned long long frame) {
    initialize();
    if (operation == 2) { poll(); return; }
    // CPU timing remains active every frame; GPU queries are deliberately sparse.
    if (!supported || frame % 15 != 0) return;
    if (operation == 1) {
        if (depth++ != 0) return; // timer queries may not nest
        for (int i = 0; i < 64; ++i) {
            Sample &sample = samples[i];
            if (sample.pending) continue;
            if (!sample.query) glGenQueries(1, &sample.query);
            if (!sample.controlQuery) glGenQueries(1, &sample.controlQuery);
            sample.frame = frame;
            sample.valid = true;
            snprintf(sample.stage, sizeof(sample.stage), "%s", stage ? stage : "unknown");
            current = i;
            beginQuery(GL_TIME_ELAPSED_EXT, sample.controlQuery);
            endQuery(GL_TIME_ELAPSED_EXT);
            beginQuery(GL_TIME_ELAPSED_EXT, sample.query);
            return;
        }
        // Pool full: skip this measurement rather than stalling the renderer.
        current = -1;
    } else if (depth > 0 && --depth == 0 && current >= 0) {
        endQuery(GL_TIME_ELAPSED_EXT);
        samples[current].pending = true;
        current = -1;
    }
}
