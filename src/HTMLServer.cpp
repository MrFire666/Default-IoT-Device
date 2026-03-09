#include "HTMLServer.h"

HTMLServer::HTMLServer(WiFiHandler *wifi)
{
	pWiFi = wifi;
	pServer = new WiFiServer(80);
	pServer->begin();
}

void HTMLServer::ListenForClient()
{
	client = pServer->accept();
	if(client)
	{
		Serial.println("New Client");
		digitalWrite(LED_BUILTIN, false);//LED is inverted
		String request = "";

		while(client.available())
		{
			char read = client.read();
			request.concat(read);
		}
		
		client.println("HTTP/1.1 200 OK");
		client.println("Content-type:text/html");
		client.println("Connection: close");
		client.println();
		
		ProcessRequest(request);

		SendHeader();
		SendStoredWiFi();
		SendEnd();
		digitalWrite(LED_BUILTIN, true);//LED is inverted
	}
}

void HTMLServer::ProcessRequest(String request)
{
	int position = 0;
	if((position = request.lastIndexOf("SSID=")) > 0)
	{
		String SSID = request.substring(position + 5, request.indexOf("&", position));
		String Password = request.substring(request.indexOf("Password=", position) + 9, request.indexOf("\r", position));

		//Cleanup utf-8 shite
		SSID.replace("+", " ");
		position = SSID.indexOf("%");
		while(position > 0)
		{
			SSID[position] = strtoumax(SSID.substring(position + 1, position + 3).c_str(), NULL, 16);
			SSID.remove(position + 1, 2);
			
			position = SSID.indexOf("%", position + 1);
		}

		Password.replace("+", " ");
		position = Password.indexOf("%");
		while(position > 0)
		{
			Password[position] = strtoumax(Password.substring(position + 1, position + 3).c_str(), NULL, 16);
			Password.remove(position + 1, 2);
			
			position = Password.indexOf("%", position + 1);
		}
		

		Serial.print("New SSID: " + SSID);
		Serial.println(" and password: " + Password);
		pWiFi->AddWiFi(SSID, Password);
	}
	else if((position = request.lastIndexOf("Del=")) > 0)
	{
		uint8_t index = request.substring(position + 4, request.indexOf("\r", position)).toInt();
		Serial.println("Deleting number " + String(index));
		pWiFi->RemoveWiFi(index);
	}
}


void HTMLServer::SendHeader()
{
	client.println("<!DOCTYPE html>");
	client.println("<head><meta charset=\"UTF-8\"><title>ESP Stuff</title><style>label{display:inline-block;font-size:64px;width:369px;}input{font-size:48px;}button{font-size:48px}form{font-size:64px}</style></head>");
	client.println("<body>");
	client.println("<form method=\"post\">");
	client.println("<label>SSID:</label>");
	client.println("<input name=\"SSID\"required><br>");
	client.println("<label>Password:</label>");
	client.println("<input name=\"Password\"required><br>");
	client.println("<button>Submit</button>");
	client.println("</form>");
	client.println("<br><br>");
}

void HTMLServer::SendEnd()
{
	client.println("</body></html>");
}

void HTMLServer::SendStoredWiFi()
{
	WiFiHandler::WiFiStruct wifiStruct[WiFiHandler::MAX_WIFI];
	uint8_t totalWiFi = pWiFi->GetWiFi(wifiStruct);
		
	for(uint8_t index = 0U; index < totalWiFi; index++)
	{
		client.println("<form method=\"post\"><button>Delete</button> #" + String(index + 1) + " " + wifiStruct[index].ssid + ":" + wifiStruct[index].password + "<input type=\"hidden\"value=\"" + String(index) + "\"name=\"Del\"></form>");
	}
}