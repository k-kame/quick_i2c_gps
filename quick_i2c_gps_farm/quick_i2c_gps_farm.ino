/*
  Reading Lat/Long from the Qwiic GPS module over I2C
  By: Nathan Seidle
  SparkFun Electronics
  Date: April 12th, 2017
  License: This code is public domain but you buy me a beer if you use this and we meet someday (Beerware license).

  This example shows date, time and location.

  You will need two libraries:
  1) Use library manager to search for and install: 'SparkFun I2C GPS Arduino Library'
  2) Download and install the zip library from https://github.com/mikalhart/TinyGPSPlus

  The TitanX1 has a buffer of approximately 1,000 NMEA characters. If you don't poll the module
  for a few seconds this buffer will fill up. The first time you read from the GPS module you will
  receive this large buffer and may take up to 800ms to clear out the contents. After that it will
  take approximately 20ms to read the contents of the I2C buffer from the module.

  Hardware Connections:
  Attach a Qwiic shield to your RedBoard or Uno.
  Plug the Qwiic sensor into any port.
  Serial.print it out at 115200 baud to serial monitor.
*/

//Use Library Manager or download here: https://github.com/sparkfun/SparkFun_I2C_GPS_Arduino_Library
#include <SparkFun_I2C_GPS_Arduino_Library.h> 
I2CGPS myI2CGPS; //Hook object to the library

#include <TinyGPS++.h> //From: https://github.com/mikalhart/TinyGPSPlus
TinyGPSPlus tinyGPS; //Declare gps object

#include <ros.h>
// #include <rosserial_arduino/Adc.h>
#include <std_msgs/Int32MultiArray.h>
#include <sensor_msgs/NavSatFix.h>

ros::NodeHandle nh;

sensor_msgs::NavSatFix navsatfix_msg;
// rosserial_arduino::Adc adc_msg;
std_msgs::Int32MultiArray int32_msg;

ros::Publisher gps_value("gps_value", &navsatfix_msg);
ros::Publisher gps_info("gps_info",  &int32_msg);

#define ROSSERIAL_BAUD 9600

const unsigned long INTERVAL=1000;
unsigned long time_p;

void setup(){
  Serial.begin(ROSSERIAL_BAUD);

  // 以下余計に見えるが消さない（消すと，ファーム書き込み後にボードが認識できなくなる） 
  Serial.println("GTOP Read Example");

  if (myI2CGPS.begin() == false)
  {
    Serial.println("Module failed to respond. Please check wiring.");
    while (1); //Freeze!
  }
  Serial.println("GPS module found!");

  nh.getHardware()->setBaud(ROSSERIAL_BAUD);
  nh.initNode();
  nh.advertise(gps_value);
  nh.advertise(gps_info);

  int32_msg.data_length=3;
  int32_msg.data[0]=0;
  int32_msg.data[1]=0;
  int32_msg.data[2]=0;

  time_p = millis();
}

void loop(){
  while (myI2CGPS.available()) //available() returns the number of new bytes available from the GPS module
    tinyGPS.encode(myI2CGPS.read()); //Feed the GPS parser

  if(millis()-time_p>INTERVAL){
    time_p=millis();

    navsatfix_msg.latitude  = tinyGPS.location.lat();     // latitude
    navsatfix_msg.longitude = tinyGPS.location.lng();     // longitude
    navsatfix_msg.altitude  = tinyGPS.altitude.value();   // altitude
 
    // navsatfix_msg.adc3 = gps.course.deg();
    // navsatfix_msg.adc4 = gps.speed.mph();

    // Number os Satellite
    int32_msg.data[0] = tinyGPS.satellites.value();
    
    // data, time
    int32_msg.data[1] = tinyGPS.date.value();
    int32_msg.data[2] = tinyGPS.time.value();
    
    // adc_msg.date.month();
    // adc_msg.date.day();
    // adc_msg.date.year();
    // adc_msg.time.hour();
    // adc_msg.time.minute();
    // adc_msg.time.second();

    gps_value.publish(&navsatfix_msg);
    delay(5);
    gps_info.publish(&int32_msg);
  }

  nh.spinOnce();
  delay(100);
}