#define SONG_VALUES_H

#include <Arduino.h>
#include "pitches.h"

const int PROGMEM melody[2][51] = {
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

const int melodyLength = sizeof(melody[0])/sizeof(melody[0][0]);

const int PROGMEM melodyDurations[2][melodyLength] = {
    // Jingle Bells
    {4,4,2,4,4,2,4,4,4,4,1,4,4,4,4,4,4,4,8,8,4,4,4,4,2,2,4,4,2,4,4,2,
4,4,4,4,1,4,4,4,4,4,4,4,8,8,4,4,4,4,1},
    // Mary Had a Little Lamb
    {4,4,4,4,4,4,2,4,4,2,4,4,2,4,4,4,4,4,4,4,4,4,4,4,4,1}};

const int PROGMEM harmony[2][51] = {
    // Jingle Bells
    {},
    // Mary Had a Little Lamb
    {},
};

const int harmonyLength = sizeof(harmony[0])/sizeof(harmony[0][0]);

const int PROGMEM harmonyDurations[2][harmonyLength] = {
    // Jingle Bells
    {},
    // Mary Had a Little Lamb
    {}};

const char lyrics_0[] PROGMEM = "Jingle Bells, Jingle Bells, Jingle all the Way, Oh what fun it is to ride on a one horse open sleigh, Hey! Jingle Bells, Jingle Bells, Jingle all the Way, Oh what fun it is to ride on a one horse open sleigh!";
const char lyrics_1[] PROGMEM = "Mary had a little lamb, little lamb, little lamb. Mary had a little lamb, its fleece was white as snow.";
const char* const lyrics[] PROGMEM = {lyrics_0, lyrics_1};

// Retrieves lyrics for a song index as a String
String getLyrics(int songIndex) {
    char buffer[220];
    const char* ptr = (const char*)pgm_read_ptr(&lyrics[songIndex]);
    strncpy_P(buffer, ptr, sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';
    return String(buffer);
}
