#include <stdarg.h>
#include <WiFi.h>
#include "esp_log.h"
#include <Arduino.h>
#include <DHT.h>

#include <WiFi.h>

// Define the onboard LED pin for ESP32
#define LED_PIN 22

const char *ssid = "BestDay";		   // <-- Set your WiFi SSID here
const char *password = "inthespinner"; // <-- Set your WiFi password here

// Variable to store the HTTP request
String header;

// Set web server port number to 80
WiFiServer server(80);

DHT dht(4, DHT11); // Initialize DHT sensor on pin 4 as DHT22

bool ledState = false; // Variable to store the LED state

void initServer()
{
	// Connect to home WiFi network
	Serial.print("Connecting to WiFi SSID: ");
	Serial.println(ssid);
	WiFi.mode(WIFI_STA);
	WiFi.begin(ssid, password);

	// Wait for connection
	while (WiFi.status() != WL_CONNECTED)
	{
		delay(500);
		Serial.print(".");
	}
	Serial.println("");
	Serial.println("WiFi connected.");
	Serial.print("IP address: ");
	Serial.println(WiFi.localIP());
	server.begin();
}

void setup()
{
	Serial.begin(115200);	  // Start serial communication at 115200 baud
	pinMode(LED_PIN, OUTPUT); // Initialize the LED pin as an output
	dht.begin();			  // Start the DHT sensor
	delay(2000);			  // Wait for sensor to stabilize
	Serial.println("DHT22 sensor initialized.");

	// Set ESP-IDF log level to verbose and output to Serial
	esp_log_level_set("*", ESP_LOG_VERBOSE); // Log everything

	initServer();
}

void oldloop()
{
	float temp = dht.readTemperature(true);
	if (isnan(temp))
	{
		Serial.println("Failed to read from DHT sensor!");
	}
	else
	{
		Serial.print("Temperature: ");
		Serial.print(temp);
		Serial.println(" °F");
	}
	if (ledState)
	{
		digitalWrite(LED_PIN, HIGH); // Turn the LED on
	}
	else
	{
		digitalWrite(LED_PIN, LOW); // Turn the LED off
	}
	delay(1000);
}

void loop()
{
	WiFiClient client = server.available(); // Listen for incoming clients

	if (ledState)
	{
		digitalWrite(LED_PIN, HIGH); // Turn the LED on
	}
	else
	{
		digitalWrite(LED_PIN, LOW); // Turn the LED off
	}

	if (client)
	{ // If a new client connects,
		// currentTime = millis();
		// previousTime = currentTime;
		Serial.println("New Client."); // print a message out in the serial port
		String currentLine = "";	   // make a String to hold incoming data from the client
		while (client.connected())
		{ // loop while the client's connected
			//   currentTime = millis();
			float temp = dht.readTemperature(true);
			if (client.available())
			{							// if there's bytes to read from the client,
				char c = client.read(); // read a byte, then
				Serial.write(c);		// print it out the serial monitor
				header += c;
				if (c == '\n')
				{ // if the byte is a newline character
					// if the current line is blank, you got two newline characters in a row.
					// that's the end of the client HTTP request, so send a response:
					if (currentLine.length() == 0)
					{
						// HTTP headers always start with a response code (e.g. HTTP/1.1 200 OK)
						// and a content-type so the client knows what's coming, then a blank line:
						client.println("HTTP/1.1 200 OK");
						client.println("Content-type:text/html");
						client.println("Connection: close");
						client.println();

						// turns the GPIOs on and off
						if (header.indexOf("GET /led/on") >= 0)
						{
							Serial.println("LED on");
							ledState = true;
						}
						else if (header.indexOf("GET /led/off") >= 0)
						{
							Serial.println("LED off");
							ledState = false;
						}
						// Display the HTML web page
						client.println("<!DOCTYPE html><html>");
						client.println("<head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">");
						client.println("<link rel=\"icon\" href=\"data:,\">");
						// CSS to style the on/off buttons
						client.println("<style>html { font-family: Helvetica; display: inline-block; margin: 0px auto; text-align: center;}");
						client.println(".button { background-color: #4CAF50; border: none; color: white; padding: 16px 40px;");
						client.println("text-decoration: none; font-size: 30px; margin: 2px; cursor: pointer;}");
						client.println(".button2 {background-color: #555555;}</style></head>");

						// Web Page Heading
						client.println("<body><h1>ESP32 Web Server</h1>");

						// Print current temperature in Fahrenheit
						if (isnan(temp))
						{
							client.println("<p><b>Temperature: Error reading from DHT sensor!</b></p>");
						}
						else
						{
							client.print("<p><b>Temperature: ");
							client.print(temp);
							client.println(" &deg;F</b></p>");
						}

						// Display current state, and ON/OFF buttons for LED
						String ledDisplay = ledState ? "on" : "off";
						client.println("<p>LED - State " + ledDisplay + "</p>");
						// If the led is off, it displays the ON button
						if (!ledState)
						{
							client.println("<p><a href=\"/led/on\"><button class=\"button\">ON</button></a></p>");
						}
						else
						{
							client.println("<p><a href=\"/led/off\"><button class=\"button button2\">OFF</button></a></p>");
						}

						// The HTTP response ends with another blank line
						client.println();
						// Break out of the while loop
						break;
					}
					else
					{ // if you got a newline, then clear currentLine
						currentLine = "";
					}
				}
				else if (c != '\r')
				{					  // if you got anything else but a carriage return character,
					currentLine += c; // add it to the end of the currentLine
				}
			}
		}
		// Clear the header variable
		header = "";
		// Close the connection
		client.stop();
		Serial.println("Client disconnected.");
		Serial.println("");
	}
}