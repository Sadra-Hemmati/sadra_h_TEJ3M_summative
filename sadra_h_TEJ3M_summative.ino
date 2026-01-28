/**
 * Author: Sadra Hemmati
 * Date: January 28th 2026
 * Description: TEJ3M Summative Project - Karaoke Machine
 */

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include "pitches.h"
// Mozzi is a polyphonic library
#include <Mozzi.h>
#include <MozziGuts.h>
#include <Oscil.h>
#include <tables/sin2048_int8.h>

// Limit to 2 notes at a time so that volume isn't limited too much
Oscil<SIN2048_NUM_CELLS, AUDIO_RATE> melodyOsc(SIN2048_DATA);
Oscil<SIN2048_NUM_CELLS, AUDIO_RATE> harmonyOsc(SIN2048_DATA);

const int PROGMEM melody[2][51]={
    // Jingle Bells
    {NOTE_E4, NOTE_E4, NOTE_E4, NOTE_E4, NOTE_E4, NOTE_E4, NOTE_E4,
NOTE_G4, NOTE_C4, NOTE_D4, NOTE_E4, NOTE_F4, NOTE_F4, NOTE_F4, NOTE_F4, NOTE_F4,
NOTE_E4, NOTE_E4, NOTE_E4, NOTE_E4, NOTE_E4, NOTE_D4, NOTE_D4, NOTE_E4, NOTE_D4, NOTE_G4,
NOTE_E4, NOTE_E4, NOTE_E4, NOTE_E4, NOTE_E4, NOTE_E4, NOTE_E4,NOTE_G4, NOTE_C4, NOTE_D4,
NOTE_E4, NOTE_F4, NOTE_F4, NOTE_F4, NOTE_F4, NOTE_F4, NOTE_E4, NOTE_E4, NOTE_E4, NOTE_E4,
NOTE_G4, NOTE_G4, NOTE_F4, NOTE_D4, NOTE_C4},
    // Mary Had a Little Lamb
    {NOTE_E4, NOTE_D4, NOTE_C4, NOTE_D4, NOTE_E4,
NOTE_E4, NOTE_E4, NOTE_D4, NOTE_D4, NOTE_D4, NOTE_E4, NOTE_G4, NOTE_G4, NOTE_E4, NOTE_D4,
NOTE_C4, NOTE_D4, NOTE_E4, NOTE_E4, NOTE_E4, NOTE_E4, NOTE_D4, NOTE_D4, NOTE_E4, NOTE_D4,
NOTE_C4}};

const int PROGMEM noteDurations[2][51]={
    // Jingle Bells
    {4,4,2,4,4,2,4,4,4,4,1,4,4,4,4,4,4,4,8,8,4,4,4,4,2,2,4,4,2,4,4,2,
4,4,4,4,1,4,4,4,4,4,4,4,8,8,4,4,4,4,1},
    // Mary Had a Little Lamb
    {4,4,4,4,4,4,2,4,4,2,4,4,2,4,4,4,4,4,4,4,4,4,4,4,4,1}};

const String PROGMEM lyrics[2] = {
    "Jingle Bells, Jingle Bells, Jingle all the Way, Oh what fun it is to ride on a one horse open sleigh, Hey! Jingle Bells, Jingle Bells, Jingle all the Way, Oh what fun it is to ride on a one horse open sleigh!",
    "Mary had a little lamb, little lamb, little lamb. Mary had a little lamb, its fleece was white as snow."
};

// Mozzi calls this method at 64Hz 
void updateControl() {
  
}

AudioOutput updateAudio() {
  // Sum the two oscillators and average to prevent clipping (5v DAC)
  int sample = (melodyOsc.next() + harmonyOsc.next()) / 2;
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