#include <jni.h>
#include <dlfcn.h>
extern "C" __attribute__((visibility("default"))) int shader_state() {
 auto created=reinterpret_cast<jint(*)(JavaVM**,jsize,jsize*)>(dlsym(RTLD_DEFAULT,"JNI_GetCreatedJavaVMs"));
 if(!created)return -1;JavaVM* vm=nullptr;jsize count=0;if(created(&vm,1,&count)!=JNI_OK||count!=1)return -2;
 JNIEnv* env=nullptr;bool attached=vm->GetEnv(reinterpret_cast<void**>(&env),JNI_VERSION_1_6)==JNI_EDETACHED;
 if(attached&&vm->AttachCurrentThread(&env,nullptr)!=JNI_OK)return -3;
 jclass c=env->FindClass("android/graphics/RuntimeShader");
 jmethodID ctor=env->GetMethodID(c,"<init>","(Ljava/lang/String;)V");
 jobject shader=env->NewObject(c,ctor,env->NewStringUTF("half4 main(float2 p){return half4(1,0,0,1);}"));
 jmethodID copy=env->GetMethodID(c,"copyShader","(Z)Landroid/graphics/Shader;");
 jobject result=env->CallObjectMethod(shader,copy,JNI_FALSE);
 int state=env->ExceptionCheck()?-4:env->IsSameObject(shader,result)?1:0;
 if(env->ExceptionCheck())env->ExceptionClear();
 if(attached)vm->DetachCurrentThread();return state;
}

