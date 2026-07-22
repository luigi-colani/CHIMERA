#pragma once
#include "Scene.h"
#include <stdint.h>

class SceneStore {
public:
    void begin();                                          // load favs + blocklist from NVS
    void addFavorite(Scene s);                              // dedup; FIFO evict at cap; persist
    void block(Scene s);                                     // add to blocklist, remove from favs; persist
    bool isBlocked(Scene s) const;
    bool randomFavorite(uint32_t rnd, Scene* out) const;     // uniform pick of a NON-blocked favorite; false if none
    uint8_t favCount() const { return _nfav; }

private:
    static constexpr int MAX_FAV = 48;
    static constexpr int MAX_BLK = 64;
    Scene   _fav[MAX_FAV]; uint8_t _nfav = 0;
    Scene   _blk[MAX_BLK]; uint8_t _nblk = 0;
    void saveFav();
    void saveBlk();
};
