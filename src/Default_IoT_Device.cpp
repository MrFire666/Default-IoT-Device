
//#include <PubSubClient.h>
//#include <WiFiUdp.h>

#include <Arduino.h>
#include "WiFiHandler.h"
#include "HTMLServer.h"

static const uint8_t MAIN_LOOP_DELAY_MS = 10U;

void setup()
{
	Serial.begin(115200);
	Serial.println();
	Serial.println("AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA");
	pinMode(LED_BUILTIN, OUTPUT);
	digitalWrite(LED_BUILTIN, true);
}


void loop()
{
	WiFiHandler WiFi_Handling;
	HTMLServer Server(&WiFi_Handling);

	uint8_t secondTimer = 0U;
	
	while(true)
	{
		//Crude second timer
		if(secondTimer++ >= (1000 / MAIN_LOOP_DELAY_MS))
		{
			WiFi_Handling.Handler();
		}

		Server.ListenForClient();

		delay(MAIN_LOOP_DELAY_MS);
	}
}