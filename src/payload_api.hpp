#pragma once
#include <jni.h>
#include <cstdint>

// Stable boundary: loader updates require a Zygisk reload; payload updates do not.
struct VivoMiuixPayloadApi {
    uint32_t abi;
    uint32_t size;
    const char *version;
    bool (*schedule)(JNIEnv *);
};
inline constexpr uint32_t kVivoMiuixPayloadAbi = 1;
inline constexpr char kVivoMiuixPayloadEntry[] = "vivo_miuix_payload_api_v1";
using VivoMiuixPayloadEntry = const VivoMiuixPayloadApi *(*)();
