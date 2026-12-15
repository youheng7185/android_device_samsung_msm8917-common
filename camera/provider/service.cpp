/*
 * Copyright 2019 The Android Open Source Project
 * Copyright 2021 The LineageOS Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#define LOG_TAG "android.hardware.camera.provider@2.5-service.samsung"

#include <android/hardware/camera/provider/2.5/ICameraProvider.h>
#include <binder/ProcessState.h>
#include <hidl/HidlLazyUtils.h>
#include <hidl/HidlTransportSupport.h>
#include <log/log.h>
#include <unistd.h>

#include <cstdlib>
#include <cstring>
#include <sys/system_properties.h>

#include "CameraProvider_2_5.h"
#include "SamsungCameraProvider.h"

using android::status_t;
using android::hardware::camera::provider::V2_5::ICameraProvider;

int main(int argc, char** argv) {
  using namespace android::hardware::camera::provider::V2_5::implementation;

  (void)argc;

  if (getenv("SAMSUNG_CAMERA_SHIM") == nullptr) {
    setenv("LD_PRELOAD",
           "/system/vendor/lib/libshim_qcamerad.so:/system/vendor/lib/libcamshim.so", 1);
    setenv("SAMSUNG_CAMERA_SHIM", "1", 1);
    execv("/proc/self/exe", argv);
    ALOGE("Failed to re-exec with libcamshim");
    return 1;
  }

  ALOGI("CameraProvider@2.5 legacy service is starting.");

  char qcamera_state[PROP_VALUE_MAX] = {};
  for (int i = 0; i < 200; i++) {
    if (__system_property_get("init.svc.qcamerasvr", qcamera_state) > 0 &&
        strcmp(qcamera_state, "running") == 0) {
      break;
    }
    usleep(100000);
  }
  ALOGI("qcamerasvr state=%s, waiting for sensor probes", qcamera_state);
  sleep(2);

  ::android::hardware::configureRpcThreadpool(/*threads*/ HWBINDER_THREAD_COUNT,
                                              /*willJoin*/ true);

  ::android::sp<ICameraProvider> provider =
      new CameraProvider<SamsungCameraProvider>();

  status_t status = provider->registerAsService("legacy/0");
  LOG_ALWAYS_FATAL_IF(status != android::OK,
                      "Error while registering provider service: %d", status);

  __system_property_set("vendor.camera.provider.ready", "1");

  ::android::hardware::joinRpcThreadpool();

  return 0;
}
