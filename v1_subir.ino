#include <WiFi.h>
#include <HTTPClient.h>
#include <Crescer.h>

const char* ssid = "node do wifi";
const char* password = "senha do wifi";

String botToken = "numero_aqui:um monde de letras e numeros aqui";
String chatID = "numero diferente do botToken";

int alarme = 0;
int automaOn = 0;
int btLigaOld = 1;


int vetorOpto[8] = { 23, 18, 14, 27, 15, 2, 5, 19 };

Tempora temp1;
Tempora tempAlarm1;
Tempora tempUpdate;

void sendTelegramMessage(String msg) {
  HTTPClient http;

  String url =
    "https://api.telegram.org/bot" + botToken + "/sendMessage?chat_id=" + chatID + "&text=" + msg;

  http.begin(url);
  http.GET();
  http.end();
}

long last_update_id = 0;


void checkTelegramCommands() {

  HTTPClient http;

  String url =
    "https://api.telegram.org/bot" + botToken + "/getUpdates?offset=" + String(last_update_id + 1);

  http.begin(url);
  int httpCode = http.GET();

  if (httpCode > 0) {

    String payload = http.getString();

    Serial.println(payload);

    int pos = payload.indexOf("\"update_id\":");

    if (pos != -1) {

      int start = pos + 12;
      int end = payload.indexOf(",", start);

      last_update_id = payload.substring(start, end).toInt();
    }

    if (payload.indexOf("\"text\":\"0\"") != -1) {
      Serial.println("Manter alarme ativo");
      // alarmeAtivo = true;
    }

    if (payload.indexOf("\"text\":\"1\"") != -1) {
      Serial.println("Desativar alarme");
       alarme = 0;
    }

    if (payload.indexOf("\"text\":\"2\"") != -1) {
      Serial.println("Ligar bomba");
      automaOn = 1;
       alarme = 0;
    }
  }

  http.end();
}



void setup() {
  Serial.begin(115200);



  pinMode(32, OUTPUT);
  pinMode(33, OUTPUT);
  pinMode(4, OUTPUT);

  temp1.defiSP(500);
  tempAlarm1.defiSP(10000);
  tempUpdate.defiSP(3000);

  for (int i = 0; i < 8; i++) {
    pinMode(vetorOpto[i], INPUT_PULLUP);
  }

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("WiFi conectado");
  //btLigaOld = digitalRead(vetorOpto[2]);
}



void loop() {

  int nivelAlto = digitalRead(vetorOpto[0]);
  int nivelBaixo = digitalRead(vetorOpto[1]);
  int btLiga = digitalRead(vetorOpto[2]);


  if (btLiga != btLigaOld) {
    if (!btLiga) {
      automaOn = 1;
    } else {
      automaOn = 0;
      alarme = 0;
    }

    btLigaOld = btLiga;
  }


  if (temp1.Saida(1)) {
    Serial.print(nivelAlto);
    Serial.print(nivelBaixo);
    Serial.print(" ");
    Serial.print(automaOn);
    Serial.print(" ");
    Serial.print(alarme);
    Serial.println();

    if (alarme) digitalWrite(32, 1 - digitalRead(32));
    temp1.Saida(0);
  }


  if (automaOn) {
    if (nivelBaixo == 1) digitalWrite(4, 1);
    if (nivelAlto == 0) digitalWrite(4, 0);
  }

  else {
    digitalWrite(4, 0);
   if (!alarme) digitalWrite(32, 0);

   tempAlarm1.Saida(0);
  }

  if (automaOn) {
    if (tempAlarm1.Saida(nivelBaixo)) {

      sendTelegramMessage(
        "⚠️ Caixa de Agua nao esta enchendo%0A%0A"
        "Escolha uma opcao:%0A"
        "0 - Manter alarme ativo%0A"
        "1 - Desativar alarme%0A"
        "2 - Ligar bomba remotamente");

      automaOn = 0;
      alarme = 1;
      tempAlarm1.Saida(0);
    }
  }

  if (tempUpdate.Saida(1)) {

    checkTelegramCommands();
    tempUpdate.Saida(0);
  }
}