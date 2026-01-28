/**
 * Author: Sadra Hemmati
 * Date: January 28th 2026
 * Description: TEJ3M Summative Project - Karaoke Machine
 */

#include <Arduino.h>
#include <OPAMP.h>
#include <LiquidCrystal_I2C.h>
// Mozzi is a polyphonic library for DAC output
#include <MozziConfigValues.h>
#define MOZZI_AUDIO_RATE 16384
#define MOZZI_AUDIO_MODE MOZZI_OUTPUT_INTERNAL_DAC
// #define MOZZI_AUDIO_PIN_1 A0
#include <Mozzi.h>
#include <MozziGuts.h>
#include <Oscil.h>
#include <tables/sin2048_int8.h>
// Contains pitchs, note values, durations ect...
#include "SongValues.h"

int melodyFreq = 0;
int harmonyFreq = 0;

// Pins for melody LEDs
const int melodyLEDs[5] = {3, 4, 5, 6, 7};
//the note associated with each LED
const int ledNotes[5] = {NOTE_C4, NOTE_D4, NOTE_E4, NOTE_F4, NOTE_G4};

// Limit to 2 notes at a time so that volume isn't limited too much
Oscil<SIN2048_NUM_CELLS, MOZZI_AUDIO_RATE> melodyOsc(SIN2048_DATA);
Oscil<SIN2048_NUM_CELLS, MOZZI_AUDIO_RATE> harmonyOsc(SIN2048_DATA);

int songIndex;
int melodyIndex;
int harmonyIndex;
unsigned long melodyTimer;
unsigned long harmonyTimer;
unsigned long melodyGapTimer;
unsigned long harmonyGapTimer;
unsigned long lyricsScrollTimer;
int lyricsScrollInterval;
int lyricsLineIndex;
String lyricsLines[15];  // Max ~15 lines for longest lyrics
int totalLyricsLines;
bool melodyInGap = false;
bool harmonyInGap = false;
const int NOTE_GAP = 10;

boolean songPlaying = false;


// Set the LCD address to 0x27 for a 16 chars and 2 line display
LiquidCrystal_I2C lcd(0x27,16,2);  

void setup() {
  OPAMP.begin(OPAMP_SPEED_HIGHSPEED);

  for (int i = 0; i < 5; i++) {
    pinMode(melodyLEDs[i], OUTPUT);
  }

  Serial.begin(9600);
  // Start Mozzi with 64Hz polling rate for control (less CPU load)
  startMozzi(128);
  // 12 bit DAC resolution
  analogWriteResolution(12);

  lcd.init();       // initialize the lcd
  lcd.backlight();  // turn on the backlight
  lcd.clear();      // clear the entire LCD

  Serial.println(
    "Please Choose a song by entering a number:\n1: Jingle Bells\n2: Mary Had a Little Lamb\n3: Ode to Joy"
  );

  // Default LCD display
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.printstr("Choose a song");
  lcd.setCursor(0, 1);
  lcd.printstr("on the monitor");
}

void loop() {
  // Mozzi class uses this method to control DAC on A0
  audioHook();
  
  if(!songPlaying) {
    // Handle user Input with error checking
    if (Serial.available()){
      String input = Serial.readString();
      // Non-numeric input returns 0
      songIndex = input.toInt() - 1;
      if(songIndex >= 0 && songIndex <= 2) {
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
        lyricsLineIndex = 0;
        // Divide song time by number of line transitions
        if (totalLyricsLines > 1) {
          lyricsScrollInterval = totalSongMs / (totalLyricsLines - 1);
        } else {
          lyricsScrollInterval = totalSongMs;
        }
        // Serial.println("Lines: " + (String)totalLyricsLines + ", Interval: " + (String)lyricsScrollInterval + "ms, Total: " + (String)totalSongMs + "ms");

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
      else  {
        Serial.println("Invalid input!");
        Serial.println(
          "Please Choose a song by entering a number:\n1: Jingle Bells\n2: Mary Had a Little Lamb\n3: Ode to Joy"
        );
      }
    }
  }
}

// Mozzi calls this method at 64Hz
void updateControl() {
  static byte lcdCounter = 0;
  static int lastMelodyFreq = -1;
  static int lastHarmonyFreq = -1;

  // Update song state FIRST, then set oscillator frequencies
  if (songPlaying) {
    updateSong();
    // Only update LCD every 8th call (~8Hz) to reduce I2C overhead
    if (++lcdCounter >= 8) {
      lcdCounter = 0;
      updateLyrics();
    }
  }

  // Only update oscillators when frequency actually changes
  if (melodyFreq != lastMelodyFreq) {
    melodyOsc.setFreq(melodyFreq);
    lastMelodyFreq = melodyFreq;
  }
  if (harmonyFreq != lastHarmonyFreq) {
    harmonyOsc.setFreq(harmonyFreq);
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

  // If the song has ended, perform some clean up
  if(!songPlaying) {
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

AudioOutput updateAudio() {
  // Always call .next() to keep oscillators in sync
  int mel = melodyOsc.next();
  int har = harmonyOsc.next();

  // Mute inactive oscillators
  if (melodyFreq == 0) mel = 0;
  if (harmonyFreq == 0) har = 0;

  // Scale to 12-bit zero-centered (fromNBit expects signed values!)
  // Each oscillator outputs -128 to 127
  int sample;
  if (melodyFreq > 0 && harmonyFreq > 0) {
    // Both active: sum is -256 to 254, scale to 12-bit
    sample = (mel + har) << 3;  // -> -2048..2032
  } else {
    // One or none active: -128 to 127, scale to 12-bit
    sample = (mel + har) << 4;  // -> -2048..2032
  }

  return MonoOutput::fromNBit(12, sample);
}