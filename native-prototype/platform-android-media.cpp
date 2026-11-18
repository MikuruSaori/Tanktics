#include "platform-android-media.h"
#ifdef __ANDROID__
#include <SDL3/SDL.h>
#include <jni.h>
#include <stdexcept>
namespace {
struct MediaBridge {
 JNIEnv* env=nullptr;jobject activity=nullptr;jclass type=nullptr;
 MediaBridge(){env=static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());if(!env)throw std::runtime_error("Android movie JNI unavailable");if(env->PushLocalFrame(12)<0){if(env->ExceptionCheck())env->ExceptionClear();throw std::runtime_error("Android movie JNI frame unavailable");}activity=static_cast<jobject>(SDL_GetAndroidActivity());if(activity)type=env->GetObjectClass(activity);if(!activity||!type){if(env->ExceptionCheck())env->ExceptionClear();env->PopLocalFrame(nullptr);throw std::runtime_error("Android movie activity unavailable");}}
 ~MediaBridge(){env->PopLocalFrame(nullptr);}
 void check(){if(env->ExceptionCheck()){env->ExceptionClear();throw std::runtime_error("Android media request failed");}}
 jmethodID method(const char* name,const char* signature){auto id=env->GetMethodID(type,name,signature);check();if(!id)throw std::runtime_error("Android media method unavailable");return id;}
};
}
int tankticsAndroidMovieBegin(const std::filesystem::path& path,int volume,bool fill){MediaBridge b;auto name=b.env->NewStringUTF(path.string().c_str());b.check();int id=b.env->CallIntMethod(b.activity,b.method("startTankticsMovie","(Ljava/lang/String;IZ)I"),name,volume,jboolean(fill));b.check();return id;}
int tankticsAndroidMovieStatus(int id){MediaBridge b;int state=b.env->CallIntMethod(b.activity,b.method("tankticsMovieStatus","(I)I"),id);b.check();return state;}
std::string tankticsAndroidMovieError(int id){MediaBridge b;auto value=static_cast<jstring>(b.env->CallObjectMethod(b.activity,b.method("tankticsMovieError","(I)Ljava/lang/String;"),id));b.check();if(!value)return "Unknown Android movie error";const char* utf=b.env->GetStringUTFChars(value,nullptr);b.check();std::string result=utf?utf:"Unknown Android movie error";if(utf)b.env->ReleaseStringUTFChars(value,utf);return result;}
void tankticsAndroidMovieEnd(int id){try{MediaBridge b;b.env->CallVoidMethod(b.activity,b.method("endTankticsMovie","(I)V"),id);b.check();}catch(const std::exception& e){SDL_Log("Android movie cleanup: %s",e.what());}}
std::vector<uint32_t> tankticsAndroidMovieThumbnail(const std::filesystem::path& path){MediaBridge b;auto name=b.env->NewStringUTF(path.string().c_str());b.check();auto data=static_cast<jintArray>(b.env->CallObjectMethod(b.activity,b.method("tankticsMovieThumbnail","(Ljava/lang/String;)[I"),name));b.check();if(!data||b.env->GetArrayLength(data)!=128*44)throw std::runtime_error("Invalid Android thumbnail");std::vector<uint32_t> pixels(128*44);b.env->GetIntArrayRegion(data,0,jint(pixels.size()),reinterpret_cast<jint*>(pixels.data()));b.check();return pixels;}
#endif
