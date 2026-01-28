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
Oscil<SIN2048_NUM_CELLS, AUDIO_RATE> melodyOsc(SIN2048_DATA);
Oscil<SIN2048_NUM_CELLS, AUDIO_RATE> harmonyOsc(SIN2048_DATA);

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
  // Start Mozzi with 128Hz polling rate for control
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
  
  if(songPlaying) {
    updateLyrics();
    updateSong();
  }
  else {
    // Handle user Input with error checking
    if (Serial.available()){
      String input = Serial.readString();
      // Non-numeric input returns 0
      songIndex = input.toInt() - 1;
      if(songIndex >= 0 && songIndex <= 2) {
        songPlaying = true;
        // Intialize global song variables
        melodyIndex = 0;
        harmonyIndex = 0;
        melodyTimer = millis();
        harmonyTimer = millis();
        lyricsScrollTimer = millis();

        // Calculate total song duration from note durations
        int totalSongMs = 0;
        for (int i = 0; i < melodyLength; i++) {
          int dur = pgm_read_word(&melodyDurations[songIndex][i]);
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
  melodyOsc.setFreq(melodyFreq);
  harmonyOsc.setFreq(harmonyFreq);

  // Light up the appropriate LED
  for (int i = 0; i < 5; i++) {
    digitalWrite(melodyLEDs[i], (melodyFreq == ledNotes[i]));
  }
}

// Method to control song timer logic
void updateSong() {
  songPlaying = false;

  // Check if the note needs to be advanced
  if((melodyIndex < melodyLength) && (millis() - melodyTimer) > (1000 / pgm_read_word(&melodyDurations[songIndex][melodyIndex]))) {
    melodyTimer = millis();
    melodyGapTimer = millis();
    melodyInGap = true;
    melodyIndex++;
  }
  if((harmonyIndex < harmonyLength) && (millis() - harmonyTimer) > (1000 / pgm_read_word(&harmonyDurations[songIndex][harmonyIndex]))) {
    harmonyTimer = millis();
    harmonyGapTimer = millis();
    harmonyInGap = true;
    harmonyIndex++;
  }

  // Set the correct frequency, play a rest if there are no more notes
  // Only continue the song if either melody or frequency have notes left
  if (melodyIndex < melodyLength)
  {
    // Silence during gap, then play note
    if (melodyInGap && (millis() - melodyGapTimer) < NOTE_GAP) {
      melodyFreq = 0;
    } else {
      melodyInGap = false;
      melodyFreq = pgm_read_word(&melody[songIndex][melodyIndex]);
    }
    songPlaying = true;
  }
  else {
    melodyFreq = 0;
  }

  if (harmonyIndex < harmonyLength)
  {
    // Silence during gap, then play note
    if (harmonyInGap && (millis() - harmonyGapTimer) < NOTE_GAP) {
      harmonyFreq = 0;
    } else {
      harmonyInGap = false;
      harmonyFreq = pgm_read_word(&harmony[songIndex][harmonyIndex]);
    }
    songPlaying = true;
  }
  else {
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

// Called internally by audioHook() very frequently
AudioOutput updateAudio() {
  // Sum the two oscillators and average to prevent clipping (5v DAC)
  // Silence oscillators when their frequency is 0 (rest)
  int mel = (melodyFreq > 0) ? melodyOsc.next() : 0;
  int har = (harmonyFreq > 0) ? harmonyOsc.next() : 0;
  int sample = (mel + har) / 2;
  return MonoOutput::from8Bit(sample);
}