#include "../src/payload_api.hpp"
#define TEST_STRING_INNER(x) #x
#define TEST_STRING(x) TEST_STRING_INNER(x)
#ifndef TEST_PAYLOAD_SUFFIX
#define TEST_PAYLOAD_SUFFIX A
#endif
namespace { bool schedule(JNIEnv *) { return true; } }
extern "C" __attribute__((visibility("default"))) const VivoMiuixPayloadApi *vivo_miuix_payload_api_v1() {
    static const VivoMiuixPayloadApi api{kVivoMiuixPayloadAbi, sizeof(VivoMiuixPayloadApi), "fixture-" TEST_STRING(TEST_PAYLOAD_SUFFIX), schedule};
    return &api;
}
