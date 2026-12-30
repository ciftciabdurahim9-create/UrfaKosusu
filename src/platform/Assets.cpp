#include "Assets.h"
#include "../asset/Glb.h"  // readFile (masaüstü)

#if defined(__ANDROID__)
#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>
#include <jni.h>
#include <SDL3/SDL_system.h>

namespace urfa {

// SDL'nin verdiği JNI ortamı ve Activity üzerinden Java AssetManager'ı alır,
// AAssetManager'a çevirip dosyayı bellek tamponuna okur. Test edilmedi.
bool readAssetFile(const std::string& path, std::vector<uint8_t>& out) {
  out.clear();
  JNIEnv* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
  jobject activity = static_cast<jobject>(SDL_GetAndroidActivity());
  if (!env || !activity) return false;

  jclass activityCls = env->GetObjectClass(activity);
  jmethodID getAssets = env->GetMethodID(activityCls, "getAssets",
                                         "()Landroid/content/res/AssetManager;");
  if (!getAssets) {
    env->ExceptionClear();
    env->DeleteLocalRef(activityCls);
    return false;
  }
  jobject mgrObj = env->CallObjectMethod(activity, getAssets);
  AAssetManager* mgr = mgrObj ? AAssetManager_fromJava(env, mgrObj) : nullptr;

  bool ok = false;
  if (mgr) {
    AAsset* asset = AAssetManager_open(mgr, path.c_str(), AASSET_MODE_BUFFER);
    if (asset) {
      const off_t len = AAsset_getLength(asset);
      if (len > 0) {
        out.resize(static_cast<size_t>(len));
        ok = AAsset_read(asset, out.data(), static_cast<size_t>(len)) == len;
      }
      AAsset_close(asset);
    }
  }
  if (!ok) out.clear();
  if (mgrObj) env->DeleteLocalRef(mgrObj);
  env->DeleteLocalRef(activityCls);
  return ok;
}

}  // namespace urfa

#else

#include <SDL3/SDL.h>

namespace urfa {
// Masaüstü: önce çalıştırılabilir dosyanın yanındaki assets/, sonra çalışma dizinindeki assets/.
// Android'de yol APK içindeki assets/ kökünden verilir (aynı göreli yol).
bool readAssetFile(const std::string& path, std::vector<uint8_t>& out) {
  const char* base = SDL_GetBasePath();  // SDL3: sahipliği SDL'dedir, serbest bırakılmaz
  if (base && readFile(std::string(base) + "assets/" + path, out)) return true;
  return readFile("assets/" + path, out);
}
}  // namespace urfa

#endif
