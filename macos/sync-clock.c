// Build on macOS: clang -framework IOKit -framework CoreFoundation sync-clock.c -o sync-clock
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/hid/IOHIDManager.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "clock-report.h"

enum { VIAL_PREFIX = 0xfe, SYNC_INTERVAL_SECONDS = 5 };

static uint8_t input[SOFLE_CLOCK_REPORT_SIZE];
static uint8_t reply[SOFLE_CLOCK_REPORT_SIZE];
static bool received;

static void receive_report(void *context, IOReturn status, void *sender,
                           IOHIDReportType type, uint32_t report_id,
                           uint8_t *report, CFIndex length) {
    (void)context;
    (void)sender;
    (void)type;
    (void)report_id;
    if (status == kIOReturnSuccess && length == sizeof reply) {
        memcpy(reply, report, sizeof reply);
        received = true;
        CFRunLoopStop(CFRunLoopGetCurrent());
    }
}

static bool exchange(IOHIDDeviceRef device, const uint8_t *report) {
    received = false;
    if (IOHIDDeviceSetReport(device, kIOHIDReportTypeOutput, 0,
                            report, SOFLE_CLOCK_REPORT_SIZE) != kIOReturnSuccess) {
        return false;
    }
    CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.5, false);
    return received;
}

static bool send_clock(IOHIDManagerRef manager, const struct tm *local) {
    CFSetRef devices = IOHIDManagerCopyDevices(manager);
    if (devices == NULL) {
        return false;
    }
    if (CFSetGetCount(devices) != 1) {
        CFRelease(devices);
        return false;
    }
    IOHIDDeviceRef device;
    CFSetGetValues(devices, (const void **)&device);
    if (IOHIDDeviceOpen(device, kIOHIDOptionsTypeNone) != kIOReturnSuccess) {
        CFRelease(devices);
        return false;
    }

    IOHIDDeviceRegisterInputReportCallback(device, input, sizeof input, receive_report, NULL);
    IOHIDDeviceScheduleWithRunLoop(device, CFRunLoopGetCurrent(), kCFRunLoopDefaultMode);
    const uint8_t identify[SOFLE_CLOCK_REPORT_SIZE] = {VIAL_PREFIX, 0};
    const uint8_t uid[] = {0x05, 0xcd, 0x9f, 0x8a, 0xf4, 0xdf, 0xde, 0xb2};
    const uint8_t report[SOFLE_CLOCK_REPORT_SIZE] = {
        SOFLE_CLOCK_COMMAND, SOFLE_CLOCK_MARKER, local->tm_hour, local->tm_min,
        local->tm_mday, local->tm_mon + 1,
    };
    bool ok = exchange(device, identify) && memcmp(reply + 4, uid, sizeof uid) == 0 &&
              exchange(device, report) && memcmp(reply, report, 6) == 0 &&
              reply[6] == SOFLE_CLOCK_ACK;
    IOHIDDeviceUnscheduleFromRunLoop(device, CFRunLoopGetCurrent(), kCFRunLoopDefaultMode);
    IOHIDDeviceClose(device, kIOHIDOptionsTypeNone);
    CFRelease(devices);
    return ok;
}

static IOHIDManagerRef sofle_manager(void) {
    IOHIDManagerRef manager = IOHIDManagerCreate(kCFAllocatorDefault, kIOHIDOptionsTypeNone);
    const CFStringRef keys[] = {CFSTR(kIOHIDVendorIDKey), CFSTR(kIOHIDProductIDKey),
                                CFSTR(kIOHIDPrimaryUsagePageKey), CFSTR(kIOHIDPrimaryUsageKey)};
    const int ids[] = {0xfc32, 0x0287, 0xff60, 0x61};
    CFMutableDictionaryRef match = CFDictionaryCreateMutable(kCFAllocatorDefault, 4,
        &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    for (size_t i = 0; i < sizeof ids / sizeof ids[0]; ++i) {
        CFNumberRef value = CFNumberCreate(kCFAllocatorDefault, kCFNumberIntType, &ids[i]);
        CFDictionarySetValue(match, keys[i], value);
        CFRelease(value);
    }
    IOHIDManagerSetDeviceMatching(manager, match);
    CFRelease(match);
    return manager;
}

int main(int argc, char **argv) {
    bool once = argc == 2 && strcmp(argv[1], "--once") == 0;
    if (argc > 1 && !once) {
        fprintf(stderr, "Usage: %s [--once]\n", argv[0]);
        return 2;
    }
    IOHIDManagerRef manager = sofle_manager();
    do {
        time_t now = time(NULL);
        struct tm local;
        bool ok = localtime_r(&now, &local) != NULL && send_clock(manager, &local);
        if (once) {
            CFRelease(manager);
            if (!ok) {
                fputs("The Sofle clock did not acknowledge the update.\n", stderr);
            }
            return ok ? 0 : 1;
        }
        // Refresh the HID matcher after a failed exchange, including unplug or wake.
        if (!ok) {
            CFRelease(manager);
            manager = sofle_manager();
        }
        sleep(SYNC_INTERVAL_SECONDS);
    } while (true);
}
