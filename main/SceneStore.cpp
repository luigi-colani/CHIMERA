#include "SceneStore.h"
#include "NvsStore.h"
#include <string.h>

static bool eq(const Scene& a, const Scene& b) {
    return a.gen == b.gen && a.gseed == b.gseed && a.pseed == b.pseed;
}

void SceneStore::begin() {
    // Blob size is derived from sizeof(Scene), so growing Scene (e.g. adding
    // `mood`) changes the expected blob length. NVS favorites/blocklist saved
    // under an older, smaller Scene layout will fail this exact-length read
    // and _nfav/_nblk reset to 0 (favorites lost, not corrupted) on first
    // boot after the upgrade. That is acceptable.
    _nfav = nvsGetU8("nfav", 0);
    if (_nfav > MAX_FAV) _nfav = MAX_FAV;
    if (_nfav) {
        if (!nvsGetBlob("favs", _fav, (size_t)_nfav * sizeof(Scene))) _nfav = 0;
    }

    _nblk = nvsGetU8("nblk", 0);
    if (_nblk > MAX_BLK) _nblk = MAX_BLK;
    if (_nblk) {
        if (!nvsGetBlob("block", _blk, (size_t)_nblk * sizeof(Scene))) _nblk = 0;
    }
}

void SceneStore::saveFav() {
    nvsSetU8("nfav", _nfav);
    if (_nfav) nvsSetBlob("favs", _fav, (size_t)_nfav * sizeof(Scene));
}

void SceneStore::saveBlk() {
    nvsSetU8("nblk", _nblk);
    if (_nblk) nvsSetBlob("block", _blk, (size_t)_nblk * sizeof(Scene));
}

void SceneStore::addFavorite(Scene s) {
    for (uint8_t i = 0; i < _nfav; i++) {
        if (eq(_fav[i], s)) return; // dedup
    }
    if (_nfav == MAX_FAV) {
        memmove(_fav, _fav + 1, (MAX_FAV - 1) * sizeof(Scene));
        _nfav--;
    }
    _fav[_nfav++] = s;
    saveFav();
}

void SceneStore::block(Scene s) {
    bool already = false;
    for (uint8_t i = 0; i < _nblk; i++) {
        if (eq(_blk[i], s)) { already = true; break; }
    }
    if (!already) {
        if (_nblk == MAX_BLK) {
            memmove(_blk, _blk + 1, (MAX_BLK - 1) * sizeof(Scene));
            _nblk--;
        }
        _blk[_nblk++] = s;
    }

    // Remove any matching fav (compact the array).
    for (uint8_t i = 0; i < _nfav; ) {
        if (eq(_fav[i], s)) {
            memmove(_fav + i, _fav + i + 1, (_nfav - i - 1) * sizeof(Scene));
            _nfav--;
        } else {
            i++;
        }
    }

    saveBlk();
    saveFav();
}

bool SceneStore::isBlocked(Scene s) const {
    for (uint8_t i = 0; i < _nblk; i++) {
        if (eq(_blk[i], s)) return true;
    }
    return false;
}

bool SceneStore::randomFavorite(uint32_t rnd, Scene* out) const {
    uint8_t count = 0;
    for (uint8_t i = 0; i < _nfav; i++) {
        if (!isBlocked(_fav[i])) count++;
    }
    if (count == 0) return false;

    uint8_t pick = (uint8_t)(rnd % count);
    uint8_t k = 0;
    for (uint8_t i = 0; i < _nfav; i++) {
        if (!isBlocked(_fav[i])) {
            if (k == pick) {
                *out = _fav[i];
                return true;
            }
            k++;
        }
    }
    return false; // unreachable
}
