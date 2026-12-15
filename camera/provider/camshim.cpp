/*
 * Copyright (C) 2026 The LineageOS Project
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

#include <cstddef>

namespace android {

class String16;

class CallStack {
  public:
    CallStack(const char*, int);
    ~CallStack();
};

class PermissionCache {
  public:
    int checkPermission(const String16&, int, unsigned int);
};

class DisplayEventReceiver {
  public:
    struct Event {};

    DisplayEventReceiver();
    ~DisplayEventReceiver();
    int initCheck() const;
    int getFd() const;
    int setVsyncRate(unsigned int);
    int getEvents(Event*, unsigned int);
};

class Fence {
  public:
    ~Fence();
};

struct CameraParameters {
    static const char OIS_ON_STILL[];
    static const char OIS_ON_VIDEO[];
    static const char OIS_ON_ZOOM[];
    static const char OIS_ON_SINE_X[];
    static const char OIS_ON_SINE_Y[];
    static const char OIS_CENTERING[];
};

const char CameraParameters::OIS_ON_STILL[] = "still";
const char CameraParameters::OIS_ON_VIDEO[] = "video";
const char CameraParameters::OIS_ON_ZOOM[] = "zoom";
const char CameraParameters::OIS_ON_SINE_X[] = "sine_x";
const char CameraParameters::OIS_ON_SINE_Y[] = "sine_y";
const char CameraParameters::OIS_CENTERING[] = "center";

CallStack::CallStack(const char*, int) {}
CallStack::~CallStack() {}

int PermissionCache::checkPermission(const String16&, int, unsigned int) {
    return 0;
}

DisplayEventReceiver::DisplayEventReceiver() {}
DisplayEventReceiver::~DisplayEventReceiver() {}

int DisplayEventReceiver::initCheck() const {
    return 0;
}

int DisplayEventReceiver::getFd() const {
    return -1;
}

int DisplayEventReceiver::setVsyncRate(unsigned int) {
    return 0;
}

int DisplayEventReceiver::getEvents(Event*, unsigned int) {
    return 0;
}

Fence::~Fence() {}

}  // namespace android

extern "C" void _ZN7android13AppOpsManagerC1Ev() {}
extern "C" int _ZN7android13AppOpsManager18permissionToOpCodeERKNS_8String16E(
        const void*) {
    return -1;
}
extern "C" void* _ZN7android21IPermissionController11asInterfaceERKNS_2spINS_7IBinderEEE(
        const void*) {
    return nullptr;
}
extern "C" char* _Z35eglQueryStringImplementationANDROIDPvi(void*, int) {
    return nullptr;
}
