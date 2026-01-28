#define SONG_VALUES_H

#include <Arduino.h>
#include "pitches.h"

const int PROGMEM melody[3][51] = {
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
NOTE_C4},
    // Ode to Joy
    {NOTE_E4, NOTE_E4, NOTE_F4, NOTE_G4, NOTE_G4, NOTE_F4, NOTE_E4, NOTE_D4,
NOTE_C4, NOTE_C4, NOTE_D4, NOTE_E4, NOTE_E4, NOTE_D4, NOTE_D4, 0,
NOTE_E4, NOTE_E4, NOTE_F4, NOTE_G4, NOTE_G4, NOTE_F4, NOTE_E4, NOTE_D4,
NOTE_C4, NOTE_C4, NOTE_D4, NOTE_E4, NOTE_D4, NOTE_C4, NOTE_C4}};

const int melodyLength = sizeof(melody[0])/sizeof(melody[0][0]);

const int PROGMEM melodyDurations[3][melodyLength] = {
    // Jingle Bells
    {4,4,2,4,4,2,4,4,4,4,1,4,4,4,4,4,4,4,8,8,4,4,4,4,2,2,4,4,2,4,4,2,
4,4,4,4,1,4,4,4,4,4,4,4,8,8,4,4,4,4,1},
    // Mary Had a Little Lamb
    {4,4,4,4,4,4,2,4,4,2,4,4,2,4,4,4,4,4,4,4,4,4,4,4,4,1},
    // Ode to Joy
    {4,4,4,4,4,4,4,4,4,4,4,4,3,8,2,4,
4,4,4,4,4,4,4,4,4,4,4,4,3,8,2}};

const int PROGMEM harmony[3][51] = {
    // Jingle Bells
    {},
    // Mary Had a Little Lamb
    {},
    // Ode to Joy (bass accompaniment - outlines chord progression C-G-F-C)
    {NOTE_C3, NOTE_G3, NOTE_G2, NOTE_D3, NOTE_F3, NOTE_C3, NOTE_G2, NOTE_C3,
NOTE_C3, NOTE_G3, NOTE_G2, NOTE_D3, NOTE_F3, NOTE_C3, NOTE_G2, NOTE_C3},
};

const int harmonyLength = sizeof(harmony[0])/sizeof(harmony[0][0]);

const int PROGMEM harmonyDurations[3][harmonyLength] = {
    // Jingle Bells
    {},
    // Mary Had a Little Lamb
    {},
    // Ode to Joy (half notes - slower bass line under faster melody)
    {2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2}};

const char lyrics_0[] PROGMEM = "Jingle Bells, Jingle Bells, Jingle all the Way, Oh what fun it is to ride on a one horse open sleigh, Hey! Jingle Bells, Jingle Bells, Jingle all the Way, Oh what fun it is to ride on a one horse open sleigh!";
const char lyrics_1[] PROGMEM = "Mary had a little lamb, little lamb, little lamb. Mary had a little lamb, its fleece was white as snow.";
const char lyrics_2[] PROGMEM = "Joyful, joyful, we adore Thee, God of glory, Lord of love; Hearts unfold like flowers before Thee, Opening to the sun above.";
const char* const lyrics[] PROGMEM = {lyrics_0, lyrics_1, lyrics_2};

// Retrieves lyrics for a song index as a String
String getLyrics(int songIndex) {
    char buffer[220];
    const char* ptr = (const char*)pgm_read_ptr(&lyrics[songIndex]);
    strncpy_P(buffer, ptr, sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';
    return String(buffer);
}
