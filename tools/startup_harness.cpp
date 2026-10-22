#include <jni.h>
#include <dlfcn.h>
#include <android/log.h>

extern "C" JNIEXPORT jboolean JNICALL
Java_com_axuan_vivomiuix_ShaderStartupHarness_initialize(JNIEnv* env, jclass, jstring file) {
    const char* path = env->GetStringUTFChars(file, nullptr);
    void* handle = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    env->ReleaseStringUTFChars(file, path);
    if (!handle) { __android_log_print(ANDROID_LOG_ERROR,"ShaderStartupHarness","dlopen: %s",dlerror()); return JNI_FALSE; }
    auto initialize = reinterpret_cast<bool(*)(JNIEnv*)>(dlsym(handle,"vivo_shader_fix_test"));
    return initialize && initialize(env) ? JNI_TRUE : JNI_FALSE;
}
