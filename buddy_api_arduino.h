#ifndef BUDDY_API_ARDUINO_H
#define BUDDY_API_ARDUINO_H

#include "buddy_types_arduino.h"
#include "buddy_animation_arduino.h"

// Emotion and mood control
void buddy_set_emotion(buddy_emotion_t emotion);
void buddy_set_mood(buddy_mood_t mood);

// Stat management
void buddy_set_health(uint8_t health);
void buddy_set_energy(uint8_t energy);
void buddy_set_happiness(uint8_t happiness);
void buddy_set_hunger(uint8_t hunger);

// State getters
buddy_emotion_t buddy_get_emotion(void);
buddy_mood_t buddy_get_mood(void);
uint8_t buddy_get_health(void);
uint8_t buddy_get_energy(void);
uint8_t buddy_get_happiness(void);
uint8_t buddy_get_hunger(void);

// Tamagotchi-style interactions
void buddy_feed(uint8_t food_amount);
void buddy_play(void);
void buddy_rest(void);
void buddy_medicine(void);

// Touch interaction
void buddy_on_touch(int16_t x, int16_t y);

// Implementation
#ifdef BUDDY_API_IMPLEMENTATION

void buddy_set_emotion(buddy_emotion_t emotion) {
    if (emotion >= BUDDY_MAX_EMOTIONS) return;
    
    if (g_buddy.emotion != emotion) {
        Serial.printf("Emotion changed: %d -> %d\n", g_buddy.emotion, emotion);
        g_buddy.emotion = emotion;
        g_buddy.last_emotion_change = millis();
        buddy_start_animations(emotion);
    }
}

void buddy_set_mood(buddy_mood_t mood) {
    if (mood >= MOOD_MAX_MOODS) return;
    
    if (g_buddy.mood != mood) {
        Serial.printf("Mood changed: %d -> %d\n", g_buddy.mood, mood);
        g_buddy.mood = mood;
        buddy_update_appearance();
    }
}

void buddy_set_health(uint8_t health) {
    uint8_t new_health = (health > 100) ? 100 : health;
    if (g_buddy.health_level != new_health) {
        g_buddy.health_level = new_health;
        buddy_update_appearance();
        Serial.printf("Health updated: %d\n", new_health);
    }
}

void buddy_set_energy(uint8_t energy) {
    uint8_t new_energy = (energy > 100) ? 100 : energy;
    if (g_buddy.energy_level != new_energy) {
        g_buddy.energy_level = new_energy;
        buddy_update_appearance();
        Serial.printf("Energy updated: %d\n", new_energy);
    }
}

void buddy_set_happiness(uint8_t happiness) {
    uint8_t new_happiness = (happiness > 100) ? 100 : happiness;
    if (g_buddy.happiness_level != new_happiness) {
        g_buddy.happiness_level = new_happiness;
        buddy_update_appearance();
        Serial.printf("Happiness updated: %d\n", new_happiness);
    }
}

void buddy_set_hunger(uint8_t hunger) {
    uint8_t new_hunger = (hunger > 100) ? 100 : hunger;
    if (g_buddy.hunger_level != new_hunger) {
        g_buddy.hunger_level = new_hunger;
        if (new_hunger > 70) {
            buddy_set_mood(MOOD_HUNGRY);
        }
        Serial.printf("Hunger updated: %d\n", new_hunger);
    }
}

buddy_emotion_t buddy_get_emotion(void) {
    return g_buddy.emotion;
}

buddy_mood_t buddy_get_mood(void) {
    return g_buddy.mood;
}

uint8_t buddy_get_health(void) {
    return g_buddy.health_level;
}

uint8_t buddy_get_energy(void) {
    return g_buddy.energy_level;
}

uint8_t buddy_get_happiness(void) {
    return g_buddy.happiness_level;
}

uint8_t buddy_get_hunger(void) {
    return g_buddy.hunger_level;
}

void buddy_feed(uint8_t food_amount) {
    if (g_buddy.hunger_level > food_amount) {
        g_buddy.hunger_level -= food_amount;
    } else {
        g_buddy.hunger_level = 0;
    }
    
    if (g_buddy.happiness_level < 95) {
        g_buddy.happiness_level += 5;
    }
    
    buddy_set_emotion(BUDDY_HAPPY);
    buddy_update_appearance();
    Serial.printf("Buddy fed! Hunger: %d, Happiness: %d\n", g_buddy.hunger_level, g_buddy.happiness_level);
}

void buddy_play(void) {
    if (g_buddy.happiness_level < 90) {
        g_buddy.happiness_level += 10;
    }
    
    if (g_buddy.energy_level > 15) {
        g_buddy.energy_level -= 15;
    }
    
    buddy_set_mood(MOOD_PLAYFUL);
    buddy_set_emotion(BUDDY_EXCITED);
    Serial.printf("Playing with buddy! Energy: %d, Happiness: %d\n", g_buddy.energy_level, g_buddy.happiness_level);
}

void buddy_rest(void) {
    if (g_buddy.energy_level < 90) {
        g_buddy.energy_level += 10;
    }
    
    if (g_buddy.health_level < 95) {
        g_buddy.health_level += 5;
    }
    
    buddy_set_mood(MOOD_TIRED);
    buddy_set_emotion(BUDDY_SLEEPING);
    Serial.printf("Buddy is resting. Energy: %d, Health: %d\n", g_buddy.energy_level, g_buddy.health_level);
}

void buddy_medicine(void) {
    if (g_buddy.health_level < 80) {
        g_buddy.health_level += 20;
    } else {
        g_buddy.health_level = 100;
    }
    
    buddy_set_emotion(BUDDY_CONFUSED);
    Serial.printf("Buddy took medicine. Health: %d\n", g_buddy.health_level);
}

void buddy_on_touch(int16_t x, int16_t y) {
    Serial.printf("Buddy touched at (%d, %d)\n", x, y);
    
    if (g_buddy.happiness_level < 95) {
        g_buddy.happiness_level += 5;
    }
    
    buddy_set_emotion(BUDDY_LOVE);
    buddy_update_appearance();
}

#endif // BUDDY_API_IMPLEMENTATION

#endif // BUDDY_API_ARDUINO_H