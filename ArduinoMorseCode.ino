#include <WiFi.h>
#include <ctype.h>

char ssid[] = "";      
char pass[] = "";

WiFiServer server(80);

const int led = 12;
const int dotTime = 200;
const int dashTime = dotTime * 3;
const int symbolSpace = dotTime;
const int letterSpace = dotTime * 3;
const int wordSpace = dotTime * 7;

const char* morse[] = {
  "-----", ".----", "..---", "...--", "....-", ".....",
  "-....", "--...", "---..", "----.",
  ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..",
  ".---", "-.-", ".-..", "--", "-.", "---", ".--.", "--.-", ".-.",
  "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--.."
};

void blinkMessage(String msg) {
  Serial.print("Blinking message: ");
  Serial.println(msg);
  msg.toUpperCase();

  for (int i = 0; i < msg.length(); i++) {
    char c = msg[i];

    if (c == ' ') { delay(wordSpace); continue; }

    int index = -1;
    if (c >= '0' && c <= '9') index = c - '0';
    else if (c >= 'A' && c <= 'Z') index = c - 'A' + 10;

    if (index >= 0 && index < 36) {
      const char* code = morse[index];
      Serial.print(code);
      Serial.print(" ");

      for (int j = 0; code[j] != '\0'; j++) {
        digitalWrite(led, HIGH);
        delay((code[j] == '.') ? dotTime : dashTime);
        digitalWrite(led, LOW);
        delay(symbolSpace);
      }
      delay(letterSpace);
    }
  }
  Serial.println();
}

void setup() {

  pinMode(led, OUTPUT);
  Serial.begin(115200);
  while (!Serial);

  Serial.println("Connecting to WiFi...");
  WiFi.begin(ssid, pass);

  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }

  Serial.println("\nConnected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  Serial.println(WiFi.status());

  server.begin();
}

void loop() {
  WiFiClient client = server.available();
  if (!client) return;

  String request = client.readStringUntil('\r');
  client.flush();
  Serial.println(request);

  String message = "";
  int msgIndex = request.indexOf("msg=");
  if (msgIndex > 0) {
    message = request.substring(msgIndex + 4);
    int endIndex = message.indexOf(' ');
    if (endIndex > 0) message = message.substring(0, endIndex);

    message.replace("%20", " ");
    blinkMessage(message);
  }

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html");
  client.println("Connection: close");
  client.println();
  client.println("<!DOCTYPE html><html><head><meta charset='UTF-8'><title>Morse tester</title></head><body>");
  client.println("<h1>Morse Tester</h1>");
  client.println("<form action='/' method='GET'>");
  client.println("Enter your message:<br>");
  client.println("<input type='text' name='msg' style='width:200px;' placeholder='Type message here'><br><br>");
  client.println("<input type='submit' value='Send'>");
  client.println("</form>");
  if (message.length() > 0) {
    client.print("<p>Message: <b>");
    client.print(message);
    client.println("</b></p>");
  }
  client.println("</body></html>");
  client.stop();

  Serial.println("Client disconnected");
}
