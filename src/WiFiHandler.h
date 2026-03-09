#ifndef WiFiHandler_h
#define WiFiHandler_h

#include <EEPROM.h>
//#include <WiFi.h>
#include <ESP8266WiFi.h>

class WiFiHandler
{
	
	public:
	
		static const uint8_t MAX_WIFI = 20U;
		static const uint8_t MAX_SSID_SIZE = 20U;
		static const uint8_t MAX_PASSWORD_SIZE = 30U;

		static const uint8_t WIFI_CONNECTION_TIMEOUT_S = 20U;
		static const uint16_t WIFI_SELFHOST_EXIT_S = 5 * 60; //0 for no selfhost exit

		struct WiFiStruct 
		{
			char ssid[MAX_SSID_SIZE] = "";
			char password[MAX_PASSWORD_SIZE] = "";
			bool available = false;
		};

		WiFiHandler();
		
		bool GetConnectStatus(){ return Connected; }
		void Handler();
		uint8_t GetWiFi(WiFiStruct *pStruct){memcpy(pStruct, storedWiFi, sizeof(storedWiFi)); return ssidTotal;}
		void FindAndConnect();
		void Disconnect();

		void AddWiFi(String SSID, String Password);
		void RemoveWiFi(uint8_t index);
	

	private:

		enum eWiFiChoice
		{
			eSelfhost,
			eDefaultSSID,
			eStoredSSID,
		}wifiChoice;
	
		
		uint8_t ssidTotal = 0U;
		WiFiStruct storedWiFi[MAX_WIFI];
		
		const char DefaultSSID[14] = "FBI party van";
		const char DefaultPASSWORD[16] = "FBI watches you";
		const char Hostname[17] = "DefaultIoTDevice";

		bool Connected = false;
		uint16_t SelfhostTimer = 0U;
		
		void ReadWiFi();
		void ReWriteStorage();
		void WriteWiFi();

		void Scan();
		int Connect();
		void StartHost();
};
#endif