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

// Limit to 2 notes at a time so that volume isn't limited too much
Oscil<SIN2048_NUM_CELLS, AUDIO_RATE> melodyOsc(SIN2048_DATA);
Oscil<SIN2048_NUM_CELLS, AUDIO_RATE> harmonyOsc(SIN2048_DATA);

// Mozzi calls this method at 64Hz 
void updateControl() {
  melodyOsc.setFreq(melodyFreq);
  harmonyOsc.setFreq(harmonyFreq);
}

// Called internally by audioHook()
AudioOutput updateAudio() {
  // Sum the two oscillators and average to prevent clipping (5v DAC)
  // Silence oscillators when their frequency is 0 (rest)
  int mel = (melodyFreq > 0) ? melodyOsc.next() : 0;
  int har = (harmonyFreq > 0) ? harmonyOsc.next() : 0;
  int sample = (mel + har) / 2;
  return MonoOutput::from8Bit(sample);
}

void setup() {
    Serial.begin(9600);
    startMozzi();
}

void loop() {
    // Mozzi class uses this method to control DAC on A0
    audioHook();
}