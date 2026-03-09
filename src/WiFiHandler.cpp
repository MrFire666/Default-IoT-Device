#include "WiFiHandler.h"

WiFiHandler::WiFiHandler()
{
	EEPROM.begin((MAX_SSID_SIZE + MAX_PASSWORD_SIZE) * MAX_WIFI);
	
	ReadWiFi();
	FindAndConnect();
	
	return;
}

//Should be called every second
void WiFiHandler::Handler()
{
	if((wifiChoice != eSelfhost) && !WiFi.isConnected())
	{
		Serial.println("Lost WiFi connection");
		Connected = false;

		//Will choose the next all available stored network every time we call, failover to selfhost
		FindAndConnect();
	}

	if((wifiChoice == eSelfhost) && (WIFI_SELFHOST_EXIT_S != 0U))
	{
		if(SelfhostTimer++ >= WIFI_SELFHOST_EXIT_S)
		{
			SelfhostTimer = 0U;
			FindAndConnect();
		}
	}
}

void WiFiHandler::FindAndConnect()
{
	Scan();
	
	if (wifiChoice == eSelfhost)
	{
		StartHost();
	} else
	{
		Connect();
	}
}

void WiFiHandler::Disconnect()
{
	WiFi.disconnect();
	Connected = false;
	Serial.println("The WiFi is disconnected");
}

void WiFiHandler::AddWiFi(String SSID, String Password)
{
	if((SSID.length() > 0) && (Password.length() > 0) &&
		(SSID.length() < MAX_SSID_SIZE) && (Password.length() < MAX_PASSWORD_SIZE))
	{
		strcpy(storedWiFi[ssidTotal].ssid, SSID.c_str());
		strcpy(storedWiFi[ssidTotal].password, Password.c_str());

		storedWiFi[ssidTotal].available = false;
		ssidTotal++;
		
		WriteWiFi();
	}
}

void WiFiHandler::RemoveWiFi(uint8_t index)
{
	for(; index < (ssidTotal - 1); index++)
	{
		strcpy(storedWiFi[index].ssid, storedWiFi[index + 1].ssid);
		strcpy(storedWiFi[index].password, storedWiFi[index + 1].password);
		storedWiFi[index].available = storedWiFi[index + 1].available;
	}
	ssidTotal--;

	WriteWiFi();
}


void WiFiHandler::ReadWiFi()
{
	int address = 0;
	
	ssidTotal = EEPROM.read(address++);
	Serial.println("Reading " + String(ssidTotal) + " SSIDs: ");

	if(ssidTotal <= MAX_WIFI)
	{
		for(uint8_t ssidNr = 0; ssidNr < ssidTotal; ssidNr++)
		{
			int index;
			for (index = 0; ((storedWiFi[ssidNr].ssid[index] = EEPROM.read(address)) != '\0') && (index < MAX_SSID_SIZE); index++, address++) {
				Serial.print(storedWiFi[ssidNr].ssid[index]);
			}
			storedWiFi[ssidNr].ssid[index] = '\0';
			address++;
			Serial.print(":");
			
			for (index = 0; ((storedWiFi[ssidNr].password[index] = EEPROM.read(address)) != '\0') && (index < MAX_PASSWORD_SIZE); index++, address++) {
				Serial.print(storedWiFi[ssidNr].password[index]);
			}
			storedWiFi[ssidNr].password[index] = '\0';
			storedWiFi[ssidNr].available = false;
			address++;
			Serial.println();
		}
	}else
	{
		Serial.println("Error: invalid amount of SSIDs stored, rewriting stored SSIDs");
		ReWriteStorage();
	}
}

void WiFiHandler::ReWriteStorage()
{
	ssidTotal = 0U;
	WriteWiFi();
}

void WiFiHandler::WriteWiFi()
{
	int address = 0;
	EEPROM.write(address++, ssidTotal);
	for(uint8_t ssidNr = 0; ssidNr < ssidTotal; ssidNr++)
	{
		for (int i = 0; (storedWiFi[ssidNr].ssid[i] != '\0') && (i < MAX_SSID_SIZE); i++, address++) {
			EEPROM.write(address, storedWiFi[ssidNr].ssid[i]);
		}
		EEPROM.write(address++, '\0');
		
		for (int i = 0; (storedWiFi[ssidNr].password[i] != '\0') && (i < MAX_PASSWORD_SIZE); i++, address++) {
			EEPROM.write(address, storedWiFi[ssidNr].password[i]);
		}
		EEPROM.write(address++, '\0');
	}

	EEPROM.commit();
}


void WiFiHandler::Scan()
{
	wifiChoice = eSelfhost;

	Serial.println("Scanning for networks...");
	int availableAmount = WiFi.scanNetworks();
	Serial.println("Found " + String(availableAmount) + " network(s)");
		
	for(int foundIndex = 0; foundIndex < availableAmount; foundIndex++){
		
		Serial.print("Network #" + String(foundIndex + 1) + ": " + WiFi.SSID(foundIndex) + " " + String(WiFi.RSSI(foundIndex)));
		
		if(strcmp(DefaultSSID, WiFi.SSID(foundIndex).c_str()) == 0) 
		{
			wifiChoice = eDefaultSSID;
			Serial.println(" [This is the Default, I will use this]");

		} else
		{
			for(uint8_t storedIndex = 0U; storedIndex < ssidTotal; storedIndex++)
			{
				if(strcmp(storedWiFi[storedIndex].ssid, WiFi.SSID(foundIndex).c_str()) == 0)
				{
					storedWiFi[storedIndex].available = true;
					
					if(wifiChoice != eDefaultSSID)
					{
						wifiChoice = eStoredSSID;
					}
					Serial.print(" [I know this one!]");
					break;
				}
			}
			Serial.println();
		}	
	}
	
	return;

}

int WiFiHandler::Connect()
{	
	static uint8_t storedIndex = 0U;
	char SSID[MAX_SSID_SIZE];
	char PASSWORD[MAX_PASSWORD_SIZE];

	Serial.println("Disconnecting and setting WiFi mode");
	
	WiFi.disconnect();
	
	if(wifiChoice == eSelfhost){
		Serial.println("Shouldn't have come here.");
		return -1;
	}else if(wifiChoice == eDefaultSSID)
	{
		strcpy(SSID, DefaultSSID);
		strcpy(PASSWORD, DefaultPASSWORD);
	}else if(wifiChoice == eStoredSSID)
	{
		for(;storedIndex <= ssidTotal; storedIndex++)
		{
			if(storedWiFi[storedIndex].available == true)
			{
				strcpy(SSID, storedWiFi[storedIndex].ssid);
				strcpy(PASSWORD, storedWiFi[storedIndex].password);
				storedIndex++;
				break;
			}

			//Selfhost if we reached the last entry
			if(storedIndex >= ssidTotal)
			{
				storedIndex = 0U;
				wifiChoice = eSelfhost;
				StartHost();
				return -1;
			}
		}
	}

	Serial.println("Connecting to SSID #" + String(storedIndex) + ": " + String(SSID) + ":" + String(PASSWORD));
	
	WiFi.mode(WIFI_STA);
	WiFi.setHostname(Hostname); //define hostname
	WiFi.begin(SSID, PASSWORD);
	
	int Timeout = 0;
	
	while (WiFi.status() != WL_CONNECTED && Timeout < WIFI_CONNECTION_TIMEOUT_S) {
		Serial.print(".");
		delay(1000);
		
		Timeout++;
	}
	
	if(Timeout >= WIFI_CONNECTION_TIMEOUT_S){
		
		Serial.println("Failed to connect");
		
		return -1;
	}else
	{
		Connected = true;
		Serial.print("My IP is: ");
		Serial.println(WiFi.localIP());
		return 1;
	}
	
}

void WiFiHandler::StartHost()
{
	Serial.println("Start hosting a new network");
	
	WiFi.disconnect();
	WiFi.mode(WIFI_AP);
	WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE, INADDR_NONE);
	WiFi.setHostname(Hostname);
	WiFi.softAP(DefaultSSID, DefaultPASSWORD);
	Serial.print("My IP is: ");
	Serial.println(WiFi.softAPIP());
}