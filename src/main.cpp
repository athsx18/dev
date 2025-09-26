
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <FS.h>
#include <SPIFFS.h>

// ---------- WIFI ----------
#define WIFI_SSID       "Aa"
#define WIFI_PASSWORD   "pallu1600"

// ---------- AWS ----------
#define AWS_IOT_ENDPOINT "aoc9g7r2xgtxe-ats.iot.us-east-1.amazonaws.com"
#define AWS_PORT 8883
#define PROVISIONING_TEMPLATE "GasMonitorTemplate"
#define CLAIM_CLIENT_ID "teez-claim"

// ---------- FILE PATHS ----------
#define DEVICE_CERT_PATH "/deviceCert.pem"
#define DEVICE_KEY_PATH  "/deviceKey.pem"
#define THING_NAME_PATH  "/thingName.txt"

// ---------- MQ6 ----------
#define MQ6_PIN 34   // ADC1 channel pin

// ---------- ROOT + CLAIM CERTS ----------
const char *root_ca PROGMEM = R"EOF(
-----BEGIN CERTIFICATE-----
MIIDQTCCAimgAwIBAgITBmyfz5m/jAo54vB4ikPmljZbyjANBgkqhkiG9w0BAQsF
ADA5MQswCQYDVQQGEwJVUzEPMA0GA1UEChMGQW1hem9uMRkwFwYDVQQDExBBbWF6
b24gUm9vdCBDQSAxMB4XDTE1MDUyNjAwMDAwMFoXDTM4MDExNzAwMDAwMFowOTEL
MAkGA1UEBhMCVVMxDzANBgNVBAoTBkFtYXpvbjEZMBcGA1UEAxMQQW1hem9uIFJv
b3QgQ0EgMTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBALJ4gHHKeNXj
ca9HgFB0fW7Y14h29Jlo91ghYPl0hAEvrAIthtOgQ3pOsqTQNroBvo3bSMgHFzZM
9O6II8c+6zf1tRn4SWiw3te5djgdYZ6k/oI2peVKVuRF4fn9tBb6dNqcmzU5L/qw
IFAGbHrQgLKm+a/sRxmPUDgH3KKHOVj4utWp+UhnMJbulHheb4mjUcAwhmahRWa6
VOujw5H5SNz/0egwLX0tdHA114gk957EWW67c4cX8jJGKLhD+rcdqsq08p8kDi1L
93FcXmn/6pUCyziKrlA4b9v7LWIbxcceVOF34GfID5yHI9Y/QCB/IIDEgEw+OyQm
jgSubJrIqg0CAwEAAaNCMEAwDwYDVR0TAQH/BAUwAwEB/zAOBgNVHQ8BAf8EBAMC
AYYwHQYDVR0OBBYEFIQYzIU07LwMlJQuCFmcx7IQTgoIMA0GCSqGSIb3DQEBCwUA
A4IBAQCY8jdaQZChGsV2USggNiMOruYou6r4lK5IpDB/G/wkjUu0yKGX9rbxenDI
U5PMCCjjmCXPI6T53iHTfIUJrU6adTrCC2qJeHZERxhlbI1Bjjt/msv0tadQ1wUs
N+gDS63pYaACbvXy8MWy7Vu33PqUXHeeE6V/Uq2V8viTO96LXFvKWlJbYK8U90vv
o/ufQJVtMVT8QtPHRh8jrdkPSHCa2XV4cdFyQzR1bldZwgJcJmApzyMZFo6IQ6XU
5MsI+yMRQ+hDKXJioaldXgjUkK642M4UwtBV8ob2xJNDd2ZhwLnoQdeXeGADbkpy
rqXRfboQnoZsG4q5WTP468SQvvG5
-----END CERTIFICATE-----
)EOF";

const char *claim_cert PROGMEM = R"KEY(
-----BEGIN CERTIFICATE-----
MIIDWTCCAkGgAwIBAgIUXsgY1xLQl+kzR/cTMI7uzoOWhywwDQYJKoZIhvcNAQEL
BQAwTTFLMEkGA1UECwxCQW1hem9uIFdlYiBTZXJ2aWNlcyBPPUFtYXpvbi5jb20g
SW5jLiBMPVNlYXR0bGUgU1Q9V2FzaGluZ3RvbiBDPVVTMB4XDTI1MDkwMzA1NTAy
NFoXDTQ5MTIzMTIzNTk1OVowHjEcMBoGA1UEAwwTQVdTIElvVCBDZXJ0aWZpY2F0
ZTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBAOJL29/ROGvKl6e9zgmX
zHWM5y1CNpEHjOfyuqQKWaXMCCGx1TgOe3y+mZQxfkTmmO0zZnH7W6CxtMQ9oHXl
ilXmTIPiKnu8z8Rc5/GEfNPr0FA8Uo/KdMVBmuaSEBziDBcI1n1Jxa057e7HAe+9
za9oD+xuuXgZmA5iN+9ppg4gFN6ssHkrcfYbUwcwqu/6nFC49pPRaoQVdVCiXoA2
MvSAU4lTNMVkjK6tN2ofb9NHj2vi5XFt3OoHthFbKuXk2oH1vCyGL9vyZmZMP/Ww
11IUf/BBHPT2cq3eTjXeJdzNprFs9Sd6oaq63vd/VUznOxdQ60RQxlQVXyHL/iug
PjECAwEAAaNgMF4wHwYDVR0jBBgwFoAUEthvnDZqReNCflgouqvJEGh9N0gwHQYD
VR0OBBYEFGbcNz4gyESQBamHSsLpGOJgG+NRMAwGA1UdEwEB/wQCMAAwDgYDVR0P
AQH/BAQDAgeAMA0GCSqGSIb3DQEBCwUAA4IBAQAs3OxDcr5LeeQGjUhCwmpY2wgc
9QJm3rwa3r6FWeXpD3haryql4l3zrR99/w9EW829p81QvC4kQUY+4QeQ1lYPEq8V
lWRKmwXkoktCsUq1Jee1TUMlJucnfIPQ05waqiPLkx0NmD9ryE+sJKCG2Cv9no71
otlw0susvN9b+a4XWJqcbfumxrlRT4jqOJa4yY0nxxonP4EQOQgka7GmtaFSUHGl
Z7Oa2Eprnsblvyg/yrkDRU60dZ+1tDxRkjnLRZcRw/44XRuIzFerweQF4cyud6/g
fI2l3d2vYWn9p0W7Ho8e0ILDHZ0hWbEUL2lEKEINO/WgwataYLE+IsKTPNYw
-----END CERTIFICATE-----
)KEY";

const char *claim_key PROGMEM = R"KEY(
-----BEGIN RSA PRIVATE KEY-----
MIIEowIBAAKCAQEA4kvb39E4a8qXp73OCZfMdYznLUI2kQeM5/K6pApZpcwIIbHV
OA57fL6ZlDF+ROaY7TNmcftboLG0xD2gdeWKVeZMg+Iqe7zPxFzn8YR80+vQUDxS
j8p0xUGa5pIQHOIMFwjWfUnFrTnt7scB773Nr2gP7G65eBmYDmI372mmDiAU3qyw
eStx9htTBzCq7/qcULj2k9FqhBV1UKJegDYy9IBTiVM0xWSMrq03ah9v00ePa+Ll
cW3c6ge2EVsq5eTagfW8LIYv2/JmZkw/9bDXUhR/8EEc9PZyrd5ONd4l3M2msWz1
J3qhqrre939VTOc7F1DrRFDGVBVfIcv+K6A+MQIDAQABAoIBAC1TsoPfPWTh3ISd
0RI81JhLE9cN5y4fjAq9pMLMy+4YsxxEqYej5voyl0KGs1sLsV/5prB3/39teN7B
1U0oIBBao8La31WPmTIkxdSri/FKz5vyqTrh+4ezP1qlsRKH+JH4lDXeO/kZnF3y
gKHLq9JRjrb16rJytfFTnQ6YY8l6JSgG6+GnsOgKyp351mrLFZJevAk6mQ6Msgmz
aiGTFOg/c5UYwmQ8M16ITO8A+oWPU4keZhHgGXFtmrNTZp9GTe2tX8MguLqB7y4q
0gNuAmK66QE95jFhjvfElEPPs/dJaYksDWRwMAB6t/ppE3Tdj0w0l5oSTjt3aM0j
zBb+4hECgYEA8S0kgq2PGEkPxuvLag8qX97CaN4ezw506whsyWrg0d5qQl05SBPL
xITHnMxovCMZKyFVAXdXZh/gQLRyT/OlQUnSJCI6Av26/J/3u/YdpSUzLuOCu/xz
4qgQvHgN0PjSoANbqvXDvayADDloYhfp1anbLGkrFzKS11O+xM51Ba0CgYEA8DSV
HECDR5BiJFKxmGPREUxgjq+A1UeHmvzEfqgPkqxDMpFyBi7EakSK81fhJaVrUEET
4jdl6HmNZEzbjll+Cg6YJcT6kCWtdq7UmY/8PHoy78+WgjdAis8v9Ieob27EdqrW
mRHCWVyBwwWGDef1GtF8nSnbtThLgr5DVkoEwxUCgYEAnqYKeWgAVIJjPYCI2+jE
ADLCAkfzTlN9N8rf/RMwdv3vOl6murJC/bA2uv9/+hrAiK2xhHhj5ssbMpVBCTUG
RU9xS9G0BZmxMlNsnJmG4Mb6x2Jj8pNcDAJwl/oFZKz5qMbsuyZWL+RUizYMY1LF
wIaupaU88lKTY9A0ErSZKDUCgYBIp67+d6j9yXdWA0lCjdacA90k64LtgBBNWe1Z
Xh4vwDknH4U8x4KTnh3lUwx/5ZQbF0QbZaRGeBXDY9f5K6qLAjUVH4qmdS8Nuf4G
YN3rsQ6dKM4envW/xsF7lljlM7zrI+t7Kzr86pU5Vv9gT2v866Zkp1eUbe2xIzmc
7RCZrQKBgA8H5G/BVWCB0ygfJfMKaa2ZFJKCug9xuWLAbGF/iir9Xs8cu2WcmzVF
qeEoCaSh+72pzXv94vYAAsHcmhxdQgKdgM9kr32UK6E6nyu4uK6bGaYLjxKL1N33
GJnCKNjWCB103ucYRwcCSoppF+VSVp9JQ8acNhZqKHQ3dt8MThmQ
-----END RSA PRIVATE KEY-----
)KEY";

// ---------- GLOBALS ----------
WiFiClientSecure net;
PubSubClient client(net);

String newCert, newKey, thingName;
bool provisioned = false;
unsigned long lastPublish = 0;

// ---------- HELPERS ----------
void saveFile(const char *path, const String &data) {
  File f = SPIFFS.open(path, FILE_WRITE);
  if (!f) {
    Serial.printf("❌ Failed to open %s for writing\n", path);
    return;
  }
  f.print(data);
  f.close();
  Serial.printf("✅ Saved %s\n", path);
}

String readFile(const char *path) {
  File f = SPIFFS.open(path);
  if (!f) return "";
  String content = f.readString();
  f.close();
  return content;
}

// ---------- SENSOR ----------
float readMQ6() {
  int raw = analogRead(MQ6_PIN);
  float voltage = (raw / 4095.0) * 3.3;  // ESP32 ADC is 12-bit, 0–4095
  float ppm = voltage * 1000;            // rough scaling (needs calibration)
  return ppm;
}

void publishGasData() {
  float ppm = readMQ6();

  StaticJsonDocument<256> doc;
  doc["thingName"] = thingName;
  doc["gas_ppm"] = ppm;

  char payload[256];
  serializeJson(doc, payload);

  if (client.connected()) {
    client.publish("gasmonitor/data", payload);
    Serial.printf("📤 Published: %s\n", payload);
  }
}

// ---------- MESSAGE HANDLER ----------
void messageHandler(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  Serial.printf("\n📩 Message [%s]: %s\n", topic, msg.c_str());

  StaticJsonDocument<8192> doc;
  if (deserializeJson(doc, msg)) return;

  // Step 1: Cert creation
  if (String(topic) == "$aws/certificates/create/json/accepted") {
    newCert = doc["certificatePem"].as<String>();
    newKey  = doc["privateKey"].as<String>();
    String token = doc["certificateOwnershipToken"].as<String>();

    Serial.println("✅ Got new cert + key from AWS");

    String reqTopic = "$aws/provisioning-templates/" + String(PROVISIONING_TEMPLATE) + "/provision/json";
    String payload = "{\"certificateOwnershipToken\":\"" + token + "\",\"parameters\":{\"SerialNumber\":\"Teez-" + String((uint32_t)ESP.getEfuseMac()) + "\"}}";
    client.publish(reqTopic.c_str(), payload.c_str());
    Serial.println("📤 Sent provisioning request");
  }

  // Step 2: Provisioning response
  if (String(topic).endsWith("/provision/json/accepted")) {
    thingName = doc["thingName"].as<String>();
    Serial.printf("🎉 Provisioning succeeded! ThingName=%s\n", thingName.c_str());

    // Save identity for future boots
    saveFile(DEVICE_CERT_PATH, newCert);
    saveFile(DEVICE_KEY_PATH, newKey);
    saveFile(THING_NAME_PATH, thingName);

    Serial.println("👉 Please reboot device to use permanent cert.");
    provisioned = true;
  }
}

// ---------- AWS CONNECT (CLAIM) ----------
void connectAWSWithClaim() {
  net.setCACert(root_ca);
  net.setCertificate(claim_cert);
  net.setPrivateKey(claim_key);

  client.setServer(AWS_IOT_ENDPOINT, AWS_PORT);
  client.setCallback(messageHandler);

  while (!client.connected()) {
    Serial.print("🔌 Connecting with claim cert...");
    if (client.connect(CLAIM_CLIENT_ID)) {
      Serial.println("connected!");
    } else {
      Serial.print(".");
      delay(1000);
    }
  }

  client.subscribe("$aws/certificates/create/json/accepted");
  client.subscribe("$aws/certificates/create/json/rejected");

  String respTopic = "$aws/provisioning-templates/" + String(PROVISIONING_TEMPLATE) + "/provision/json/accepted";
  client.subscribe(respTopic.c_str());
  client.subscribe((respTopic.substring(0, respTopic.length()-8) + "rejected").c_str());

  client.publish("$aws/certificates/create/json", "{}");
  Serial.println("📤 Requested new certificate...");
}

// ---------- AWS CONNECT (PERMANENT) ----------
void connectAWSWithPermanent() {
  String deviceCert = readFile(DEVICE_CERT_PATH);
  String deviceKey  = readFile(DEVICE_KEY_PATH);
  thingName         = readFile(THING_NAME_PATH);

  if (deviceCert == "" || deviceKey == "" || thingName == "") {
    Serial.println("⚠️ No permanent cert found, fallback to claim.");
    connectAWSWithClaim();
    return;
  }

  net.setCACert(root_ca);
  net.setCertificate(deviceCert.c_str());
  net.setPrivateKey(deviceKey.c_str());

  client.setServer(AWS_IOT_ENDPOINT, AWS_PORT);
  client.setCallback(messageHandler);

  while (!client.connected()) {
    Serial.printf("🔌 Connecting as %s ...", thingName.c_str());
    if (client.connect(thingName.c_str())) {
      Serial.println("connected!");
      client.publish("gasmonitor/hello", "Hello from permanent identity!");
    } else {
      Serial.print(".");
      delay(1000);
    }
  }
}

// ---------- AWS TASK ----------
void awsTask(void *param) {
  while (true) {
    client.loop();

    if (millis() - lastPublish > 20000 && client.connected() && thingName.length() > 0) {
      publishGasData();
      lastPublish = millis();
    }

    vTaskDelay(10 / portTICK_PERIOD_MS); // small yield
  }
}

// ---------- SETUP ----------
void setup() {
  Serial.begin(115200);
  delay(2000);

  if (!SPIFFS.begin(true)) {
    Serial.println("❌ SPIFFS mount failed!");
    return;
  }

  pinMode(MQ6_PIN, INPUT);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.println("Connecting to WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" connected!");

  // Try permanent first
  connectAWSWithPermanent();

  // Create AWS task (instead of loop work)
  xTaskCreatePinnedToCore(
    awsTask,
    "awsTask",
    8192,
    NULL,
    1,
    NULL,
    1
  );
}

// ---------- LOOP ----------
void loop() {
  // left empty
}