#include <SPI.h>
#include <mcp2515.h>
#include <TaskScheduler.h>
#include <avr/wdt.h>

const byte SPI_CS_PIN = 10;

struct can_frame canMsg;
struct can_frame canMsg_vehicle;

MCP2515 mcp2515(SPI_CS_PIN);

const int MSG_ID     = 0x122;
const byte DLC       = 8;

const byte UP        = A5;
const byte TRAFFIC   = A4;
const byte SETUP     = A3;
const byte ESC       = A2;
const byte OK        = A1;
const byte DOWN      = A0;
const byte MEDIA     = 9;
const byte NAV       = 8;
const byte PHONE     = 7;
const byte RADIO     = 6;
const byte LEFT      = 5;
const byte RIGHT     = 4;
const byte ENC_LEFT  = 3;
const byte ENC_RIGHT = 2;
const byte GREEN     = 1;
const byte RED       = 0;

const byte DONT_CARE   = 0;
const byte ENCODER     = 1;
const byte NOT_ENCODER = 0;

const byte PORTD_DEF_VAL = 0xF3;
const byte PORTB_DEF_VAL = 0x3;
const byte PORTC_DEF_VAL = 0x3F;

const byte CODE_DELAY = 5;

volatile byte encoderValue = 0, carEncoderValue_1 = 0, carEncoderValue_2 = 0;
volatile int lastEncoded = 0, MSB = 0, LSB = 0, encoded = 0, sum = 0;

volatile bool disableMessageSending = false;
volatile bool encoderEvent = false;  

volatile byte PINDreadValue = 0, PINBreadValue = 0, PINCreadValue = 0;

bool isSpecificMessageReceived() 
{
  if (mcp2515.readMessage(&canMsg_vehicle)) 
  {
    if (canMsg_vehicle.can_id == MSG_ID) 
    {
      carEncoderValue_1 = canMsg_vehicle.data[6];
      carEncoderValue_2 = canMsg_vehicle.data[7];
      return true;
    }
  }
  return false;
}

bool checkMessageWithTimeout(uint16_t timeoutMs) 
{
  uint32_t start = millis();
  while (!isSpecificMessageReceived()) 
  {
    if (millis() - start > timeoutMs) return false;
  }
  return true;
}

void checkMessageCallback(void) 
{
  wdt_reset();
  checkMessageWithTimeout(100); 
}

Task t1_MsgRead(3000, TASK_FOREVER, &checkMessageCallback);
Scheduler runner;

void setup() 
{
  runner.init();
  runner.addTask(t1_MsgRead);
  mcp2515.reset();
  mcp2515.setBitrate(CAN_125KBPS, MCP_8MHZ);
  mcp2515.setNormalMode();

  canMsg.can_id  = MSG_ID;
  canMsg.can_dlc = DLC;

  pinMode(ESC, INPUT_PULLUP);
  pinMode(SETUP, INPUT_PULLUP);
  pinMode(TRAFFIC, INPUT_PULLUP);
  pinMode(MEDIA, INPUT_PULLUP);
  pinMode(NAV, INPUT_PULLUP);
  pinMode(PHONE, INPUT_PULLUP);
  pinMode(RADIO, INPUT_PULLUP);
  pinMode(LEFT, INPUT_PULLUP);
  pinMode(RIGHT, INPUT_PULLUP);
  pinMode(UP, INPUT_PULLUP);
  pinMode(DOWN, INPUT_PULLUP);
  pinMode(OK, INPUT_PULLUP);
  pinMode(GREEN, INPUT_PULLUP);
  pinMode(RED, INPUT_PULLUP);
  pinMode(ENC_RIGHT, INPUT_PULLUP);
  pinMode(ENC_LEFT, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(ENC_RIGHT), TriggerEncoderMessage, FALLING);
  wdt_disable();

  delay(3000);
  t1_MsgRead.enable();
  wdt_enable(WDTO_4S);
}

void loop() 
{
  runner.execute();
  wdt_reset();

  if (encoderEvent) 
  {
    encoderEvent = false;
    processEncoder();
  }

  PINDreadValue = PIND & PORTD_DEF_VAL;
  PINBreadValue = PINB & PORTB_DEF_VAL;
  PINCreadValue = PINC & PORTC_DEF_VAL;

  if (PINDreadValue != PORTD_DEF_VAL || PINBreadValue != PORTB_DEF_VAL || PINCreadValue != PORTC_DEF_VAL) 
  {
    if (!disableMessageSending) 
    {
      SendCANmsg(NOT_ENCODER);
      disableMessageSending = true;
    }
  } 
  else 
    ResetMessageSendingFlag();
}

void TriggerEncoderMessage(void) 
{
  encoderEvent = true;
}

void processEncoder(void) 
{
  if (!disableMessageSending) 
  {
    MSB = digitalRead(ENC_LEFT);
    LSB = digitalRead(ENC_RIGHT);

    encoded = (MSB << 1) | LSB;
    sum = (lastEncoded << 2) | encoded;

    if (sum == 0b1101 || sum == 0b0100 || sum == 0b0010 || sum == 0b1011) 
      bitWrite(canMsg.data[2], 5, true);
    else 
      bitWrite(canMsg.data[2], 6, true);

    SendCANmsg(ENCODER);
    lastEncoded = 0;
    disableMessageSending = true;
  }
}

void SendCANmsg(byte setting) 
{
  switch (setting) 
  {
    case NOT_ENCODER:
      bitWrite(canMsg.data[1], 2, !bitRead(PIND, 7));  // PHONE
      if (bitRead(canMsg.data[1], 2) != true)
        bitWrite(canMsg.data[1], 2, !bitRead(PIND, 1));// RED
      if (bitRead(canMsg.data[1], 2) != true)
        bitWrite(canMsg.data[1], 2, !bitRead(PIND, 0));// GREEN
      bitWrite(canMsg.data[1], 1, !bitRead(PIND, 6));  // RADIO
      bitWrite(canMsg.data[1], 0, !bitRead(PIND, 5));  // LEFT
      bitWrite(canMsg.data[2], 7, !bitRead(PIND, 4));  // RIGHT
      bitWrite(canMsg.data[1], 4, !bitRead(PINB, 1));  // MEDIA
      bitWrite(canMsg.data[1], 3, !bitRead(PINB, 0));  // NAV
      bitWrite(canMsg.data[2], 5, !bitRead(PINC, 0));  // DOWN
      bitWrite(canMsg.data[2], 4, !bitRead(PINC, 1));  // OK
      bitWrite(canMsg.data[0], 0, !bitRead(PINC, 2));  // ESC
      bitWrite(canMsg.data[1], 6, !bitRead(PINC, 3));  // SETUP
      bitWrite(canMsg.data[1], 5, !bitRead(PINC, 4));  // TRAFFIC
      bitWrite(canMsg.data[2], 6, !bitRead(PINC, 5));  // UP

      canMsg.data[5] = 0x02;
      canMsg.data[6] = carEncoderValue_1;
      canMsg.data[7] = carEncoderValue_2;
      break;

    case ENCODER:
      bitWrite(canMsg.data[1], 2, !bitRead(PIND, 7));  // PHONE
      if (bitRead(canMsg.data[1], 2) != true)
        bitWrite(canMsg.data[1], 2, !bitRead(PIND, 1));// RED
      if (bitRead(canMsg.data[1], 2) != true)
        bitWrite(canMsg.data[1], 2, !bitRead(PIND, 0));// GREEN
      bitWrite(canMsg.data[1], 1, !bitRead(PIND, 6));  // RADIO
      bitWrite(canMsg.data[1], 0, !bitRead(PIND, 5));  // LEFT
      bitWrite(canMsg.data[2], 7, !bitRead(PIND, 4));  // RIGHT
      bitWrite(canMsg.data[1], 4, !bitRead(PINB, 1));  // MEDIA
      bitWrite(canMsg.data[1], 3, !bitRead(PINB, 0));  // NAV
      bitWrite(canMsg.data[2], 4, !bitRead(PINC, 1));  // OK
      bitWrite(canMsg.data[0], 0, !bitRead(PINC, 2));  // ESC
      bitWrite(canMsg.data[1], 6, !bitRead(PINC, 3));  // SETUP
      bitWrite(canMsg.data[1], 5, !bitRead(PINC, 4));  // TRAFFIC

      canMsg.data[5] = 0x02;
      canMsg.data[6] = carEncoderValue_1;
      canMsg.data[7] = carEncoderValue_2;
      break;
  }
  mcp2515.sendMessage(&canMsg);
}

void ResetMessageSendingFlag(void) 
{
  disableMessageSending = false;
}