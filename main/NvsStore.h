#pragma once
#include <stdint.h>
#include <stddef.h>

void    nvsInit();
bool    nvsGetBlob(const char* key, void* out, size_t len);
void    nvsSetBlob(const char* key, const void* in, size_t len);
uint8_t nvsGetU8(const char* key, uint8_t def);
void    nvsSetU8(const char* key, uint8_t v);
