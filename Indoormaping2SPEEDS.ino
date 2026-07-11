#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

const char* ssid = "IndoorBot";
const char* password = "telegram14";

WebServer server(80);

Servo radar;

#define TRIG 33
#define ECHO 32
#define SERVO_PIN 25

#define AIN1 13
#define AIN2 12
#define BIN1 14
#define BIN2 27
#define STBY 26

#define PWM_FREQ 1000
#define PWM_RESOLUTION 8

#define AIN1_CH 4
#define AIN2_CH 5
#define BIN1_CH 6
#define BIN2_CH 7

int leftSpeed = 135;
int rightSpeed = 155;

float distance = 0;
int servoAngle = 90;
String direction = "STOP";
String statusRobot = "CONNECTED";


String webpage =
"<!DOCTYPE html>"
"<html>"
"<head>"
"<meta charset='UTF-8'>"
"<meta name='viewport' content='width=device-width, initial-scale=1'>"
"<title>Indoor Robot</title>"
"<style>"
"body{font-family:Arial;background:#111;color:white;text-align:center;padding:30px;}"
".box{background:#222;padding:20px;border-radius:10px;display:inline-block;}"
"h1{color:#00ff99;}"
"</style>"
"</head>"
"<body>"
"<div class='box'>"
"<h1>Indoor Mapping Robot</h1>"
"<h2>ESP32 Dashboard</h2>"
"<p>Status : <span id='status'>Connected</span></p>"
"<p>Distance : <span id='distance'>0</span> cm</p>"
"<p>Direction : <span id='direction'>Stop</span></p>"
"<p>Servo : <span id='servo'>90</span>°</p>"
"</div>"
"<canvas id='map' width='350' height='350' style='background:black;border:2px solid white;'></canvas>"
"<br><br>"

"<script>"
"const canvas=document.getElementById('map');"
"const ctx=canvas.getContext('2d');"
"setInterval(function(){"
"fetch('/data')"
".then(response=>response.json())"
".then(data=>{"
"document.getElementById('distance').innerHTML=data.distance;"
"document.getElementById('servo').innerHTML=data.servo;"
"document.getElementById('direction').innerHTML=data.direction;"
"document.getElementById('status').innerHTML=data.status;"



"ctx.fillStyle='red';"
"ctx.beginPath();"
"ctx.arc(175,330,6,0,6.28);"
"ctx.fill();"

"ctx.fillStyle='lime';"
"ctx.beginPath();"

"let rad=(data.servo-90)*Math.PI/180;"

"let x=175+data.distance*2*Math.sin(rad);"
"let y=330-data.distance*2*Math.cos(rad);"

"ctx.arc(x,y,4,0,6.28);"
"ctx.fill();"

"});"
"},100);"
"</script>"

"</body>"
"</html>";

void handleRoot()
{
  server.send(200, "text/html", webpage);
}

float getDistance()
{
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG, LOW);

  long duration = pulseIn(ECHO, HIGH, 30000);

  if (duration == 0)
    return -1;

  return duration * 0.0343 / 2.0;
}


void forward()
{
  ledcWrite(AIN1_CH, leftSpeed);
  ledcWrite(AIN2_CH, 0);

  ledcWrite(BIN1_CH, rightSpeed);
  ledcWrite(BIN2_CH, 0);
}


void stopRobot()
{
  ledcWrite(AIN1_CH, 0);
  ledcWrite(AIN2_CH, 0);

  ledcWrite(BIN1_CH, 0);
  ledcWrite(BIN2_CH, 0);
}

void left()
{
  ledcWrite(AIN1_CH, 0);
  ledcWrite(AIN2_CH, 1.6*leftSpeed);

  ledcWrite(BIN1_CH, 1.6*rightSpeed);
  ledcWrite(BIN2_CH, 0);
}

void right()
{
  ledcWrite(AIN1_CH, 1.6*leftSpeed);
  ledcWrite(AIN2_CH, 0);

  ledcWrite(BIN1_CH, 0);
  ledcWrite(BIN2_CH, 1.6*rightSpeed);
}

void handleData()
{
  String json = "{";
  json += "\"distance\":" + String(distance) + ",";
  json += "\"servo\":" + String(servoAngle) + ",";
  json += "\"direction\":\"" + direction + "\",";
  json += "\"status\":\"" + statusRobot + "\"";
  json += "}";

  server.send(200, "application/json", json);
}

void setup()
{
  Serial.begin(115200);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  radar.attach(SERVO_PIN);
  radar.write(90);

  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  pinMode(STBY, OUTPUT);

  digitalWrite(STBY, HIGH);
  ledcSetup(AIN1_CH, PWM_FREQ, PWM_RESOLUTION);
  ledcAttachPin(AIN1, AIN1_CH);

  ledcSetup(AIN2_CH, PWM_FREQ, PWM_RESOLUTION);
  ledcAttachPin(AIN2, AIN2_CH);

  ledcSetup(BIN1_CH, PWM_FREQ, PWM_RESOLUTION);
  ledcAttachPin(BIN1, BIN1_CH);

  ledcSetup(BIN2_CH, PWM_FREQ, PWM_RESOLUTION);
  ledcAttachPin(BIN2, BIN2_CH);



  WiFi.softAP(ssid, password);

  Serial.println("WiFi Started");
  Serial.print("IP Address : ");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/data", handleData);

  server.begin();
}

void loop()
{
  server.handleClient();

  static int angle = 20;
static int step = 5;

radar.write(angle);
servoAngle = angle;

delay(30);

distance = getDistance();

angle += step;

if(angle >= 160 || angle <= 20)
{
  step = -step;
}

  if(distance > 25 || distance == -1)
  {
    forward();
    direction = "FORWARD";
    statusRobot = "MOVING";
  }
  else
  {
    stopRobot();
    direction = "STOP";
    statusRobot = "OBSTACLE";

    radar.write(150);
    delay(500);
    float leftDist = getDistance();

    radar.write(30);
    delay(500);
    float rightDist = getDistance();

    servoAngle = angle;
    radar.write(angle);
    delay(100);

    if(leftDist > rightDist)
    {
      left();
      direction = "LEFT";
      delay(500);
    }
    else
    {
      right();
      direction = "RIGHT";
      delay(500);
    }

    stopRobot();
  }

 
  delay(100);
}