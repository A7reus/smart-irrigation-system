#pragma once
// Copy this file to wifi_secrets.h and edit the copy. Git ignores wifi_secrets.h, so
// your password isn't uploaded. Without a copy, the values below are used.

// Your Wi-Fi network (2.4 GHz). Leave the name empty to skip it.
#define WIFI_NAME     ""
#define WIFI_PASSWORD ""

// Used when the network above is empty or can't be reached: the ESP32 makes its
// own Wi-Fi network. Connect to it and open http://192.168.4.1
#define AP_NAME     "Smart-Irrigation"
#define AP_PASSWORD "irrigation123"  // at least 8 characters
