#ifndef BUDDY_TYPES_ARDUINO_H
#define BUDDY_TYPES_ARDUINO_H

#include <stdint.h>
#include <stdbool.h>
#include <lvgl.h>

// AI emotion states (converted from ESP-IDF)
typedef enum {
    BUDDY_IDLE = 0,
    BUDDY_HAPPY,
    BUDDY_SAD,
    BUDDY_EXCITED,
    BUDDY_THINKING,
    BUDDY_SPEAKING,
    BUDDY_LISTENING,
    BUDDY_SLEEPING,
    BUDDY_CONFUSED,
    BUDDY_LOVE,
    BUDDY_MAX_EMOTIONS
} buddy_emotion_t;

typedef enum {
    MOOD_CONTENT = 0,
    MOOD_PLAYFUL,
    MOOD_TIRED,
    MOOD_HUNGRY,
    MOOD_SICK,
    MOOD_ENERGETIC,
    MOOD_MAX_MOODS
} buddy_mood_t;

// Buddy companion structure (Arduino version)
typedef struct {
    // LVGL UI elements
    lv_obj_t *container;
    lv_obj_t *head;
    lv_obj_t *left_eye;
    lv_obj_t *right_eye;
    lv_obj_t *mouth;
    lv_obj_t *antenna_orb;
    lv_obj_t *status_label;
    
    // Animation objects
    lv_anim_t head_anim;
    lv_anim_t eye_anim;
    lv_anim_t mouth_anim;
    lv_anim_t effect_anim;
    
    // State
    buddy_emotion_t emotion;
    buddy_mood_t mood;
    uint8_t happiness_level;
    uint8_t energy_level;
    uint8_t health_level;
    uint8_t hunger_level;
    
    // Animation parameters
    int32_t base_head_y;
    bool is_animating;
    unsigned long last_emotion_change;
} buddy_companion_t;

// Global buddy instance
extern buddy_companion_t g_buddy;

// GPT callback types (simplified for Arduino)
typedef void (*gpt_response_callback_t)(const char *text);

#endif // BUDDY_TYPES_ARDUINO_H