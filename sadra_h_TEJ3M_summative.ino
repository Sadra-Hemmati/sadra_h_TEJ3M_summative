/**
 * Author: Sadra Hemmati
 * Date: January 28th 2026
 * Description: TEJ3M Summative Project - Karaoke Machine
 *
 * This sketch implements a karaoke machine on the Arduino UNO R4 WiFi.
 * Users select from three songs (Jingle Bells, Mary Had a Little Lamb,
 * Ode to Joy) via Serial input. The melody plays through a passive buzzer
 * on pin 11 using tone(), while harmony plays through the DAC (A0) using
 * the analogWave library. A 16x2 I2C LCD displays scrolling lyrics synced
 * to the song. Five LEDs on pins 3-7 light up to indicate which note
 * (C4-G4) is currently playing in the melody.
 */

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include <analogWave.h>
#include <OPAMP.h>
#include "SongValues.h"

// Buzzer on PWM pin 11 for melody (uses tone())
const int BUZZER_PIN = 11;

// analogWave for harmony on DAC (A0)
analogWave wave(DAC);
bool waveInitialized = false;

int melodyFreq = 0;
int harmonyFreq = 0;

// Pins for melody LEDs
const int melodyLEDs[5] = {3, 4, 5, 6, 7};
// The note associated with each LED
const int ledNotes[5] = {NOTE_C4, NOTE_D4, NOTE_E4, NOTE_F4, NOTE_G4};

int songIndex;
int melodyIndex;
int harmonyIndex;
unsigned long melodyTimer;
unsigned long harmonyTimer;
unsigned long melodyGapTimer;
unsigned long harmonyGapTimer;
unsigned long lyricsScrollTimer;
unsigned long updateTimer;
int lyricsScrollInterval;
int lyricsLineIndex;
String lyricsLines[15];  // Max ~15 lines for longest lyrics
int totalLyricsLines;
bool melodyInGap = false;
bool harmonyInGap = false;
const int NOTE_GAP = 10;
const int UPDATE_INTERVAL = 15;  // ~66Hz update rate

boolean songPlaying = false;

// Track last frequencies to avoid redundant updates
int lastMelodyFreq = -1;
int lastHarmonyFreq = -1;

// Set the LCD address to 0x27 for a 16 chars and 2 line display
LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);

  OPAMP.begin(OPAMP_SPEED_HIGHSPEED);

  for (int i = 0; i < 5; i++) {
    pinMode(melodyLEDs[i], OUTPUT);
  }

  Serial.begin(9600);

  // analogWave will be initialized when first note plays
  // Don't call wave.sine(0) - it causes issues

  lcd.init();
  lcd.backlight();
  lcd.clear();

  Serial.println(
    "Please Choose a song by entering a number:\n1: Jingle Bells\n2: Mary Had a Little Lamb\n3: Ode to Joy"
  );

  // Default LCD display
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.printstr("Choose a song");
  lcd.setCursor(0, 1);
  lcd.printstr("on the monitor");

  updateTimer = millis();
}

void loop() {
  // Update at regular intervals
  if (millis() - updateTimer >= UPDATE_INTERVAL) {
    updateTimer = millis();
    updateControl();
  }

  if (!songPlaying) {
    // Handle user Input with error checking
    if (Serial.available()) {
      String input = Serial.readString();
      // Non-numeric input returns 0
      songIndex = input.toInt() - 1;
      if (songIndex >= 0 && songIndex <= 2) {
        songPlaying = true;
        // Initialize global song variables
        melodyIndex = 0;
        harmonyIndex = 0;
        melodyInGap = false;
        harmonyInGap = false;
        melodyTimer = millis();
        harmonyTimer = millis();
        lyricsScrollTimer = millis();

        // Set initial frequencies immediately so first note plays
        melodyFreq = melody[songIndex][0];
        harmonyFreq = harmony[songIndex][0];

        // Calculate total song duration from note durations
        int totalSongMs = 0;
        for (int i = 0; i < melodyLength; i++) {
          int dur = melodyDurations[songIndex][i];
          if (dur > 0) {
            totalSongMs += 1000 / dur + NOTE_GAP;
          }
        }

        // Split lyrics into lines and calculate scroll interval
        splitLyricsIntoLines(getLyrics(songIndex));
        lyricsLineIndex = 1;  // Start at 1 since lines [0,1] are shown initially
        // Divide song time by number of line transitions (need totalLyricsLines-1 scrolls)
        if (totalLyricsLines > 2) {
          lyricsScrollInterval = totalSongMs / (totalLyricsLines - 1);
        } else {
          lyricsScrollInterval = totalSongMs;
        }

        Serial.println("Playing song number " + input);

        // Display first two lines of lyrics
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(lyricsLines[0]);
        lcd.setCursor(0, 1);
        if (totalLyricsLines > 1) {
          lcd.print(lyricsLines[1]);
        }
      }
      else {
        Serial.println("Invalid input!");
        Serial.println(
          "Please Choose a song by entering a number:\n1: Jingle Bells\n2: Mary Had a Little Lamb\n3: Ode to Joy"
        );
      }
    }
  }
}

// Called at ~66Hz to update song state and outputs
void updateControl() {
  static byte lcdCounter = 0;

  // Update song state
  if (songPlaying) {
    updateSong();
    // Only update LCD every 8th call (~8Hz) to reduce I2C overhead
    if (++lcdCounter >= 8) {
      lcdCounter = 0;
      updateLyrics();
    }
  }

  // Update melody on buzzer (only when frequency changes)
  if (melodyFreq != lastMelodyFreq) {
    if (melodyFreq > 0) {
      tone(BUZZER_PIN, melodyFreq);
    } else {
      noTone(BUZZER_PIN);
    }
    lastMelodyFreq = melodyFreq;
  }

  // Update harmony on DAC via analogWave (only when frequency changes)
  if (harmonyFreq != lastHarmonyFreq) {
    if (harmonyFreq > 0) {
      if (!waveInitialized) {
        wave.sine(harmonyFreq);  // First call - initialize with sine wave
        waveInitialized = true;
      } else {
        wave.freq(harmonyFreq);  // Subsequent calls - just change frequency
      }
    } else {
      // Silence by setting very low frequency (wave doesn't have stop method)
      wave.freq(1);  // Inaudible frequency
    }
    lastHarmonyFreq = harmonyFreq;
  }

  // Light up the appropriate LED
  for (int i = 0; i < 5; i++) {
    digitalWrite(melodyLEDs[i], (melodyFreq == ledNotes[i]));
  }
}

// Method to control song timer logic
void updateSong() {
  songPlaying = false;

  // Check if the melody note needs to be advanced
  int melodyDur = melodyDurations[songIndex][melodyIndex];
  if (melodyIndex < melodyLength && melodyDur > 0) {
    if ((millis() - melodyTimer) > (1000 / melodyDur)) {
      melodyTimer = millis();
      melodyGapTimer = millis();
      melodyInGap = true;
      melodyIndex++;
      // Re-read duration at new index
      melodyDur = melodyDurations[songIndex][melodyIndex];
    }
  }

  // Check if the harmony note needs to be advanced
  int harmonyDur = harmonyDurations[songIndex][harmonyIndex];
  if (harmonyIndex < harmonyLength && harmonyDur > 0) {
    if ((millis() - harmonyTimer) > (1000 / harmonyDur)) {
      harmonyTimer = millis();
      harmonyGapTimer = millis();
      harmonyInGap = true;
      harmonyIndex++;
      // Re-read duration at new index
      harmonyDur = harmonyDurations[songIndex][harmonyIndex];
    }
  }

  // Set melody frequency
  if (melodyIndex < melodyLength && melodyDur > 0) {
    if (melodyInGap && (millis() - melodyGapTimer) < NOTE_GAP) {
      melodyFreq = 0;
    } else {
      melodyInGap = false;
      melodyFreq = melody[songIndex][melodyIndex];
    }
    songPlaying = true;
  } else {
    melodyFreq = 0;
  }

  // Set harmony frequency
  if (harmonyIndex < harmonyLength && harmonyDur > 0) {
    if (harmonyInGap && (millis() - harmonyGapTimer) < NOTE_GAP) {
      harmonyFreq = 0;
    } else {
      harmonyInGap = false;
      harmonyFreq = harmony[songIndex][harmonyIndex];
    }
    songPlaying = true;
  } else {
    harmonyFreq = 0;
  }

  // Keep song playing until lyrics finish scrolling
  if (lyricsLineIndex < totalLyricsLines) {
    songPlaying = true;
  }

  // If the song has ended, perform some clean up
  if (!songPlaying) {
    noTone(BUZZER_PIN);
    if (waveInitialized) {
      wave.freq(1);  // Inaudible frequency for silence
    }

    Serial.println("Song Finished");
    Serial.println(
      "Please Choose a song by entering a number:\n1: Jingle Bells\n2: Mary Had a Little Lamb\n3: Ode to Joy"
    );

    for (int i = 0; i < 5; i++) {
      digitalWrite(melodyLEDs[i], false);
    }

    // Default LCD display
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.printstr("Choose a song");
    lcd.setCursor(0, 1);
    lcd.printstr("on the monitor");
  }
}

// Splits lyrics into 16-char word-wrapped lines
void splitLyricsIntoLines(String lyrics) {
  totalLyricsLines = 0;
  int start = 0;

  while (start < lyrics.length() && totalLyricsLines < 15) {
    int end = start + 16;

    if (end >= lyrics.length()) {
      // Last chunk
      lyricsLines[totalLyricsLines++] = lyrics.substring(start);
      break;
    }

    // Find last space within 16 chars for word wrap
    int lastSpace = lyrics.lastIndexOf(' ', end);
    if (lastSpace > start) {
      lyricsLines[totalLyricsLines++] = lyrics.substring(start, lastSpace);
      start = lastSpace + 1;
    } else {
      // No space found, hard cut at 16
      lyricsLines[totalLyricsLines++] = lyrics.substring(start, end);
      start = end;
    }
  }
}

// Method to display lyrics across screen with vertical scrolling
void updateLyrics() {
  if (millis() - lyricsScrollTimer > lyricsScrollInterval) {
    lyricsScrollTimer = millis();

    // Display current two lines
    lcd.clear();
    lcd.setCursor(0, 0);
    if (lyricsLineIndex < totalLyricsLines) {
      lcd.print(lyricsLines[lyricsLineIndex]);
    }
    lcd.setCursor(0, 1);
    if (lyricsLineIndex + 1 < totalLyricsLines) {
      lcd.print(lyricsLines[lyricsLineIndex + 1]);
    }

    // Advance to next line
    lyricsLineIndex++;
  }
}
