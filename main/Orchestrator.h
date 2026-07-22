#pragma once
#include <stdint.h>
#include "config.h"     // LED_COUNT
#include "FieldGenerator.h"
#include "Scene.h"
#include "Colorizer.h"
#include "SceneStore.h"
#include "LedStripHal.h"   // Rgb (Orchestrator now outputs final color)

class Orchestrator {
public:
    void begin(uint16_t n, uint32_t seed, Colorizer* col, SceneStore* store);
    void step(Rgb* out, float speed, uint32_t t_ms);
    void forceNext();
    Scene currentScene() const;
    void  loadScene(Scene s);
    const char* currentName() const;
private:
    // Live rotation is the contiguous id range [0, GEN_LIVE_COUNT).
    //   ids 0..10  = organic/scalar generators (plasma..lenia)
    //   ids 11..22 = geometric true-RGB generators (this family)
    //   id  23     = nca — an unimplemented interface stub, deliberately kept
    //                as the highest id and OUTSIDE GEN_LIVE_COUNT so pickNext()
    //                never selects it. create() still handles case 23 for
    //                manual scene loads.
    // GEN_LIVE_COUNT is raised per implemented batch (see Orchestrator.cpp).
    // Live through Batch F (final): ids 0..22 (+tetris=21, chevron=22).
    // id 23 (nca) stays outside this count -> never auto-selected.
    static constexpr uint8_t GEN_LIVE_COUNT = 23;
    uint16_t _n; Colorizer* _col;
    SceneStore* _store = nullptr;
    FieldGenerator* _cur; uint8_t _cur_id; uint32_t _cur_gseed;
    uint32_t _dwell_end_ms; uint32_t _rng;
    FieldGenerator* _next = nullptr;
    uint8_t  _next_id = 0; uint32_t _next_gseed = 0; uint32_t _next_pseed = 0;
    uint8_t  _next_mood = 0xFF;
    bool     _morphing = false;
    uint32_t _morph_start_ms = 0;
    // Persistent per-slot scalar buffers: a scalar generator reads back its own
    // previous frame (trails/feedback), so _cur and _next each keep their own.
    // RGB generators ignore these (they hold state in their own members).
    uint8_t  _scalarA[LED_COUNT];   // _cur's scalar field
    uint8_t  _scalarB[LED_COUNT];   // _next's scalar field (during morph)
    // Colorized render targets for the current and next scenes; blended per
    // channel during a morph so scalar<->rgb crossfades are uniform.
    Rgb      _rgbA[LED_COUNT];
    Rgb      _rgbB[LED_COUNT];
    static constexpr uint32_t MORPH_MS = 60000;
    FieldGenerator* create(uint8_t id);
    // Render one scene to Rgb: scalar generator -> scalar[] -> palette -> rgb[];
    // rgb generator -> rgb[] directly.
    void renderScene(FieldGenerator* g, uint8_t* scalar, Rgb* rgb, float speed, uint32_t t_ms);
    uint8_t pickNext();
    void startScene(uint8_t id, uint32_t gseed, uint32_t pseed, uint8_t mood, uint32_t now);
    void startMorph(uint32_t now);
};
