#include <MPU6500_WE.h>
#include <Wire.h>
#define MPU6500_ADDR 0x68

#define IN1_PIN 11 // PWM
#define IN2_PIN 10

#define BUTTON_PIN 2


const int freq = 5000;
const int ledChannel = 0;
const int resolution = 8;

/* There are several ways to create your MPU6500 object:
 * MPU6500_WE myMPU6500 = MPU6500_WE()              -> uses Wire / I2C Address = 0x68
 * MPU6500_WE myMPU6500 = MPU6500_WE(MPU6500_ADDR)  -> uses Wire / MPU6500_ADDR
 * MPU6500_WE myMPU6500 = MPU6500_WE(&wire2)        -> uses the TwoWire object wire2 / MPU6500_ADDR
 * MPU6500_WE myMPU6500 = MPU6500_WE(&wire2, MPU6500_ADDR) -> all together
 * Successfully tested with two I2C busses on an ESP32
 */
MPU6500_WE myMPU6500 = MPU6500_WE(MPU6500_ADDR);

void setup() {
  Serial.begin(115200);
  Wire.begin(41, 42);

  ledcSetup(ledChannel, freq, resolution);

  ledcAttachPin(IN1_PIN, ledChannel);
  pinMode(IN2_PIN, OUTPUT);
  pinMode(18, INPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  digitalWrite(IN2_PIN, LOW);

  if(!myMPU6500.init()){
    Serial.println("MPU6500 does not respond");
  }
  else{
    Serial.println("MPU6500 is connected");
  }
  Serial.println("Position you MPU6500 flat and don't move it - calibrating...");
  delay(1000);

  myMPU6500.autoOffsets();
  Serial.println("Done!");

  myMPU6500.enableGyrDLPF();
  myMPU6500.setGyrDLPF(MPU6500_DLPF_6);
  myMPU6500.setSampleRateDivider(5);
  myMPU6500.setGyrRange(MPU6500_GYRO_RANGE_250);
  myMPU6500.setAccRange(MPU6500_ACC_RANGE_2G);
  myMPU6500.enableAccDLPF(true);
  myMPU6500.setAccDLPF(MPU6500_DLPF_6);

  delay(200);
}


unsigned long now = 0;
unsigned long lastDataPrintOutTime = 0;
unsigned long lastWriteMotorTime = 0;
unsigned long lastButtonPressedTime = 0;

bool isMotorAllowed = false;


int value = 0;

void loop() {
  now = millis();

  xyzFloat gValue = myMPU6500.getAngles();
  xyzFloat gyr = myMPU6500.getGyrValues();
  float temp = myMPU6500.getTemperature();
  float resultantG = myMPU6500.getResultantG(gValue);

  if(!digitalRead(BUTTON_PIN) && now - lastButtonPressedTime >= 300){
    isMotorAllowed = !isMotorAllowed;
    if(!isMotorAllowed){
      ledcWrite(ledChannel, 0);
    }
    lastButtonPressedTime = now;
  } 

  if(isMotorAllowed && now - lastWriteMotorTime >= 50){

    // value = map(analogValue, 0, 4095, 0, 255);
    int zValue = gValue.z < 0 ? -gValue.z : gValue.z;
    // Serial.printf("\nzValue: %d\n", zValue);
    value = map(zValue, 90, 0, 0, 255);
    ledcWrite(ledChannel, value);

    lastWriteMotorTime = now;
  }

  if(now - lastDataPrintOutTime >= 1000){
    Serial.printf("Value: %d\n", value);

    Serial.println("Acceleration in g (x,y,z):");
    Serial.print(gValue.x);
    Serial.print("   ");
    Serial.print(gValue.y);
    Serial.print("   ");
    Serial.println(gValue.z);
    Serial.print("Resultant g: ");
    Serial.println(resultantG);

    Serial.println("Gyroscope data in degrees/s: ");
    Serial.print(gyr.x);
    Serial.print("   ");
    Serial.print(gyr.y);
    Serial.print("   ");
    Serial.println(gyr.z);

    Serial.print("Temperature in °C: ");
    Serial.println(temp);

    Serial.println("********************************************");

    lastDataPrintOutTime = now;
  }
}



