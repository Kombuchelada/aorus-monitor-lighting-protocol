// A stand-in for hidapi, so the driver can be compiled and run with no device and no
// OpenRGB: check-reports.cpp defines these and records what the driver sends.
#pragma once

#include <cstddef>

struct hid_device_;
typedef struct hid_device_ hid_device;

int  hid_send_feature_report(hid_device* dev, const unsigned char* data, size_t length);
int  hid_get_feature_report(hid_device* dev, unsigned char* data, size_t length);
void hid_close(hid_device* dev);
