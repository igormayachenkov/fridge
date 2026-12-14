void initWiFi(const char* ssid, const char* pass);
void connectWiFi(uint16_t reconnection_interval_seconds);
void disconnectWiFi();
bool isWifiConnected();
