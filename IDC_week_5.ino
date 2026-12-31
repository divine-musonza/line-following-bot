#include <Servo.h>
#include <LiquidCrystal.h>
Servo servoRight;
Servo servoLeft;

//Pins for QTI connections on board
#define lineSensorLeft 49
#define lineSensorCenter 51
#define lineSensorRight 53

//setup threshold values to determine on light or on dark
#define lightThreshold 100
#define darkThreshold 200

//setup pins to use for RGB
#define bluepin 44
#define redpin 45
#define greenpin 46

//libraries + setup for thermal sensor
#include <Wire.h>
#include <SparkFunMLX90614.h>
IRTherm therm;

//pins for external rgb led for sensing and communication
const byte extblue = 4;
const byte extred = 5;
const byte extgreen = 6;

//initialize starting values for sending
char send = 80;
bool object = false;
bool notprinted = true;

int hashCount = 1;
int score = 0;

//#define TxPin 14
//SoftwareSerial mySerial = SoftwareSerial(255, TxPin); //start LCD serial monitor
int array[] = {7, 7, 7, 7, 7};
int currVal = 0;
int index = 0;
bool sent = false;

//setup for sound played when losing
#define num 19
int durs[num] = {212, 212, 212, 212, 213, 212, 212, 212, 212, 213, 212, 212, 212, 212, 213, 212, 212,212,213};
int octs[num] = {216, 216, 216, 216, 216, 216, 216, 216, 216, 216, 216, 216, 216, 216, 216, 216, 216,216,216};
int notes[num] = {227, 227, 227, 227, 230, 227, 227, 227, 227, 230, 227, 227, 227, 227 ,230, 227, 225,223,222};

void setup() {
  Serial.begin(9600); //start this device's serial monitor so we can view the output
  Serial2.begin(9600); //start the other device's serial monitor (the one we are sending data to)
  //hashCount = 1; //initializes hashCount as 1 because we add to hashCount after it stops, so needs to start at 
  //1 to properly light up for first hash
  Serial3.begin(9600); //start the LCD serial monitor
  delay(100);
  Serial3.write(12); // clear
  delay(10);
  Serial3.write(22); // no cursor no blink
  delay(10);
  Serial3.write(17); // backlight
  delay(10);

  //attach servos to setup
  servoLeft.attach(12);
  servoRight.attach(11);

  //establish RGB pins as output to use to display color
  pinMode(bluepin, OUTPUT);
  pinMode(redpin, OUTPUT);
  pinMode(greenpin, OUTPUT);

  //initializing LED as off
  analogWrite(bluepin, 255);
  analogWrite(redpin, 255);
  analogWrite(greenpin, 255);

  //setting external rgb as output
  pinMode(extblue, OUTPUT);
  pinMode(extred, OUTPUT);
  pinMode(extgreen, OUTPUT);

  //initializing external rgb as off
  analogWrite(extblue, 0);
  analogWrite(extred, 0);
  analogWrite(extgreen, 0);

  //initializing IR sensor + checking acknowledgement
  Wire.begin();
  if(therm.begin() == false)
  {
    Serial.println("Qwiic IR Thermometer did not acknowledge.");
    while(1);
  }
  Serial.println("Qwiic IR Thermometer acknowledged.");
  therm.setUnit(TEMP_F);
}

void loop() {
  int qtiLeft = rcTime(lineSensorLeft); //uses rcTime function to read value from QTI sensor
  int qtiCenter = rcTime(lineSensorCenter);
  int qtiRight = rcTime(lineSensorRight);
  if(therm.read()){
    Serial.println("Object: " + String(therm.object(), 2));
    Serial.println("Ambient: " + String(therm.ambient(), 2));
  }
  //delay(200);
  Serial.print("qtiLeft: ");
  Serial.println(qtiLeft); //prints QTI value to serial monitor
  Serial.print("qtiCenter: ");
  Serial.println(qtiCenter);
  Serial.print("qtiRight: ");
  Serial.println(qtiRight); 
  int state = findState();
  if(hashCount >= 11)
  {
    state = 0;
  }
  array[4] = send%10; //the 5th spot in the array is equal to our team's score, which is stored in send
 
  while(Serial2.available())
    {
      currVal = Serial2.read();
      index = (currVal/10) - 4;
      array[index] = currVal%10; //assign the proper score to the proper index spot
    }

  if(millis() >= 135000)
  {
    if(checkSev(array))
    {
      for(int i = 0; i < 5; i++){
        if(array[i] == 7){
          array[i] = 0;
        }
      }
    }
    if(!checkSev(array) && notprinted)
      {
        for(int i = 0; i < 5; i++)
        {
          Serial3.print(array[i]);
          notprinted = false;
        }
      }
    if (score == 10){
        CelebrateLightShow;
      } else if (score < 10){
        for(long k = 0; k < num; k++){
          Serial3.write(durs[k]); Serial3.write(octs[k]); Serial3.write(notes[k]);
          int len = 214 - durs[k];
          float del = 2000 / pow(2, len);
         delay(int(del*1.1));
        }
      }
  }

  Serial.print("state is: ");
  Serial.println(state);
  switch (state)
  {
  case 0: //at a hash mark

   //stop for 250 ms
  servoLeft.writeMicroseconds(1500); 
  servoRight.writeMicroseconds(1500);
  delay(250);

  //change external rbg light color if object is detected
  object = therm.object() < 60;
  if(therm.object() < 60){
    Serial.println("THERE IS COLD OBJECT");
    analogWrite(extgreen, 255);
    delay(500);
    analogWrite(extgreen, 0);
  }
  
  //change the RGB light color according to which hash it is on 

  if(hashCount == 1)
  {
    //set color to purple by turning off green
    analogWrite(bluepin, 0);
    analogWrite(redpin, 0);
    analogWrite(greenpin, 255); 
    if(object)
    {
      send = 81; //score would be 1 (81%10)
    }
  }
  else if(hashCount == 2)
  {
    //set color to green by turning off red and blue
    analogWrite(bluepin, 255);
    analogWrite(redpin, 255);
    analogWrite(greenpin, 0);
    if(object)
    {
      send = 82; //score would be 2
    }
  }
  else if(hashCount == 3)
  {
    //set color to blue by turning off red and green
    analogWrite(bluepin, 0);
    analogWrite(redpin, 255);
    analogWrite(greenpin, 255);
    if(object)
    {
      send = 83; //score would be 3
    }
  }
  else if(hashCount == 4)
  {
    //set color to red by turning off blue and green
    analogWrite(bluepin, 255);
    analogWrite(redpin, 0);
    analogWrite(greenpin, 255);
    if(object)
    {
      send = 84; //score would be 4
    }
  }
  else if(hashCount == 5)
  {
    //set color to white by turning on all colors to maximum
    analogWrite(bluepin, 0);
    analogWrite(redpin, 0);
    analogWrite(greenpin, 0);
    if(object)
    {
      send = 85; //score would be 5
    }
  }
  else if(hashCount > 10) //bot has reached final hashmark on second track, stops movement completely
  {
    servoLeft.detach();
    servoRight.detach();
    if(!sent)
    {
      if(object)
      {
        Serial2.print(send); //send final score based on which objects were sensed
      }
      else
      {
        Serial2.print('P');
      }
      if(!checkSev(array) && notprinted)
      {
        for(int i = 0; i < 5; i++)
        {
          Serial3.print(array[i]);
          notprinted = false;
        }
      }
      sent = true;
    }
    //light up the exteral RGB light blue to indicate the bot is transmitting data
    analogWrite(extblue, 255);
    delay(100);
    analogWrite(extblue, 0);
    array[4] = send%10;
    if(checkSev(array))
    {
      for(int i = 0; i < 5; i ++)
      {
        score += array[i];
      }
    }
  }
 

  delay(500); //pauses at the hashmark

  //continue moving forward full speed
  if(hashCount < 10)
  {
    servoLeft.writeMicroseconds(1700); 
    servoRight.writeMicroseconds(1300);
  }

  //reset RGB light to turn off
  analogWrite(bluepin, 255);
  analogWrite(redpin, 255);
  analogWrite(greenpin, 255);


  delay(500);
  
  hashCount++; //count the number of hashes

  Serial.println("response to case 0");


  break;

  case 1: //line is turning to left, bot needs to move to left
  Serial.println("response to case 1");
  servoLeft.writeMicroseconds(1500);
  servoRight.writeMicroseconds(1450);

  break;

  case 3: //line is turning to the left, bot needs to move to left
  Serial.println("response to case 3");
  servoLeft.writeMicroseconds(1500);
  servoRight.writeMicroseconds(1450);

  break;

  case 4: //line is turning to the right, bot needs to move to right
  Serial.println("response to case 4");
  servoRight.writeMicroseconds(1500);
  servoLeft.writeMicroseconds(1550);

  break;

  case 5: //continue moving forward
  Serial.println("response to case 5");
  servoRight.writeMicroseconds(1300);
  servoLeft.writeMicroseconds(1680);

  break;

  case 6: //line is turning to the right, bot needs to move to right
  servoRight.writeMicroseconds(1500);
  servoLeft.writeMicroseconds(1550);

  break;

  case 7: //off the line, moving onto next track, turn to align with new track before moving forward
    Serial.println("response to case 7");
    servoRight.writeMicroseconds(1500);
    servoLeft.writeMicroseconds(1700);
    delay(300);


  break;

  }
  // delay(200);
}

//Defines funtion 'rcTime' to read value from QTI sensor
// From Ch. 6 Activity 2 of Robotics with the BOE Shield for Arduino
long rcTime(int pin)
{
  pinMode(pin, OUTPUT);    // Sets pin as OUTPUT
  digitalWrite(pin, HIGH); // Pin HIGH
  delay(1);                // Waits for 1 millisecond
  pinMode(pin, INPUT);     // Sets pin as INPUT
  digitalWrite(pin, LOW);  // Pin LOW
  long time = micros();    // Tracks starting time
  while(digitalRead(pin)); // Loops while voltage is high
  time = micros() - time;  // Calculate decay time
  return time;             // Return decay time
}

bool checkSev(int arr[])
{
  for (int i = 0; i < 5; i++){
    if (arr[i] ==7){
      return true;
    }
    
  }
  return false;
}

int findState()
{
  //each dark/light response can be converted to a 0 or a 1 using digital logic
  int sLeft = rcTime(lineSensorLeft) < darkThreshold; 
  int sCenter = rcTime(lineSensorCenter) < darkThreshold;
  int sRight = rcTime(lineSensorRight) < darkThreshold;

  //based on each dark/light, calculate state number
  int state = 4*sLeft + 2*sCenter + sRight;
  return state;
}

void CelebrateLightShow(int redin, int greenin, int bluein, int redppin, int greenppin, int blueppin){
  // Light show
  for (int i = 0; i < 10; i++) {
    analogWrite(redin, 255); analogWrite(greenin, 0); analogWrite(bluein, 0);
    analogWrite(redppin, 255); analogWrite(greenppin, 0); analogWrite(blueppin, 0);
    delay(50);
    analogWrite(redin, 0); analogWrite(greenin, 255); analogWrite(bluein, 0);
    analogWrite(redppin, 0); analogWrite(greenppin, 255); analogWrite(blueppin, 0);
    delay(50);
    analogWrite(redin, 0); analogWrite(greenin, 0); analogWrite(bluein, 255);
    analogWrite(redppin, 0); analogWrite(greenppin, 0); analogWrite(blueppin, 255);
    delay(50);
    analogWrite(redin, 255); analogWrite(greenin, 255); analogWrite(bluein, 255);
    analogWrite(redppin, 0); analogWrite(greenppin, 0); analogWrite(blueppin, 0);
    delay(50);
  }
  for (int i = 0; i < 10; i++) {
    analogWrite(redin, 255); analogWrite(greenin, 0); analogWrite(bluein, 0);
    analogWrite(redppin, 255); analogWrite(greenppin, 255); analogWrite(blueppin, 0);
    delay(100);
    analogWrite(redin, 0); analogWrite(greenin, 0); analogWrite(bluein, 255);
    analogWrite(redppin, 0); analogWrite(greenppin, 255); analogWrite(blueppin, 255);
    delay(100);
  }
  for (int i = 0; i < 30; i++) {
    int r1 = random(0, 256); int g1 = random(0, 256); int b1 = random(0, 256);
    int r2 = random(0, 256); int g2 = random(0, 256); int b2 = random(0, 256);
    analogWrite(redin, r1); analogWrite(greenin, g1); analogWrite(bluein, b1);
    analogWrite(redppin, 255 - r2); analogWrite(greenppin, 255 - g2); analogWrite(blueppin, 255 - b2);
    delay(25);
    analogWrite(redin, 0); analogWrite(greenin, 0); analogWrite(bluein, 0);
    analogWrite(redppin, 255); analogWrite(greenppin, 255); analogWrite(blueppin, 255);
    delay(25);
  }
  for (int i = 0; i < 50; i++) {
    int r = map(i, 0, 50, 0, 255);
    int b = map(i, 0, 50, 0, 50);
    analogWrite(redin, r); analogWrite(greenin, 255); analogWrite(bluein, b);
    analogWrite(redppin, 255 - r); analogWrite(greenppin, 0); analogWrite(blueppin, 255 - b);
    delay(30);
  }
  for (int i = 0; i < 3; i++) {
    analogWrite(redin, 255); analogWrite(greenin, 255); analogWrite(bluein, 255);
    analogWrite(redppin, 0); analogWrite(greenppin, 0); analogWrite(blueppin, 0);
    delay(80);
    analogWrite(redin, 0); analogWrite(greenin, 0); analogWrite(bluein, 0);
    analogWrite(redppin, 255); analogWrite(greenppin, 255); analogWrite(blueppin, 255);
    delay(80);
  }
  analogWrite(redin, 0); analogWrite(greenin, 0); analogWrite(bluein, 0);
  analogWrite(redppin, 255); analogWrite(greenppin, 255); analogWrite(blueppin, 255);
}





