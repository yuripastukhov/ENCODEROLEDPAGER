#include <SPI.h>
#include <Wire.h>
#include <SoftwareSerial.h>
#include <Adafruit_GFX.h>
#include <string.h>
#include <Arduino.h>

#define E32_TTL_1W

#define COLORPAGER // ���� ����� �������� NANOPAGER �� ��� ��������� ����� ��� ����, � �� ��������� ��� ����
#define COLORPAGER2 // ���� ����� �������� NANOPAGER �� ��� ��������� ����� ��� ����, � �� ��������� ��� ����
#define OLED_DISP_SH1107
#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels
#define OLED_RESET -1    //   QT-PY / XIAO

#ifdef OLED_DISP_SH1107
#define BLACK SH110X_BLACK
#define WHITE SH110X_WHITE
#include <Adafruit_SH110X.h>
#define i2c_Address 0x3c // initialize with the I2C addr 0x3C Typically eBay OLED's
Adafruit_SH1107 display = Adafruit_SH1107(SCREEN_HEIGHT, SCREEN_WIDTH, &Wire, OLED_RESET);
#else
#include <Adafruit_SSD1306.h>
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
#endif

#include "LoRa_E32.h"
//  #include "Keypad.h"

#define WORKING_CHANNEL 23
#define deviceID 3

#define M0 17 // �� ��������� ���� ��� ���� � COLORPAGER
#define M1 16

#include "Button2.h" //  https://github.com/LennartHennigs/Button2
#include "Rotary.h"

#define ROTARY_PIN1 50
#define ROTARY_PIN2 52
#define BUTTON_PIN 48
#define CLICKS_PER_STEP 4

Rotary r;
Button2 b;

LoRa_E32 e32ttl100(&Serial3, 3, M0, M1); // e32 TX e32 RX

char *strMenu[5] = {"LoRa In", "Outmessage", "Enter ID", "Send", "Setup"};
char *power[4] = {"21", "24", "27", "30"};
int CurrentID = 5;
int currentID = 0;
int currentpower = 2;

#define ABONENTS_COUNT 3
char *LoRaID[ABONENTS_COUNT] = {"Ab007", "Ab008", "KGB"};
void updateall(void);
#ifdef COLORPAGER
#define BUTTON_PIN_1 47
#define BUTTON_PIN_2 49
#define BUTTON_PIN_3 51
#define BUTTON_PIN_4 53
#endif

#ifdef NANOPAGER
const byte ROWS = 4; // 4 строки
const byte COLS = 4; // 4 столбца

// определим символы для кнопок
char hexaKeys[ROWS][COLS] = {
    {'0', '1', '2', '3'},
    {'4', '5', '6', '7'},
    {'8', '9', 'A', 'B'},
    {'C', 'D', 'E', 'F'}};
Keypad customKeypad = Keypad(makeKeymap(hexaKeys), colPins, rowPins, COLS, ROWS);
#endif
bool rightpressed = false;
bool leftpressed = false;
#define packetlength 46
char inMes[packetlength];
char outMes[packetlength] = "CHECK";                             
char *outmessage = outMes;
char *messageToDisplay = inMes;
static int16_t fromID = 0;
static int currentsequence = 0;
int x = 0;
int y = 16;
bool edittext = false;
bool cursorrunning = false;
bool menumode = true;
#define maxString 40


char target[maxString + 1] = "";


struct Packet
{
  uint16_t from_ID;
  uint16_t to_ID;
  uint16_t message_ID;
  uint8_t OPERATION;
  uint8_t STATUS;
  char message[packetlength];
};

int counter = 0;
bool deleivered;

void setpower()
{
  ResponseStructContainer c;
  c = e32ttl100.getConfiguration();
  Configuration configuration = *(Configuration *)c.data;
  // printParameters(configuration);
  configuration.ADDL = deviceID;
  configuration.ADDH = 0;
  configuration.CHAN = 23;
  configuration.SPED.uartBaudRate = UART_BPS_9600;
  configuration.SPED.airDataRate = AIR_DATA_RATE_010_24;
  configuration.SPED.uartParity = MODE_00_8N1;
  configuration.OPTION.fixedTransmission = FT_FIXED_TRANSMISSION;
  configuration.OPTION.ioDriveMode = IO_D_MODE_PUSH_PULLS_PULL_UPS;
  configuration.OPTION.wirelessWakeupTime = WAKE_UP_250;

  configuration.OPTION.fec = FEC_1_ON;

  if (currentpower == 0)
    configuration.OPTION.transmissionPower = POWER_21;

  if (currentpower == 1)
    configuration.OPTION.transmissionPower = POWER_24;
  if (currentpower == 2)
    configuration.OPTION.transmissionPower = POWER_27;
 if (currentpower == 3)
   configuration.OPTION.transmissionPower = POWER_30;

  e32ttl100.setConfiguration(configuration, WRITE_CFG_PWR_DWN_SAVE);
  //printParameters(configuration);
  c.close();
  e32ttl100.setMode(MODE_0_NORMAL);
  Serial.print("power set");
}
void listen()
{
  Packet request;
  deleivered = false;
  if (e32ttl100.available() > 7)
  {
    ResponseContainer rsc = e32ttl100.receiveMessage();

    request.from_ID = (rsc.data[1] << 8) + rsc.data[0];
    request.to_ID = (rsc.data[3] << 8) + rsc.data[2];
    request.OPERATION = rsc.data[6];
    request.STATUS = rsc.data[7];
    rsc.data.toCharArray(request.message, packetlength, 8);
    rsc.data.toCharArray(messageToDisplay, packetlength, 8);
    fromID = request.from_ID;


   if (request.OPERATION == 1) 
    {
      Serial.print("incoming message: ") ;
      Serial.println(request.message);
      request.STATUS = 0;
      request.OPERATION = 3;
      ResponseStatus rs = e32ttl100.sendFixedMessage(0, 0, WORKING_CHANNEL, &request, 8);
      currentsequence = 0;
      updateall();
      return;

    } 

   if (request.OPERATION == 3) // delievered
    {
      // Serial.print("pager operation: ") ;
      // Serial.println(request.OPERATION, DEC);
      Serial.print("message deliveried to: ") ;
      Serial.println(LoRaID[request.to_ID - 1]);
      deleivered = true;
      currentsequence = 3;
      updateall();  
      return;
    } 
  }
}

void MessageToAbonent(uint16_t Abonent_ID, bool inputmessage)
{

  String mes;
  Packet request;

  if (inputmessage)
  {
    while (!mes.length())
    {
      mes = Serial.readString();
      mes.toCharArray(request.message, packetlength);
    };
  } else memcpy(request.message, outmessage, packetlength);

  request.OPERATION = 1;
  request.from_ID = deviceID;
  request.to_ID = Abonent_ID;

  e32ttl100.sendFixedMessage(0, 0, WORKING_CHANNEL, &request, packetlength + 8);

}
void waitkeypressed()
{
#ifndef OLED_DISP_SH1107
  int buttonState1 = digitalRead(BUTTON_PIN_1);
  int buttonState2 = digitalRead(BUTTON_PIN_2);
  int buttonState3 = digitalRead(BUTTON_PIN_3);
  int buttonState4 = digitalRead(BUTTON_PIN_4);

  while (buttonState1 == 1 && buttonState2 == 1 && buttonState3 == 1 && buttonState4 == 1)
  {
    buttonState1 = digitalRead(BUTTON_PIN_1);
    buttonState2 = digitalRead(BUTTON_PIN_2);
    buttonState3 = digitalRead(BUTTON_PIN_3);
    buttonState4 = digitalRead(BUTTON_PIN_4);
    delay(100);
  };
#else

#endif
}

char *utf8rus(char *source)

{

  int i, j, k;

  unsigned char n;

  char m[2] = {'0', '\0'};

  strcpy(target, "");
  k = strlen(source);
  i = j = 0;

  while (i < k)
  {

    n = source[i];
    i++;

    if (n >= 0xC0)
    {

      switch (n)
      {

      case 0xD0:
      {

        n = source[i];
        i++;

        if (n == 0x81)
        {
          n = 0xA8;
          break;
        }

        if (n >= 0x90 && n <= 0xBF)
          n = n + 0x30;

        break;
      }

      case 0xD1:
      {

        n = source[i];
        i++;

        if (n == 0x91)
        {
          n = 0xB8;
          break;
        }

        if (n >= 0x80 && n <= 0x8F)
          n = n + 0x70;

        break;
      }
      }
    }

    m[0] = n;
    strcat(target, m);

    j++;
    if (j >= maxString)
      break;
  }

  return target;
}

#ifdef COLORPAGER
void printNewParameters(struct Configuration configuration)
{
  Serial.print(F("HEAD : "));
  Serial.print(configuration.HEAD, BIN);
  Serial.print(" ");
  Serial.print(configuration.HEAD, DEC);
  Serial.print(" ");
  Serial.println(configuration.HEAD, HEX);
  Serial.print(F("AddH : "));
  Serial.println(configuration.ADDH, BIN);
  Serial.print(F("AddL : "));
  Serial.println(configuration.ADDL, BIN);
  Serial.print(F("Chan : "));
  Serial.print(configuration.CHAN, DEC);
  Serial.print(" -> ");
  Serial.println(configuration.getChannelDescription());
  Serial.print(F("SpeedParityBit:"));
  Serial.print(configuration.SPED.uartParity, BIN);
  Serial.print(">");
  Serial.println(configuration.SPED.getUARTParityDescription());
  Serial.print(F("SpeedUART:"));
  Serial.print(configuration.SPED.uartBaudRate, BIN);
  Serial.print(">");
  Serial.println(configuration.SPED.getUARTBaudRate());
  Serial.print(F("SpeedAirRate:"));
  Serial.print(configuration.SPED.airDataRate, BIN);
  Serial.print(">");
  Serial.println(configuration.SPED.getAirDataRate());

  Serial.print(F("OptionTrans:"));
  Serial.print(configuration.OPTION.fixedTransmission, BIN);
  Serial.print(">");
  Serial.println(configuration.OPTION.getFixedTransmissionDescription());
  Serial.print(F("OptionPullup:"));
  Serial.print(configuration.OPTION.ioDriveMode, BIN);
  Serial.print(">");
  Serial.println(configuration.OPTION.getIODroveModeDescription());
  Serial.print(F("OptionWakeup:"));
  Serial.print(configuration.OPTION.wirelessWakeupTime, BIN);
  Serial.print(" -> ");
  Serial.println(configuration.OPTION.getWirelessWakeUPTimeDescription());
  Serial.print(F("OptionFEC:"));
  Serial.print(configuration.OPTION.fec, BIN);
  Serial.print(" -> ");
  Serial.println(configuration.OPTION.getFECDescription());
  Serial.print("LoraID: ");
  //currentID = deviceID;
 // Serial.print(LoRaID[currentID]);
  Serial.print(F("OptionPower:"));
  Serial.print(configuration.OPTION.transmissionPower, BIN);
  Serial.print(" -> ");
  Serial.println(configuration.OPTION.getTransmissionPowerDescription());
}
#endif
void updateheader(void)
{
  display.fillRect(0, 0, 128, 16, BLACK);
  display.setTextSize(1); // Draw 2X-scale text
  display.setCursor(0, 0);
  display.setTextColor(WHITE);
  display.print(strMenu[currentsequence]);
  if (CurrentID <4)
 { display.print(":");
  display.print(LoRaID[CurrentID]);}
  display.display(); // Show initial text
}

void updateoutmessage(void)
{
  display.clearDisplay();
  updateheader();
  display.setTextSize(2); // Draw 2X-scale text
  display.setTextColor(WHITE);
  display.setCursor(0, 16);
  display.println(utf8rus(outmessage));
  if (deleivered == true)
  {
    display.setTextSize(2);
    display.setCursor(0, 32);
    display.println("����������");
    deleivered = false;
  }
  display.display(); // Show initial text
}

void updateinmessage(void)
{
  display.clearDisplay();
  updateheader();
  display.setTextSize(2); // Draw 2X-scale text
  display.setTextColor(WHITE);
  display.setCursor(0, 16);
  display.println(utf8rus(messageToDisplay));
 

  display.display(); // Show initial text
}

void updateID(void)
{
  display.clearDisplay();
  updateheader();
  display.setTextSize(1); // Draw 2X-scale text
  display.setTextColor(WHITE);
  display.setCursor(0, 16);
  display.print(utf8rus(LoRaID[currentID]));
  display.display(); // Show initial text
}

void updateSetup(void)
{
  display.clearDisplay();
  updateheader();
  display.setTextSize(2); // Draw 2X-scale text
  display.setTextColor(WHITE);
  display.setCursor(0, 16);
  display.print(utf8rus(power[currentpower]));
  display.display(); // Show initial text
}

void updatebody(void)
{
  if (currentsequence == 0)
    updateinmessage();
  if (currentsequence == 1 || currentsequence == 3)
    updateoutmessage();
  if (currentsequence == 2)
    updateID();
  if (currentsequence == 4)
    updateSetup();
}

void updateall(void)
{
  updateheader();
  updatebody();
}

// on change
void rotate(Rotary &r)
{
}

// on left or right rotation
void showDirection(Rotary &r)
{

  if (r.directionToString(r.getDirection()) == "RIGHT")
  {
    if (leftpressed == true)
    {
      leftpressed = false;
      return;
    }
    rightpressed = true;

    Serial.print("RIGHT");

    int buttonState1 = 0;

    delay(50);

    if (menumode == true)
    {
      if (buttonState1 == 0)
      {
        if (currentsequence < 4)
        {
          currentsequence++;
          delay(50);
        }
      };

      updateall();
      return;
    }

    if (currentsequence == 2 && !menumode)
    {

      if (buttonState1 == 0)
      {
        if (currentID < ABONENTS_COUNT - 1)
          currentID++;
      };

      updateall();
      return;
    }
if (currentsequence == 4)
  {

    if (buttonState1 == 0)
    {
      if (currentpower < 4)
        currentpower++;
    };

   
    updateall();
    return;
  }
    if (edittext)
    {
      if (buttonState1 == 0 && !cursorrunning)
      {
        outmessage[x]++;
      };

      if (buttonState1 == 0 && cursorrunning)
      {
        x++;
      };

      updateall();
    }

    return;
  }

  if (r.directionToString(r.getDirection()) == "LEFT")
  {
    if (rightpressed)
    {
      rightpressed = false;
      return;
    }
    leftpressed = true;
    Serial.print("LEFT");

    int buttonState2 = 0;

    // � ������ ���� ������� ��� �������� ������� ������������������
    if (menumode)
    {
      if (buttonState2 == 0)
      {
        if (currentsequence > 0)
        {
          currentsequence--;
          delay(50);
        }
      };
      updateall();
      return;
    }

    if (currentsequence == 2 && !menumode)
    {

      if (buttonState2 == 0)
      {
        if (currentID > 0)
          currentID--;
      };
      updateall();
      return;
    }

if (currentsequence == 4)
  {
    if (buttonState2 == 0)
    {
      if (currentpower > 0)
        currentpower--;
    };
    updateall();
    return;
  }
    if (edittext)
    {
      if (buttonState2 == 0 && !cursorrunning)
      {
        outmessage[x]--;
      };

      if (buttonState2 == 0 && cursorrunning)
      {
        x--;
        delay(50);
      };
      updateall();
    }
  }
}

// single click
void click(Button2 &btn)
{
  int targetID = 0;
  Serial.println("CLICK");
  if (currentsequence == 4)
  {

    if (currentpower < 4)
      currentpower++;

    if (currentpower == 4)
      currentpower = 0;

      updateall();
  };

  if (currentsequence == 4)
  {
    setpower();
    updateall();

    return;
  }

  if (currentsequence == 3)
  {
    if (LoRaID[currentID] == "Ab007")
    {
      targetID = 1;
    }
    else if (LoRaID[currentID] == "Ab008")
    {
      targetID = 2;
    } // ...
    else if (LoRaID[currentID] == "KGB")
    {
      targetID = 3;
    }
    Serial.print(targetID);
    MessageToAbonent(targetID, false);
    currentsequence = 0;
    updateall();
  }

  if (currentsequence == 2 && menumode == false)
  cursorrunning = !cursorrunning;
}

// long click
void resetPosition(Button2 &btn)
{
  Serial.println("LONG CLICK");
  Serial.println(currentsequence);
  menumode = !menumode;
  edittext = !edittext;
};

void printParameters(struct Configuration configuration)
{
  Serial.println("----------------------------------------");

  Serial.print(F("HEAD : "));
  Serial.print(configuration.HEAD, BIN);
  Serial.print(" ");
  Serial.print(configuration.HEAD, DEC);
  Serial.print(" ");
  Serial.println(configuration.HEAD, HEX);
  Serial.println(F(" "));
  Serial.print(F("AddH : "));
  Serial.println(configuration.ADDH, DEC);
  Serial.print(F("AddL : "));
  Serial.println(configuration.ADDL, DEC);
  Serial.print(F("Chan : "));
  Serial.print(configuration.CHAN, DEC);
  Serial.print(" -> ");
  Serial.println(configuration.getChannelDescription());
  Serial.println(F(" "));
  Serial.print(F("SpeedParityBit     : "));
  Serial.print(configuration.SPED.uartParity, BIN);
  Serial.print(" -> ");
  Serial.println(configuration.SPED.getUARTParityDescription());
  Serial.print(F("SpeedUARTDatte  : "));
  Serial.print(configuration.SPED.uartBaudRate, BIN);
  Serial.print(" -> ");
  Serial.println(configuration.SPED.getUARTBaudRate());
  Serial.print(F("SpeedAirDataRate   : "));
  Serial.print(configuration.SPED.airDataRate, BIN);
  Serial.print(" -> ");
  Serial.println(configuration.SPED.getAirDataRate());

  Serial.print(F("OptionTrans        : "));
  Serial.print(configuration.OPTION.fixedTransmission, BIN);
  Serial.print(" -> ");
  Serial.println(configuration.OPTION.getFixedTransmissionDescription());
  Serial.print(F("OptionPullup       : "));
  Serial.print(configuration.OPTION.ioDriveMode, BIN);
  Serial.print(" -> ");
  Serial.println(configuration.OPTION.getIODroveModeDescription());
  Serial.print(F("OptionWakeup       : "));
  Serial.print(configuration.OPTION.wirelessWakeupTime, BIN);
  Serial.print(" -> ");
  Serial.println(configuration.OPTION.getWirelessWakeUPTimeDescription());
  Serial.print(F("OptionFEC          : "));
  Serial.print(configuration.OPTION.fec, BIN);
  Serial.print(" -> ");
  Serial.println(configuration.OPTION.getFECDescription());
  Serial.print(F("OptionPower        : "));
  Serial.print(configuration.OPTION.transmissionPower, BIN);
  Serial.print(" -> ");
  Serial.println(configuration.OPTION.getTransmissionPowerDescription());

  Serial.println("----------------------------------------");
}

uint32_t message_ID;
String input = " ";
int currentmenu = 0;

void ShowMenu()
{
  if (currentmenu == 0 && input != "")
  {
    Serial.println("MAIN MENU:");
    Serial.println("1. chat with abonent");
    Serial.println("2. send to all");
  }

  if (currentmenu == 1 && input != "")
  {
    Serial.println("1. message to Ab007");
    Serial.println("2. message to Ab008");
    Serial.println("3. message to KGB");
    Serial.println("4. MAIN MENU");
  }
  if (currentmenu == 2 && input != "")
  {
    Serial.print("Enter message to All:");
  }
  if (currentmenu == 11 && input != "")
  {
    Serial.print("Enter message to Ab007:");
  }

  if (currentmenu == 12 && input != "")
  {
    Serial.print("Enter message to Ab008:");
  }

  if (currentmenu == 13 && input != "")
  {
    Serial.print("Enter message to KGB:");
  }
}


void setup()
{
  Serial.begin(9600);
  Serial3.begin(9600);
  if (!display.begin(i2c_Address, true))
  {
  }
  // if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
  // {
  // }
  display.cp437(true);
  display.clearDisplay();
  display.setCursor(0, 0);
  display.setRotation(3);
  display.setTextColor(WHITE);
  display.setTextSize(1);
  display.display();
  e32ttl100.begin();
  e32ttl100.resetModule();
  delay(500);

  r.begin(ROTARY_PIN1, ROTARY_PIN2, CLICKS_PER_STEP);
  r.setChangedHandler(rotate);
  r.setLeftRotationHandler(showDirection);
  r.setRightRotationHandler(showDirection);
  delay(1000);
  b.begin(BUTTON_PIN);
  b.setTapHandler(click);
  b.setLongClickHandler(resetPosition);
  //	e32ttl.resetModule();
  // After set configuration comment set M0 and M1 to low
  // and reboot if you directly set HIGH M0 and M1 to program
  ResponseStructContainer c;
  c = e32ttl100.getConfiguration();
  Configuration configuration = *(Configuration *)c.data;
  printParameters(configuration);
  configuration.ADDL = deviceID;
  configuration.ADDH = 0;
  configuration.CHAN = 23;
  configuration.SPED.uartBaudRate = UART_BPS_9600;
  configuration.SPED.airDataRate = AIR_DATA_RATE_010_24;
  configuration.SPED.uartParity = MODE_00_8N1;
  configuration.OPTION.fixedTransmission = FT_FIXED_TRANSMISSION;
  configuration.OPTION.ioDriveMode = IO_D_MODE_PUSH_PULLS_PULL_UPS;
  configuration.OPTION.wirelessWakeupTime = WAKE_UP_250;

  configuration.OPTION.fec = FEC_1_ON;
  configuration.OPTION.transmissionPower = POWER_27;

  e32ttl100.setConfiguration(configuration, WRITE_CFG_PWR_DWN_SAVE);
  printParameters(configuration);
  c.close();
  e32ttl100.setMode(MODE_0_NORMAL);
  ShowMenu();
  updateall();

};

void loop()
{
  //request.from_ID = 0;
  listen();
  b.loop();
  r.loop();
  if (Serial.available())
  {
    input = Serial.readString();
  };

  if (currentmenu == 0 && input == "1\n")
  {
    currentmenu = 1;
    ShowMenu();
    input = "";
    return;
  }

  if (currentmenu == 0 && input == "2\n")
  {
    currentmenu = 2;
    ShowMenu();
    input = "";
    return;
  }

  if (currentmenu == 1 && input == "1\n")
  {

    currentmenu = 11;

    ShowMenu();
    // delay(20000);
    MessageToAbonent(1, true);

    currentmenu = 1;
    input = " ";
    ShowMenu();

    return;
  }

  if (currentmenu == 1 && input == "2\n")
  {
    currentmenu = 12;

    ShowMenu();
    // delay(20000);
    MessageToAbonent(2, true);

    currentmenu = 1;
    input = " ";
    ShowMenu();

    return;
  }

  if (currentmenu == 1 && input == "3\n")
  {
    currentmenu = 13;

    ShowMenu();
    // delay(20000);
    MessageToAbonent(3, true);

    currentmenu = 1;
    input = " ";
    ShowMenu();

    return;
  }

  if (currentmenu == 1 && input == "4\n")
  {
    currentmenu = 0;
    ShowMenu();
    input = "";
  }

  if (currentmenu == 2)
  {
    ResponseStatus rs = e32ttl100.sendFixedMessage(0xFF, 0xFF, 23, input);
    currentmenu = 0;
    ShowMenu();
    input = "";
  }
}
