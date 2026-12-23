// my_wifi.h
#pragma once
void wifi_init();
void connectWiFi(const char *ssid, const char *password);
void wifi_save(const char *ssid, const char *password);