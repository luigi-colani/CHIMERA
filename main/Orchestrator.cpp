#include "Orchestrator.h"
#include "Plasma.h"
#include "ElementaryCA.h"
#include "DomainWarpNoise.h"
#include "JuliaOrbitTrap.h"
#include "Kuramoto.h"
#include "WaveRipple.h"
#include "Particles.h"
#include "GrayScott.h"
#include "FitzHughNagumo.h"
#include "Physarum.h"
#include "Lenia.h"
#include "NeuralCA.h"
#include "PassThroughMixers.h"
#include "Colliders.h"
#include "NewtonsCradle.h"
#include "Billiards.h"
#include "GravityWells.h"
#include "MagneticPoles.h"
#include "MoireCombs.h"
#include "SquareInterference.h"
#include "KinematicPartitions.h"
#include "Mondrian.h"
#include "TetrisGravity.h"
#include "ChevronMarchers.h"
#include "esp_random.h"
#include "hal_time.h"
#include "esp_log.h"
#include "MathLUT.h"
#include <string.h>

FieldGenerator* Orchestrator::create(uint8_t id) {
    switch (id) {
        case 0:  return new Plasma();
        case 1:  return new ElementaryCA();
        case 2:  return new DomainWarpNoise();
        case 3:  return new JuliaOrbitTrap();
        case 4:  return new Kuramoto();
        case 5:  return new WaveRipple();
        case 6:  return new Particles();
        case 7:  return new GrayScott();
        case 8:  return new FitzHughNagumo();
        case 9:  return new Physarum();
        case 10: return new Lenia();
        // ids 11..22 — geometric true-RGB family
        case 11: return new PassThroughMixers();
        case 12: return new Colliders();
        case 13: return new NewtonsCradle();
        case 14: return new Billiards();
        case 15: return new GravityWells();
        case 16: return new MagneticPoles();
        case 17: return new MoireCombs();
        case 18: return new SquareInterference();
        case 19: return new KinematicPartitions();
        case 20: return new Mondrian();
        case 21: return new TetrisGravity();
        case 22: return new ChevronMarchers();
        // id 23 — unimplemented stub, kept out of live rotation (see GEN_LIVE_COUNT)
        case 23: return new NeuralCA();
        default: return new Plasma();
    }
}

uint8_t Orchestrator::pickNext() {
    if (GEN_LIVE_COUNT <= 1) return 0;
    uint8_t id;
    do { id = (uint8_t)(esp_random() % GEN_LIVE_COUNT); } while (id == _cur_id);
    return id;
}

void Orchestrator::begin(uint16_t n, uint32_t seed, Colorizer* col, SceneStore* store) {
    _n = n;
    _col = col;
    _rng = seed;
    _store = store;
    _cur = nullptr;
    _cur_id = 0xFF;   // sentinel: no previous scene yet, so pickNext() is unconstrained
    startScene(pickNext(), esp_random(), esp_random(), 0xFF, millis());
}

void Orchestrator::startScene(uint8_t id, uint32_t gseed, uint32_t pseed, uint8_t mood, uint32_t now) {
    if (_next) { delete _next; _next = nullptr; }
    _morphing = false;
    if (_cur) delete _cur;
    _cur_id = id;
    _cur_gseed = gseed;
    _cur = create(id);
    _cur->reset(_n, gseed);
    // Palette is decoupled from scenes now — the Colorizer self-manages colour
    // on its own clocks. A Scene's stored pseed/mood are no longer reapplied.
    (void)pseed; (void)mood;
    _dwell_end_ms = now + 180000u + (esp_random() % 240000u);
    ESP_LOGI("orch", "[scene] -> %s", _cur->name());
}

void Orchestrator::startMorph(uint32_t now) {
    Scene fav;
    if ((esp_random() % 100) < 25 && _store && _store->randomFavorite(esp_random(), &fav)) {
        _next_id = fav.gen; _next_gseed = fav.gseed; _next_pseed = fav.pseed;
        _next_mood = fav.mood;
        ESP_LOGI("orch", "[morph] resurface favorite gen=%u", (unsigned)_next_id);
    } else {
        _next_id = pickNext(); _next_gseed = esp_random(); _next_pseed = esp_random();
        _next_mood = 0xFF;
    }
    _next = create(_next_id);
    _next->reset(_n, _next_gseed);
    _morphing = true; _morph_start_ms = now;
    ESP_LOGI("orch", "[morph] -> %s", _next->name());
}

void Orchestrator::renderScene(FieldGenerator* g, uint8_t* scalar, Rgb* rgb, float speed, uint32_t t_ms) {
    if (g->isRgb()) {
        g->stepRgb(rgb, _col->lut(), speed, t_ms);
    } else {
        g->step(scalar, speed, t_ms);
        _col->render(scalar, rgb, _n);
    }
}

void Orchestrator::step(Rgb* out, float speed, uint32_t t_ms) {
    if (!_morphing && t_ms >= _dwell_end_ms) startMorph(t_ms);

    renderScene(_cur, _scalarA, _rgbA, speed, t_ms);

    if (_morphing) {
        renderScene(_next, _scalarB, _rgbB, speed, t_ms);
        uint32_t el = t_ms - _morph_start_ms;
        if (el >= MORPH_MS) {
            // finish: promote _next -> _cur. Hand off the next slot's scalar
            // state to the current slot so a scalar generator with feedback
            // keeps continuity after promotion (harmless bytes for rgb gens).
            memcpy(_scalarA, _scalarB, _n);
            delete _cur;
            _cur = _next; _cur_id = _next_id; _cur_gseed = _next_gseed;
            _next = nullptr; _morphing = false;
            // (palette no longer loaded here — Colorizer self-manages colour)
            _dwell_end_ms = t_ms + 180000u + (esp_random() % 240000u);
            ESP_LOGI("orch", "[scene] -> %s", _cur->name());
            memcpy(out, _rgbB, (size_t)_n * sizeof(Rgb));
        } else {
            uint8_t alpha = smoothstep8((uint8_t)((uint32_t)el * 255u / MORPH_MS));
            for (uint16_t i = 0; i < _n; i++) {
                out[i].r = lerp8(_rgbA[i].r, _rgbB[i].r, alpha);
                out[i].g = lerp8(_rgbA[i].g, _rgbB[i].g, alpha);
                out[i].b = lerp8(_rgbA[i].b, _rgbB[i].b, alpha);
            }
        }
    } else {
        memcpy(out, _rgbA, (size_t)_n * sizeof(Rgb));
    }
}

void Orchestrator::forceNext() {
    startScene(pickNext(), esp_random(), esp_random(), 0xFF, millis());
}

Scene Orchestrator::currentScene() const {
    return Scene{_cur_id, _cur_gseed, _col->currentPaletteSeed(), _col->currentMood()};
}

void Orchestrator::loadScene(Scene s) {
    startScene(s.gen, s.gseed, s.pseed, s.mood, millis());
}

const char* Orchestrator::currentName() const {
    return _cur ? _cur->name() : "";
}
