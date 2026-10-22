#include <android/dlext.h>
#include <android/log.h>
#include <dlfcn.h>
#include <unistd.h>
#include <cstring>
#include <cerrno>
#include "zygisk.hpp"
#include "payload_api.hpp"
#include "payload_transport.hpp"

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "VivoMiuixLoader", __VA_ARGS__)

namespace {
class Loader : public zygisk::ModuleBase {
    zygisk::Api *api_ = nullptr;
    JNIEnv *env_ = nullptr;
    void *library_ = nullptr;
public:
    void onLoad(zygisk::Api *api, JNIEnv *env) override { api_ = api; env_ = env; }

    void preAppSpecialize(zygisk::AppSpecializeArgs *args) override {
        const char *name = args->nice_name ? env_->GetStringUTFChars(args->nice_name, nullptr) : nullptr;
        bool target = args->uid % 100000 == 2000 && name && !std::strcmp(name, "com.android.shell");
        if (name) env_->ReleaseStringUTFChars(args->nice_name, name);
        api_->setOption(zygisk::Option::DLCLOSE_MODULE_LIBRARY);
        if (!target) return;

        int module_dir = api_->getModuleDir();
        if (module_dir < 0) {
            LOG("Module directory unavailable errno=%d", errno);
            return;
        }
        int image = vivo_miuix_transport::open_payload(module_dir);
        int open_errno = errno;
        close(module_dir);
        if (image < 0) {
            LOG("Module payload unavailable errno=%d", open_errno);
            return;
        }

        android_dlextinfo extension{};
        extension.flags = ANDROID_DLEXT_USE_LIBRARY_FD;
        extension.library_fd = image;
        library_ = android_dlopen_ext("libvivo_miuix_payload.so", RTLD_NOW | RTLD_LOCAL, &extension);
        close(image);
        if (!library_) {
            LOG("Repair library pre-specialize load failed: %s", dlerror());
            return;
        }
        LOG("Repair library mapped before specialization");
    }

    void postAppSpecialize(const zygisk::AppSpecializeArgs *) override {
        if (!library_) return;
        auto entry = reinterpret_cast<VivoMiuixPayloadEntry>(dlsym(library_, kVivoMiuixPayloadEntry));
        const auto *payload = entry ? entry() : nullptr;
        if (!payload || payload->abi != kVivoMiuixPayloadAbi || payload->size < sizeof(*payload) || !payload->schedule) {
            LOG("Repair library ABI is unsupported");
            dlclose(library_);
            library_ = nullptr;
            return;
        }
        bool scheduled = payload->schedule(env_);
        if (env_->ExceptionCheck()) {
            env_->ExceptionDescribe();
            env_->ExceptionClear();
            scheduled = false;
        }
        LOG("Repair library %s, scheduled=%d", payload->version ? payload->version : "unknown", scheduled);
        library_ = nullptr;
    }

    void preServerSpecialize(zygisk::ServerSpecializeArgs *) override {
        api_->setOption(zygisk::Option::DLCLOSE_MODULE_LIBRARY);
    }
};
} // namespace

REGISTER_ZYGISK_MODULE(Loader)