#include <ESP8266HTTPClient.h>
#include <Arduino.h>
#if defined(ESP32)
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif
#include <ESP8266WiFi.h>
#include <ESP_Mail_Client.h>
#include <ESP8266HTTPClient.h>
#include <SPI.h>
#include <MFRC522.h>
#include <EEPROM.h>
#include <Wire.h>


#define RST_PIN         5           // Configurable, see typical pin layout above RC522
#define SS_PIN          4          // Configurable, see typical pin layout above  RC522
#define trigPin         10   
#define echoPin         0

#define trigPin1        16   
#define echoPin1        15
  

const char* ssid = "Rajvardhan";                   // your wireless network name (SSID)
const char* password = "1234567890";             // your Wi-Fi network password

/* The SMTP Session object used for Email sending */
SMTPSession smtp;
SMTPSession smtp1;

long duration,duration1; 
int distance, distance1,distanceInch,Dal=0,Atta=0;
static int CNT=0,CNT1=0;
int state1 = 0,state2 = 0,state3 = 0,state4 = 0;


WiFiClient client;

const int channelID = 3024281;
String writeAPIKey = "TZ1O9FB3OWV4DQ6S";          // write API key for your ThingSpeak Channel
const char* server = "api.thingspeak.com";
const int postingInterval = 15 * 1000;           // post data every 15 seconds

MFRC522 mfrc522(SS_PIN, RST_PIN);                  // Create MFRC522 instance
/* Callback function to get the Email sending status */
SMTP_Message message;
Session_Config session;

void setup()
{
  Serial.begin(115200);
  Serial.println();
  Wire.begin();  
  while (!Serial);                              
  SPI.begin();                                 // Init SPI bus
  mfrc522.PCD_Init();                         // Init MFRC522
  delay(4);                                  // Optional delay. Some board do need more time after init to be ready, see Readme
  mfrc522.PCD_DumpVersionToSerial();        // Show details of PCD - MFRC522 Card Reader details
  Serial.print("Connecting to wifi");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) 
  {
    Serial.println(".");
    delay(500);
  }
  Serial.println("");
  Serial.println("WiFi connected.");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());
  Serial.println();
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  pinMode(trigPin1, OUTPUT);
  pinMode(echoPin1, INPUT);
  Serial.println("#### Project Title ####");
  Serial.println("RFID and IOT Based Inventory Management System");
  session.server.host_name = "smtp.gmail.com";
  session.server.port = 465;
  session.login.email = "inventoryproject361@gmail.com";
  session.login.password = "ecqpgybffjbqcprn";
  session.login.user_domain = "";

  message.sender.name = "Inventory System";
  message.sender.email = "rajvardhansinghkumar@gmail.com";
  message.addRecipient("You", "rajvardhansinghkumar@gmail.com");
  message.priority = esp_mail_smtp_priority::esp_mail_smtp_priority_low;
  message.response.notify = true;
  delay (1000);
}

void loop()
{
  RFID_Read();
  delay(500);
}


void postHTTPMessage(String body) 
{
   client.println("POST /update HTTP/1.1");
   client.println("Host: api.thingspeak.com");
   client.println("User-Agent: ESP8266 (nothans)/1.0");
   client.println("Connection: close");
   client.println("X-THINGSPEAKAPIKEY: " + writeAPIKey);
   client.println("Content-Type: application/x-www-form-urlencoded");
   client.println("Content-Length: " + String(body.length()));
   client.println("");
   client.print(body);
}


void sendRackUpdateEmail(const String& itemName, int shelfNo, int count,const String& mgfDate, const String& expDate) 
{
  String body = "<h3>Rack Update</h3>"
                "<p><b>Item:</b> " + itemName + "</p>"
                "<p><b>Shelf:</b> " + String(shelfNo) + "</p>"
                "<p><b>Total Count:</b> " + String(count) + "</p>"
                "<p><b>MFG Date:</b> " + mgfDate + "</p>"
                "<p><b>EXP Date:</b> " + expDate + "</p>";

  message.subject = "Shelf " + String(shelfNo) + " - " + itemName + " Added";
  message.html.content = body.c_str();
  message.html.content_type = "text/html";

  if (!smtp.connect(&session)) return;
  MailClient.sendMail(&smtp, &message);
}

void sendReminderEmail(const String& itemName, int shelfNo,int count) 
{
  String body = "<h3>Reminder: Item Details</h3>"
                "<p><b>Item:</b> " + itemName + "</p>"
                "<p><b>Shelf:</b> " + String(shelfNo) + "</p>"
                "<p><b>Total Count:</b> " + String(count) + "</p>";

  message.subject = "Reminder: " + itemName + " on Shelf " + String(shelfNo);
  message.html.content = body.c_str();
  message.html.content_type = "text/html";

  if (!smtp.connect(&session)) return;
  MailClient.sendMail(&smtp, &message);
}

void RFID_Read() 
{
  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial()) return;

  String content = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    content.concat(String(mfrc522.uid.uidByte[i] < 0x10 ? " 0" : " "));
    content.concat(String(mfrc522.uid.uidByte[i], HEX));
  }
  content.toUpperCase();

  // Card 1
  if (content.substring(1) == "F7 11 7A BB" && CNT < 5)//state1 == 0) 
  {
    CNT++;
    String myString = String(CNT);
    Serial.println("\n");
    Serial.print(CNT);
    Serial.println(" Dal Packet Added to Shelf 1\tMGF Date:23/06/2025\tExpiry Date:30/12/2025");
    sendRackUpdateEmail("Dal Packet", 1, CNT,"23/06/2025", "30/12/2025");
    if (client.connect(server, 80)) {
      String body = "field1=" + myString;
      postHTTPMessage(body);
      delay(1000);
    }
    client.stop();
    delay(postingInterval);
  }

  // Card 2
  else if (content.substring(1) == "11 D8 AA 4B" && CNT < 5)//state1 == 0) 
  {
    CNT++;
    String myString = String(CNT);
    Serial.println("\n");
    Serial.print(CNT);
    Serial.println(" Dal Packet Added to Shelf 1\tMGF Date:23/07/2025\tExpiry Date:30/11/2025");
    sendRackUpdateEmail("Dal Packet", 1, CNT,"23/07/2025", "30/11/2025");
    if (client.connect(server, 80)) {
      String body = "field1=" + myString;
      postHTTPMessage(body);
      delay(1000);
    }
    client.stop();
    delay(postingInterval);
  }

  // Card 3
  else if (content.substring(1) == "E9 05 78 BB" && CNT < 5)//state1 == 0) 
  {
    CNT++;
    String myString = String(CNT);
    Serial.println("\n");
    Serial.print(CNT);
    Serial.println(" Dal Packet Added to Shelf 1\tMGF Date:23/05/2025\tExpiry Date:30/09/2025");
    sendRackUpdateEmail("Dal Packet", 1, CNT,"23/05/2025", "30/09/2025");
    if (client.connect(server, 80)) {
      String body = "field1=" + myString;
      postHTTPMessage(body);
      delay(1000);
    }
    client.stop();
    delay(postingInterval);
    if (CNT == 5) {
      Serial.println("No space to add items to Shelf 1");
    }
  }

  

  // Remove Dal
  if (content.substring(1) == "EC 40 A5 4B" && state2 == 0) 
  {
    Product1();
    delay(2000);
  }

  // Add Atta card 1
  if (content.substring(1) == "73 15 78 BB" && CNT1 < 5)//state3 == 0) 
  {
    CNT1++;
    String myString = String(CNT1);
    Serial.println("\n");
    Serial.print(CNT1);
    Serial.println(" Atta Packet Added to Shelf 2\tMGF Date:23/06/2025\tExpiry Date:30/09/2025");
    sendRackUpdateEmail("Atta Packet", 2, CNT1,"23/06/2025", "30/09/2025");
    if (client.connect(server, 80)) {
      String body = "field3=" + myString;
      postHTTPMessage(body);
      delay(1000);
    }
    client.stop();
    delay(postingInterval);
  }
  //card 2
  else if (content.substring(1) == "93 2F 7A BB" && CNT1 < 5)//state3 == 0) 
  {
    CNT1++;
    String myString = String(CNT1);
    Serial.println("\n");
    Serial.print(CNT1);
    Serial.println(" Atta Packet Added to Shelf 2 \tMGF Date:23/07/2025\tExpiry Date:30/10/2025");
    sendRackUpdateEmail("Atta Packet", 2, CNT1,"23/07/2025", "30/10/2025");
    if (client.connect(server, 80)) {
      String body = "field3=" + myString;
      postHTTPMessage(body);
      delay(1000);
    }
    client.stop();
    delay(postingInterval);
  }
  //card 3
  else if (content.substring(1) == "E6 AE 9C 4B" && CNT1 < 5)//state3 == 0) 
  {
    CNT1++;
    String myString = String(CNT1);
    Serial.println("\n");
    Serial.print(CNT1);
    Serial.println(" Atta Packet Added to Shelf 2 \tMGF Date:3/08/2025\tExpiry Date:30/11/2025");
    sendRackUpdateEmail("Atta Packet", 2, CNT1,"3/08/2025", "30/11/2025");
    if (client.connect(server, 80)) {
      String body = "field3=" + myString;
      postHTTPMessage(body);
      delay(1000);
    }
    client.stop();
    delay(postingInterval);
    if (CNT1 == 5) 
    {
      Serial.println("No space to add items to Shelf 2");
//      state3 = 1;
    }
  }
  // Remove Atta
  if (content.substring(1) == "12 64 A2 4B" && state4 == 0) 
  {
    Product2();
    delay(2000);
  }
}


void Product1()
{
    delay(500);// reading will be taken after ....miliseconds
    String item_rem; 
    Serial.println("\n");
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10); 
    digitalWrite(trigPin, LOW);
    duration = pulseIn(echoPin, HIGH); 
    distance= duration*0.034/2; 
    Serial.print("Current Distance");
    Serial.println(distance);
    delay(1000);
    if (distance <15) 
    {  
      Dal=CNT;
      String item_rem = String(Dal);
      Serial.println("\n");
      Serial.print(Dal); 
      Serial.print("  DAL");
      // sendReminderEmail("Dal Packet", 1, Dal);
      if (client.connect(server, 80)) 
      {
           String body = "field2=";
              body += String(item_rem);             
          postHTTPMessage(body);
          delay(1000);
      }
    client.stop(); 
    delay(postingInterval);
    }
    if (distance >15 && distance <27) 
    {  
      Dal=CNT-1;
      String item_rem = String(Dal);
      Serial.println("\n");
      Serial.print(Dal);
      Serial.print("  DAL"); 
      // sendReminderEmail("Dal Packet", 1, Dal);
      if (client.connect(server, 80)) 
      {
           String body = "field2=";
              body += String(item_rem);             
          postHTTPMessage(body);
          delay(1000);
      }
    client.stop(); 
    delay(postingInterval);
    }
    if (distance >27 && distance <42) 
    {  
      Dal=CNT-2;
      String item_rem = String(Dal);
      Serial.println("\n");
      Serial.print(Dal);
      Serial.print("  DAL"); 
      // sendReminderEmail("Dal Packet", 1, Dal);
      if (client.connect(server, 80)) 
      {
           String body = "field2=";
              body += String(item_rem);             
          postHTTPMessage(body);
          delay(1000);
      }
    client.stop(); 
    delay(postingInterval);
    }
    if (distance >42 && distance <55) 
    {  
      Dal=CNT-3;
      String item_rem = String(Dal);
      Serial.println("\n");
      Serial.print(Dal);
      Serial.print("  DAL"); 
      sendReminderEmail("Dal Packet", 1, Dal);
      if (client.connect(server, 80)) 
      {
           String body = "field2=";
              body += String(item_rem);             
          postHTTPMessage(body);
          delay(1000);
      }
    client.stop(); 
    delay(postingInterval);
    }
    if (distance >55 && distance <67) 
    {  
      Dal=CNT-4;
      String item_rem = String(Dal);
      Serial.println("\n");
      Serial.print(Dal); 
      Serial.print("  DAL");
      // sendReminderEmail("Dal Packet", 1, Dal);
      if (client.connect(server, 80)) 
      {
           String body = "field2=";
              body += String(item_rem);             
          postHTTPMessage(body);
          delay(1000);
      }
    client.stop(); 
    delay(postingInterval);
    }
    if(distance >67)
    {
      Dal= 0; 
      CNT=0;
      String item_rem=String(Dal);
      Serial.println("\n");    
      Serial.print(Dal);
      Serial.print("  DAL");
      // sendReminderEmail("Dal Packet", 1, Dal);
      if (client.connect(server, 80)) 
      {
           String body = "field2=";
              body += String(item_rem);             
          postHTTPMessage(body);
          delay(1000);
      }
    client.stop(); 
    delay(postingInterval);
    }
 }


void Product2()
{
    delay(500);// reading will be taken after ....miliseconds
    String item_rem; 
    Serial.println("\n");
    digitalWrite(trigPin1, LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin1, HIGH);
    delayMicroseconds(10); 
    digitalWrite(trigPin1, LOW);
    duration1 = pulseIn(echoPin1, HIGH); 
    distance1= duration1*0.034/2; 
    Serial.print("Current Distance");
    Serial.println(distance1);
    delay(1000);
    // Change the number for long or short distances.
    if (distance1 <15) 
    {  
      Atta=CNT1;
      String item_rem = String(Atta);
      Serial.println("\n");
      Serial.print(Atta); 
      Serial.print("  Atta");
      // sendReminderEmail("Atta Packet", 2, Atta);
      if (client.connect(server, 80)) 
      {
           String body = "field4=";
              body += String(item_rem);             
          postHTTPMessage(body);
          delay(1000);
      }
    client.stop(); 
    delay(postingInterval);
    }
    if (distance1 >15 && distance1 <27) 
    {  
      Atta=CNT1-1;
      String item_rem = String(Atta);
      Serial.println("\n");
      Serial.print(Atta);
      Serial.print("  Atta"); 
      // sendReminderEmail("Atta Packet", 2, Atta);
      if (client.connect(server, 80)) 
      {
           String body = "field4=";
              body += String(item_rem);             
          postHTTPMessage(body);
          delay(1000);
      }
    client.stop(); 
    delay(postingInterval);
    }
    if (distance1 >27 && distance1 <42) 
    {  
      Atta=CNT1-2;
      String item_rem = String(Atta);
      Serial.println("\n");
      Serial.print(Atta);
      Serial.print("  Atta"); 
      // sendReminderEmail("Atta Packet", 2, Atta);
      if (client.connect(server, 80)) 
      {
           String body = "field4=";
              body += String(item_rem);             
          postHTTPMessage(body);
          delay(1000);
      }
    client.stop(); 
    delay(postingInterval);
    }
    if (distance1 >42 && distance1 <55) 
    {  
      Atta=CNT1-3;
      String item_rem = String(Atta);
      Serial.println("\n");
      Serial.print(Atta);
      Serial.print("  Atta");
      sendReminderEmail("Atta Packet", 2, Atta); 
      if (client.connect(server, 80)) 
      {
           String body = "field4=";
              body += String(item_rem);             
          postHTTPMessage(body);
          delay(1000);
      }
    client.stop(); 
    delay(postingInterval);
    }
    if (distance1 >55 && distance1 <67) 
    {  
      Atta=CNT1-4;
      String item_rem = String(Atta);
      Serial.println("\n");
      Serial.print(Atta); 
      Serial.print("  Atta");
      // sendReminderEmail("Atta Packet", 2, Atta);
      if (client.connect(server, 80)) 
      {
           String body = "field4=";
              body += String(item_rem);             
          postHTTPMessage(body);
          delay(1000);
      }
    client.stop(); 
    delay(postingInterval);
    }
    if(distance1 >67)
    {
      Atta= 0; 
      String item_rem=String(Atta);
      Serial.println("\n");    
      Serial.print(Atta);
      Serial.print("  Atta");
      // sendReminderEmail("Atta Packet", 2, Atta);
      if (client.connect(server, 80)) 
      {
           String body = "field4=";
              body += String(item_rem);             
          postHTTPMessage(body);
          delay(1000);
      }
    client.stop(); 
    delay(postingInterval);
    }
    
 }
