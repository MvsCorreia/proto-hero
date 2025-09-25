// ================================================================
//      PROTOBOARD HERO: EDIÇÃO CONECTADA (CÉREBRO DO JOGO)
//                  VERSÃO CORRIGIDA
// ================================================================

#include "pitches.h" // Certifique-se de que o arquivo pitches.h está no seu sketch

// --- PINAGEM ---
const int rowPins[] = {2, 3, 4, 5, 9};
const int colPins[] = {6, 7, 8};
const int buttonPins[] = {A0, A1, A2};
const int buzzerPin = 11;
const int relayPin = 10;

// --- ESTRUTURAS DE DADOS ---
struct GameNote {
  unsigned long beat;
  int track;
  int pitch;
};

struct ActiveNote {
  int track;
  int pitch;
  int position;
  bool active = false;
};

// --- PARTITURA ---
GameNote song[] = {
  {4, 0, NOTE_C4}, {6, 0, NOTE_C4}, {8, 1, NOTE_G4}, {10, 1, NOTE_G4},
  {12, 2, NOTE_A4}, {14, 2, NOTE_A4}, {16, 1, NOTE_G4}, {20, 2, NOTE_F4},
  {22, 2, NOTE_F4}, {24, 1, NOTE_E4}, {26, 1, NOTE_E4}, {28, 0, NOTE_D4},
  {30, 0, NOTE_D4}, {32, 1, NOTE_C4}
};
const int songLength = sizeof(song) / sizeof(song[0]);
int nextNoteIndex = 0;

// --- VARIÁVEIS DE JOGO ---
ActiveNote activeNotes[15];
int bpm = 120;
unsigned long beatInterval = 60000 / bpm;
unsigned long lastBeatTime = 0;
unsigned long currentBeat = 0;
int score = 0;
int combo = 0;
bool gameRunning = true;

void setup() {
  Serial.begin(9600);
  Serial.println("GAME_ENGINE;READY");

  for (int i = 0; i < 5; i++) pinMode(rowPins[i], OUTPUT);
  for (int i = 0; i < 3; i++) pinMode(colPins[i], OUTPUT);
  for (int i = 0; i < 3; i++) pinMode(buttonPins[i], INPUT_PULLUP);
  pinMode(buzzerPin, OUTPUT);
  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, LOW);
}

void loop() {
  if (!gameRunning) return;

  if (millis() - lastBeatTime >= beatInterval) {
    lastBeatTime = millis();
    currentBeat++;

    for (int i = 0; i < 15; i++) {
      if (activeNotes[i].active) {
        activeNotes[i].position++;
        if (activeNotes[i].position > 4) {
          activeNotes[i].active = false;
          handleMiss();
        }
      }
    }

    // ======================================================================
    //                        AQUI ESTÁ A CORREÇÃO
    // Comparamos o beat da partitura diretamente com o beat atual do jogo
    // ======================================================================
    if (nextNoteIndex < songLength && song[nextNoteIndex].beat == currentBeat) {
      spawnNote(song[nextNoteIndex]);
      nextNoteIndex++;
    }

    if (nextNoteIndex >= songLength && countActiveNotes() == 0) {
      endGame();
    }
  }

  checkPlayerInput();
  displayMatrix();
}

// --- FUNÇÕES DE JOGO ---
void spawnNote(GameNote note) {
  for (int i = 0; i < 15; i++) {
    if (!activeNotes[i].active) {
      activeNotes[i].track = note.track;
      activeNotes[i].pitch = note.pitch;
      activeNotes[i].position = 0;
      activeNotes[i].active = true;
      return;
    }
  }
}

void checkPlayerInput() {
  for (int track = 0; track < 3; track++) {
    if (digitalRead(buttonPins[track]) == LOW) {
      for (int i = 0; i < 15; i++) {
        if (activeNotes[i].active && activeNotes[i].track == track && activeNotes[i].position == 4) {
          handleHit(i);
          return;
        }
      }
    }
  }
}

void handleHit(int noteIndex) {
  score += 10 * (1 + combo / 5);
  combo++;
  tone(buzzerPin, activeNotes[noteIndex].pitch, 100);
  activeNotes[noteIndex].active = false;
  Serial.print("HIT;");
  Serial.print(score);
  Serial.print(";");
  Serial.println(combo);
}

void handleMiss() {
  combo = 0;
  digitalWrite(relayPin, HIGH);
  delay(75);
  digitalWrite(relayPin, LOW);
  Serial.print("MISS;");
  Serial.print(score);
  Serial.print(";");
  Serial.println(combo);
}

void endGame() {
  gameRunning = false;
  Serial.print("END;");
  Serial.println(score);
}

int countActiveNotes() {
  int count = 0;
  for (int i = 0; i < 15; i++) {
    if (activeNotes[i].active) count++;
  }
  return count;
}

// --- FUNÇÃO DE DISPLAY ---
void displayMatrix() {
  for (int col = 0; col < 3; col++) {
    for(int i=0; i<3; i++) { digitalWrite(colPins[i], HIGH); }
    digitalWrite(colPins[col], LOW);
    
    for (int row = 0; row < 5; row++) {
      bool ledOn = false;
      for (int i = 0; i < 15; i++) {
        if (activeNotes[i].active && activeNotes[i].track == col && activeNotes[i].position == row) {
          ledOn = true;
          break;
        }
      }
      digitalWrite(rowPins[row], ledOn);
    }
    delay(2);
  }
}