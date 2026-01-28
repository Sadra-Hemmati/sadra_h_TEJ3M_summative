/**
 * Author: Sadra Hemmati
 * Date: January 28th 2026
 * Description: TEJ3M Summative Project - Karaoke Machine
 */

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
// Mozzi is a polyphonic library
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
int melodyTimer;
int harmonyTimer;

boolean songPlaying = false;


// Set the LCD address to 0x27 for a 16 chars and 2 line display
LiquidCrystal_I2C lcd(0x27,16,2);  

void setup() {

    for (int i = 0; i < 5; i++) {
      pinMode(melodyLEDs[i], OUTPUT);
    }

    Serial.begin(9600);
    startMozzi();

    lcd.init();       // initialize the lcd
    lcd.backlight();  // turn on the backlight
    lcd.clear();      // clear the entire LCD
}

void loop() {
  // Mozzi class uses this method to control DAC on A0
  audioHook();
  
  if(songPlaying) {
    updateSong();
  }
}

// Mozzi calls this method at 64Hz 
void updateControl() {
  melodyOsc.setFreq(melodyFreq);
  harmonyOsc.setFreq(harmonyFreq);

  // Light up the appropriate LED
  for (int i = 0; i < 5; i++) {
    digitalWrite(melodyLEDs[i], melodyFreq == ledNotes[i]);
  }
}

void updateSong() {
  songPlaying = false;

    // Check if the note needs to be advanced
    if(melodyIndex < melodyLength && millis() - melodyTimer > pgm_read_word(melodyDurations[songIndex][melodyIndex])) {
      melodyTimer = millis();
      melodyIndex++;
    }
    if(harmonyIndex < harmonyLength && millis() - harmonyTimer > pgm_read_word(harmonyDurations[songIndex][harmonyIndex])) {
      harmonyTimer = millis();
      harmonyIndex++;
    }

    // Set the correct frequency, play a rest if there are no more notes
    // Only continue the song if either melody or frequency have notes left
    if (melodyIndex < melodyLength)
    {
      melodyFreq = pgm_read_word(melody[songIndex][melodyIndex]);
      songPlaying = true;
    }
    else {
      melodyFreq = 0;
    }

    if (harmonyIndex < harmonyLength)
    {
      harmonyFreq = pgm_read_word(harmony[songIndex][harmonyIndex]);
      songPlaying = true;
    }
    else {
      harmonyFreq = 0;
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