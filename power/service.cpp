#define LOG_TAG "android.hardware.power@1.0-service.825xpro"

#include <android/hardware/power/1.0/IPower.h>
#include <hardware/hardware.h>
#include <hardware/power.h>
#include <hidl/HidlTransportSupport.h>
#include <log/log.h>

#include "Power.h"

using android::OK;
using android::sp;
using android::status_t;
using android::hardware::configureRpcThreadpool;
using android::hardware::joinRpcThreadpool;
using android::hardware::power::V1_0::IPower;
using android::hardware::power::V1_0::implementation::Power;

int main() {
    const hw_module_t* hw_module = nullptr;
    power_module_t* power_module = nullptr;
    int err = hw_get_module(POWER_HARDWARE_MODULE_ID, &hw_module);
    if (err) {
        ALOGE("hw_get_module %s failed: %d", POWER_HARDWARE_MODULE_ID, err);
        return 1;
    }

    if (!hw_module->methods || !hw_module->methods->open) {
        power_module = reinterpret_cast<power_module_t*>(const_cast<hw_module_t*>(hw_module));
    } else {
        err = hw_module->methods->open(hw_module, POWER_HARDWARE_MODULE_ID,
                                       reinterpret_cast<hw_device_t**>(&power_module));
        if (err) {
            ALOGE("Failed to open legacy power HAL: %d", err);
            return 1;
        }
    }

    sp<IPower> service = new Power(power_module);
    configureRpcThreadpool(1, true /*callerWillJoin*/);
    status_t status = service->registerAsService();
    if (status != OK) {
        ALOGE("Could not register Power HAL 1.0 service: %d", status);
        return 1;
    }

    ALOGI("Power HAL 1.0 service ready.");
    joinRpcThreadpool();
    ALOGE("Power HAL 1.0 service exited unexpectedly.");
    return 1;
}
