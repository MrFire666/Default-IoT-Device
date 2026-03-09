#ifndef HTMLServer_h
#define HTMLServer_h

#include "WiFiHandler.h"
#include <ESP8266WiFi.h>


class HTMLServer{
	
	public:
	
		HTMLServer(WiFiHandler *wifi);

		void ListenForClient();
		
	private:
	
	WiFiHandler *pWiFi;
	WiFiServer *pServer;
	WiFiClient client;

	void ProcessRequest(String request);
	void SendHeader();
	void SendEnd();
	void SendStoredWiFi();

};

#endif