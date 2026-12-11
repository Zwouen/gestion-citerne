// Gestion automatisée d'une citerne - BTS CIEL ER - ESP32-S3-DevKitC-1 (Mokxi + montage réel)
// 3 détecteurs de niveau N1/N2/N3 (flotteurs à contact) ; pompes = double module relais + 2 mini pompes 5 V ; sirène = buzzer actif 5 V
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Broches (aucune broche de démarrage, USB, flash ou PSRAM)
// N1..N3 : GPIO -> interrupteur -> GND (INPUT_PULLUP, fermé = LOW) ; P1/P2 : GPIO -> IN du module relais (HIGH = pompe en marche)
// RESET : GPIO7 -> bouton-poussoir -> GND (INPUT_PULLUP, appuyé = LOW) : acquitte un défaut capteur
// Sirène : GPIO41 -> 1 kohm -> base du transistor 2N2222 (10 kohms base-GND, émetteur à GND) ; collecteur -> buzzer (-) ; buzzer (+) -> +5 V
// Voyant : GPIO42 -> 220 ohms -> LED rouge -> GND
const uint8_t PIN_N[3] = {4, 5, 6};
const uint8_t PIN_P1 = 1, PIN_P2 = 2, PIN_V1 = 42, PIN_BZ = 41, PIN_SDA = 8, PIN_SCL = 9, PIN_RST = 7;
// Objets et état du système partagé par les sorties et le LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);
const char *NOMS[] = {"NIVEAU 0", "NIVEAU 1", "NIVEAU 2", "CRITIQUE", "ERREUR NIVEAU"};
uint8_t combo = 0xFF, niveau = 0;
bool p1, p2, alarme, erreur;  // erreur = défaut verrouillé : reste actif jusqu'à l'appui sur RESET
bool capt[3];  // état fonctionnel des détecteurs N1..N3 (1 = seuil atteint)

// Affichage LCD : niveau ou alerte en ligne 1, état des pompes en ligne 2
void afficherLCD() {
  char l1[17], l2[17];
  if (erreur) {
    strcpy(l1, "ERREUR NIVEAU");
    strcpy(l2, niveau == 4 ? "POMPES ARRETEES" : "APPUYER RESET");  // capteurs redevenus cohérents : attendre l'acquittement
  } else {
    if (niveau < 3) snprintf(l1, sizeof l1, "CITERNE:NIVEAU %u", niveau);
    else strcpy(l1, "ALERTE CRITIQUE!");
    snprintf(l2, sizeof l2, "P1:%-3s P2:%s", p1 ? "ON" : "OFF", p2 ? "ON" : "OFF");
  }
  lcd.setCursor(0, 0); lcd.printf("%-16s", l1);
  lcd.setCursor(0, 1); lcd.printf("%-16s", l2);
}

// Détecteurs : contact fermé vers GND = LOW = seuil atteint (état électrique LOW -> état fonctionnel 1)
void lireInterrupteurs() {
  for (uint8_t i = 0; i < 3; i++) capt[i] = digitalRead(PIN_N[i]) == LOW;
}

// Bouton RESET : acquitte le défaut et force un nouveau calcul (si les capteurs sont encore incohérents, le défaut revient)
void lireReset() {
  if (erreur && digitalRead(PIN_RST) == LOW) {
    erreur = false;
    combo = 0xFF;
    Serial.println("RESET : défaut acquitté");
  }
}

// Niveau et commandes d'après les 3 détecteurs (recalcul seulement si la combinaison change)
// Combinaison incohérente = état sûr verrouillé (pompes arrêtées) jusqu'à l'appui sur RESET
void lireCiterne() {
  uint8_t c = 0;
  for (uint8_t i = 0; i < 3; i++) c = (c << 1) | capt[i];
  if (c == combo) return;
  combo = c;
  niveau = c == 0b000 ? 0 : c == 0b100 ? 1 : c == 0b110 ? 2 : c == 0b111 ? 3 : 4;
  if (niveau == 4) erreur = true;  // pas de remise à zéro automatique
  p1 = !erreur && niveau >= 1;
  p2 = !erreur && niveau >= 2;
  alarme = niveau == 3;
  afficherLCD();
  Serial.printf("N1N2N3=%u%u%u -> %s | P1:%u P2:%u Alarme:%u\n", c >> 2, (c >> 1) & 1, c & 1, NOMS[niveau], p1, p2, alarme);
}

// Sorties : pompes, sirène (buzzer continu au niveau critique), voyant fixe (critique) ou clignotant 2 Hz (défaut capteur)
void appliquerSorties() {
  digitalWrite(PIN_P1, p1);
  digitalWrite(PIN_P2, p2);
  digitalWrite(PIN_BZ, alarme);
  digitalWrite(PIN_V1, alarme || (erreur && (millis() / 250) % 2));
}

// Initialisation : sorties à l'arrêt, entrées pull-up (détecteurs + RESET), LCD
void setup() {
  for (uint8_t s : {PIN_P1, PIN_P2, PIN_V1, PIN_BZ}) { pinMode(s, OUTPUT); digitalWrite(s, LOW); }
  for (uint8_t n : PIN_N) pinMode(n, INPUT_PULLUP);
  pinMode(PIN_RST, INPUT_PULLUP);
  Serial.begin(115200);
  Wire.begin(PIN_SDA, PIN_SCL);
  lcd.init();
  lcd.backlight();
}

// Boucle : détecteurs et RESET lus toutes les 100 ms, puis mise à jour des sorties
void loop() {
  static uint32_t t = 0;
  if (millis() - t >= 100) { t = millis(); lireInterrupteurs(); lireReset(); lireCiterne(); }
  appliquerSorties();
}
