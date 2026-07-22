#pragma once
#include "Orchestrator.h"
#include "Colorizer.h"
#include "SceneStore.h"
extern volatile float g_evo_speed;
extern Orchestrator   g_orch;
extern Colorizer      g_colorizer;
extern SceneStore     g_store;
extern volatile bool     g_solid_mode;
extern volatile uint8_t  g_solid_idx;      // 0=R 1=G 2=B 3=W
extern volatile uint32_t g_flash_until_ms; // head-flash expiry (millis)
extern volatile uint8_t  g_flash_kind;     // 0 none, 1 green(fav), 2 red(boring)
extern volatile bool g_req_next;      // S1 single: next scene
extern volatile bool g_req_shock;     // S1 double: palette shock
extern volatile bool g_req_fav;       // S2: add current scene to favorites
extern volatile bool g_req_boring;    // S3: block current scene + next
extern volatile bool g_req_playfav;   // S4: load a random favorite
void generateTaskStart();
