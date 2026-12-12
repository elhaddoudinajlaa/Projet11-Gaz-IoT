
#include <WiFi.h>
#include <PubSubClient.h>

// ===============================
// 1. CONNEXION WI-FI
// ===============================
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// ===============================
// 2. BROKER MQTT
// ===============================
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;

WiFiClient espClient;
PubSubClient client(espClient);

// Topics MQTT
const char* TOPIC_GAZ = "iot_tdia2/najlaa_bouchra/gaz";
const char* TOPIC_ETAT = "iot_tdia2/najlaa_bouchra/etat";
const char* TOPIC_ALARME = "iot_tdia2/najlaa_bouchra/alarme";
const char* TOPIC_RELAIS = "iot_tdia2/najlaa_bouchra/relais";
const char* TOPIC_CONNEXION = "iot_tdia2/najlaa_bouchra/connexion";
// Gestion des reconnexions
unsigned long dernierEssaiMQTT = 0;
const unsigned long INTERVALLE_RECONNEXION = 5000;

// Publication périodique
unsigned long dernierePublication = 0;
const unsigned long INTERVALLE_PUBLICATION = 1000;

// ===============================
// 3. BROCHES
// ===============================
const int MQ2_PIN = 34;
const int LED_VERTE = 25;
const int LED_ROUGE = 26;
const int BUZZER = 27;
const int RELAIS = 18;

// ===============================
// 4. SEUILS
// ===============================
const int SEUIL_PRE_ALERTE = 30;
const int SEUIL_RETOUR_NORMAL = 25;

const int SEUIL_DANGER = 60;
const int SEUIL_RETOUR_PRE_ALERTE = 50;

// ===============================
// 5. LES TROIS ETATS
// ===============================
enum EtatGaz {
  NORMAL,
  PRE_ALERTE,
  DANGER
};

EtatGaz etatActuel = NORMAL;

// Clignotement LED rouge
unsigned long tempsPrecedent = 0;
const unsigned long INTERVALLE_CLIGNOTEMENT = 500;
bool ledRougeEtat = false;

// ===============================
// 6. CONNEXION WI-FI
// ===============================
void connecterWiFi() {
  Serial.println("Connexion au Wi-Fi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
}

// ===============================
// 7. RECONNEXION MQTT
// ===============================
void reconnecterMQTT() {

  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (client.connected()) {
    return;
  }

  if (millis() - dernierEssaiMQTT < INTERVALLE_RECONNEXION) {
    return;
  }

  dernierEssaiMQTT = millis();

  Serial.print("Connexion au broker MQTT...");

  // Message Last Will si l'ESP32 se déconnecte brutalement
  if (
        client.connect(
    "ESP32-Najlaa-Bouchra-2026",
        TOPIC_CONNEXION,
        0,
        true,
        "hors ligne")) {

    Serial.println("Connecte !");

    client.publish(TOPIC_CONNEXION, "en ligne", true);

  } else {

    Serial.print("Echec MQTT. Code : ");
    Serial.println(client.state());
  }
}

// ===============================
// 8. PUBLICATION MQTT
// ===============================
void publierDonnees(int valeurGaz) {

  if (!client.connected()) {
    return;
  }

  const char* niveau;

  switch (etatActuel) {
    case NORMAL:
      niveau = "NORMAL";
      break;

    case PRE_ALERTE:
      niveau = "PRE-ALERTE";
      break;

    case DANGER:
      niveau = "DANGER";
      break;
  }

  // Publication de la valeur du gaz
  char valeur[10];
  snprintf(valeur, sizeof(valeur), "%d", valeurGaz);

  client.publish(TOPIC_GAZ, valeur, true);

  // Publication du niveau de risque
  client.publish(TOPIC_ETAT, niveau, true);

  // L'alarme sonore est active uniquement en cas de danger
  client.publish(
    TOPIC_ALARME,
    etatActuel == DANGER ? "ON" : "OFF",
    true
  );

  // Publication de l'état du relais
  client.publish(
    TOPIC_RELAIS,
    etatActuel == DANGER ? "ON" : "OFF",
    true
  );

  Serial.println("Donnees publiees via MQTT !");
}

// ===============================
// 9. INITIALISATION
// ===============================
void setup() {

  Serial.begin(115200);

  pinMode(LED_VERTE, OUTPUT);
  pinMode(LED_ROUGE, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(RELAIS, OUTPUT);

  digitalWrite(LED_VERTE, LOW);
  digitalWrite(LED_ROUGE, LOW);
  digitalWrite(RELAIS, LOW);

  Serial.println("Systeme de detection de gaz");

  // Configuration MQTT
  client.setServer(mqtt_server, mqtt_port);
  client.setSocketTimeout(2);

  // Démarrage du Wi-Fi
  connecterWiFi();
}

// ===============================
// 10. BOUCLE PRINCIPALE
// ===============================
void loop() {

  // --------------------------------
  // A. Lecture du capteur
  // --------------------------------
  int valeurBrute = analogRead(MQ2_PIN);

  int valeurGaz = map(valeurBrute, 0, 4095, 0, 100);
  valeurGaz = constrain(valeurGaz, 0, 100);

  // --------------------------------
  // B. Gestion de l'hysteresis
  // --------------------------------
  switch (etatActuel) {

    case NORMAL:
      if (valeurGaz >= SEUIL_DANGER) {
        etatActuel = DANGER;
      }
      else if (valeurGaz >= SEUIL_PRE_ALERTE) {
        etatActuel = PRE_ALERTE;
      }
      break;

    case PRE_ALERTE:
      if (valeurGaz >= SEUIL_DANGER) {
        etatActuel = DANGER;
      }
      else if (valeurGaz <= SEUIL_RETOUR_NORMAL) {
        etatActuel = NORMAL;
      }
      break;

    case DANGER:
      if (valeurGaz <= SEUIL_RETOUR_PRE_ALERTE) {
        etatActuel = PRE_ALERTE;
      }
      break;
  }

  // --------------------------------
  // C. Actions selon le niveau de risque
  // --------------------------------
  switch (etatActuel) {

    case NORMAL:
      digitalWrite(LED_VERTE, HIGH);
      digitalWrite(LED_ROUGE, LOW);
      noTone(BUZZER);
      digitalWrite(RELAIS, LOW);
      ledRougeEtat = false;
      break;

    case PRE_ALERTE:
      digitalWrite(LED_VERTE, LOW);
      noTone(BUZZER);
      digitalWrite(RELAIS, LOW);

      if (millis() - tempsPrecedent >=
          INTERVALLE_CLIGNOTEMENT) {

        tempsPrecedent = millis();
        ledRougeEtat = !ledRougeEtat;
        digitalWrite(LED_ROUGE, ledRougeEtat);
      }
      break;

    case DANGER:
      digitalWrite(LED_VERTE, LOW);
      digitalWrite(LED_ROUGE, HIGH);
      tone(BUZZER, 1000);
      digitalWrite(RELAIS, HIGH);
      ledRougeEtat = true;
      break;
  }

  // --------------------------------
  // D. Gestion de la connexion MQTT
  // --------------------------------
  reconnecterMQTT();

  if (client.connected()) {
    client.loop();
  }

  // --------------------------------
  // E. Publication toutes les secondes
  // --------------------------------
  if (millis() - dernierePublication >=
      INTERVALLE_PUBLICATION) {

    dernierePublication = millis();
    publierDonnees(valeurGaz);
  }

  // --------------------------------
  // F. Affichage série
  // --------------------------------
  static unsigned long dernierAffichage = 0;

  if (millis() - dernierAffichage >= 200) {

    dernierAffichage = millis();

    Serial.print("Valeur brute : ");
    Serial.print(valeurBrute);

    Serial.print(" | Niveau : ");
    Serial.print(valeurGaz);

    Serial.print(" | Etat : ");

    switch (etatActuel) {
      case NORMAL:
        Serial.println("NORMAL");
        break;

      case PRE_ALERTE:
        Serial.println("PRE-ALERTE");
        break;

      case DANGER:
        Serial.println("DANGER");
        break;
    }
  }
}
