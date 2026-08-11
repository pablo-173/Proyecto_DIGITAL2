#include <Arduino.h>
#include <driver/gpio.h>
#include <stdio.h>
#include "config.h"

#define led_R 27
#define led_G 25
#define led_B 33
#define b_1 13
#define sensorTemp 34
#define dis1 26
#define dis2 22
#define dis3 32
#define t0 1000
#define servo 23
#define freq 50
#define resolution 16
#define canal 0
#define IO_LOOP_DELAY 5000
unsigned long lastUpdate = 0;

void mensaje(AdafruitIO_Data *data);
void moverServo(int angulo);
void display(int numero);
void Timer(void);
void IRAM_ATTR onButton_1();
void IRAM_ATTR onTimer();

hw_timer_t * timer = NULL;
int T=0;
volatile int conDis=0;
int temp_1;
int temp_2;
int temp_3;
int lecturaTemp;
int estado_servo=0;
int readB=0;
int s1=0;
float voltaje;
float temperatura;
int tem10=0;
volatile bool botonpresionado=false;

AdafruitIO_Feed *temp = io.feed("temperatura");
AdafruitIO_Feed *led = io.feed("led");
AdafruitIO_Feed *estado_rejilla= io.feed("Estado_rejilla");


const byte seg[7] = {
  15, 2, 4, 5, 18,19,21
};

const byte numeros[10][7] = {
  {1, 1, 1, 1, 1, 1, 0}, // 0
  {0, 1, 1, 0, 0, 0, 0}, // 1
  {1, 1, 0, 1, 1, 0, 1}, // 2
  {1, 1, 1, 1, 0, 0, 1}, // 3
  {0, 1, 1, 0, 0, 1, 1}, // 4
  {1, 0, 1, 1, 0, 1, 1}, // 5
  {1, 0, 1, 1, 1, 1, 1}, // 6
  {1, 1, 1, 0, 0, 0, 0}, // 7
  {1, 1, 1, 1, 1, 1, 1}, // 8
  {1, 1, 1, 1, 0, 1, 1}  // 9
};


void setup (){

  io.connect();
  
  Serial.begin(115200);
  ledcSetup(canal, freq, resolution);
  ledcAttachPin(servo, canal);

pinMode(b_1, INPUT_PULLDOWN);
  for (int i=0; i<7; i++){
    pinMode(seg[i], OUTPUT);
  }
attachInterrupt(b_1, onButton_1, FALLING);
pinMode(sensorTemp, INPUT);
pinMode(dis1, OUTPUT);
pinMode(dis2, OUTPUT);
pinMode(dis3, OUTPUT);
pinMode(led_R, OUTPUT);
pinMode(led_G, OUTPUT);
pinMode(led_B, OUTPUT);

  Timer();
  led ->onMessage(mensaje);
  io.connect();
  while (io.status() < AIO_CONNECTED) {
    Serial.print(".");
    delay(500);

  }
  Serial.println();
  Serial.println(io.statusText());
  led->get();

}


void loop(){
  io.run();
  if (millis() - lastUpdate > IO_LOOP_DELAY) {
    lastUpdate = millis();
    temp->save(temperatura);
    if (estado_servo==0){
      estado_rejilla->save("Rejilla cerrada");
    }
    else if (estado_servo==1){
      estado_rejilla->save("Rejilla a la mitad");
    }
    else if (estado_servo==2){
      estado_rejilla->save("Rejilla abierta");
    }
  }
  if (botonpresionado) {
    botonpresionado = false;

    lecturaTemp = analogRead(sensorTemp);

    Serial.print("Lectura: ");
    Serial.println(lecturaTemp);
}
  voltaje=lecturaTemp*3.3/4095;
  temperatura=voltaje*100;
  tem10=temperatura*10;
  temp_1=tem10/100;
  temp_2=(tem10/10)%10;
  temp_3=tem10%10;


  if (temperatura < 23){
  estado_servo=0;
  moverServo(0);
  digitalWrite(led_R,LOW);
  digitalWrite(led_G,LOW);
  digitalWrite(led_B,HIGH);
}
else if (temperatura >= 23 && temperatura < 25){
  estado_servo=1;
  moverServo(90);
  digitalWrite(led_R,LOW);
  digitalWrite(led_G,HIGH);
  digitalWrite(led_B,LOW);
}
else if (temperatura >= 25 && temperatura < 27){
  estado_servo=1;
  moverServo(90);
  digitalWrite(led_R,HIGH);
  digitalWrite(led_G,HIGH);
  digitalWrite(led_B,LOW);
}
  else if (temperatura >= 27){
  estado_servo=2;
  moverServo(180);
  digitalWrite(led_R,HIGH);
  digitalWrite(led_G,LOW);
  digitalWrite(led_B,LOW);
}

}

void display(int numero){
for (int i=0; i<7; i++){
  digitalWrite(seg[i], numeros[numero][i]);
}
}

void Timer(void){
  timer = timerBegin(0, 80, true);
  timerAttachInterrupt(timer, &onTimer, true);

  timerAlarmWrite(timer, t0 , true);

  timerAlarmEnable(timer);
}

void IRAM_ATTR onTimer(){
conDis++;
  if (conDis>2){
    conDis=0;
  }
  if (conDis==0){
    digitalWrite(dis1, HIGH);
    digitalWrite(dis2, LOW);
    digitalWrite(dis3, LOW);
    display(temp_1);
  }
  else if (conDis==1){
    digitalWrite(dis1, LOW);
    digitalWrite(dis2, HIGH);
    digitalWrite(dis3, LOW);
    display(temp_2);
  }
  else if (conDis==2){
    digitalWrite(dis1, LOW);
    digitalWrite(dis2, LOW);
    digitalWrite(dis3, HIGH);
    display(temp_3);
  }

}


void IRAM_ATTR onButton_1(){
botonpresionado=true;

  }
void moverServo(int angulo) {
    angulo = constrain(angulo, 0, 180);
    int pulso = map(angulo, 0, 180, 500, 2500);
    uint32_t duty = (pulso * 65535UL) / 20000UL;
    ledcWrite(canal, duty);
}
void mensaje(AdafruitIO_Data *data) {
  Serial.print("received <- ");
  Serial.println(data->value());
  if(atoi(data->value())==1){
    digitalWrite(led_R, HIGH);
  }else{
    digitalWrite(led_R, LOW);
  }
}