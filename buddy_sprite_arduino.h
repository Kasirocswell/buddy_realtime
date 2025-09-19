#ifndef BUDDY_SPRITE_ARDUINO_H
#define BUDDY_SPRITE_ARDUINO_H

#include "buddy_types_arduino.h"
#include <lvgl.h>

// Sprite system initialization
void buddy_init_sprite_system(void);
void buddy_create_sprite(void);
void buddy_destroy_sprite(void);

// Appearance updates
void buddy_update_appearance(void);
void buddy_update_status_text(const char* text);

// Color scheme functions
lv_color_t buddy_get_head_color(buddy_mood_t mood);
lv_color_t buddy_get_antenna_color(uint8_t energy_level);

// Implementation
#ifdef BUDDY_SPRITE_IMPLEMENTATION

#include "LVGL_Driver.h"

void buddy_init_sprite_system(void) {
    // Initialize any sprite-specific systems
    // This is called once during setup
}

void buddy_create_sprite(void) {
    // Get the current screen
    lv_obj_t *scr = lv_scr_act();
    
    // Create title label
    lv_obj_t *title_label = lv_label_create(scr);
    lv_label_set_text(title_label, "BUDDY AI v2.0");
    lv_obj_set_style_text_color(title_label, lv_color_make(0, 255, 150), LV_PART_MAIN);
    lv_obj_align(title_label, LV_ALIGN_TOP_MID, 0, 15);
    
    // Create main container for buddy
    g_buddy.container = lv_obj_create(scr);
    lv_obj_set_size(g_buddy.container, 200, 200);
    lv_obj_align(g_buddy.container, LV_ALIGN_CENTER, 0, -20);
    lv_obj_set_style_bg_opa(g_buddy.container, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(g_buddy.container, 0, LV_PART_MAIN);
    
    // Create head (main circle)
    g_buddy.head = lv_obj_create(g_buddy.container);
    lv_obj_set_size(g_buddy.head, 160, 160);
    g_buddy.base_head_y = 20;
    lv_obj_set_pos(g_buddy.head, 20, g_buddy.base_head_y);
    lv_obj_set_style_radius(g_buddy.head, 80, LV_PART_MAIN);
    lv_obj_set_style_bg_color(g_buddy.head, lv_color_make(255, 255, 100), LV_PART_MAIN);
    lv_obj_set_style_border_width(g_buddy.head, 3, LV_PART_MAIN);
    lv_obj_set_style_border_color(g_buddy.head, lv_color_make(200, 200, 0), LV_PART_MAIN);
    
    // Create left eye
    g_buddy.left_eye = lv_obj_create(g_buddy.head);
    lv_obj_set_size(g_buddy.left_eye, 15, 15);
    lv_obj_set_pos(g_buddy.left_eye, 40, 50);
    lv_obj_set_style_radius(g_buddy.left_eye, 8, LV_PART_MAIN);
    lv_obj_set_style_bg_color(g_buddy.left_eye, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_border_width(g_buddy.left_eye, 0, LV_PART_MAIN);
    
    // Create right eye
    g_buddy.right_eye = lv_obj_create(g_buddy.head);
    lv_obj_set_size(g_buddy.right_eye, 15, 15);
    lv_obj_set_pos(g_buddy.right_eye, 105, 50);
    lv_obj_set_style_radius(g_buddy.right_eye, 8, LV_PART_MAIN);
    lv_obj_set_style_bg_color(g_buddy.right_eye, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_border_width(g_buddy.right_eye, 0, LV_PART_MAIN);
    
    // Create mouth
    g_buddy.mouth = lv_obj_create(g_buddy.head);
    lv_obj_set_size(g_buddy.mouth, 50, 6);
    lv_obj_set_pos(g_buddy.mouth, 55, 100);
    lv_obj_set_style_radius(g_buddy.mouth, 25, LV_PART_MAIN);
    lv_obj_set_style_bg_color(g_buddy.mouth, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_border_width(g_buddy.mouth, 0, LV_PART_MAIN);
    
    // Create antenna orb
    g_buddy.antenna_orb = lv_obj_create(g_buddy.head);
    lv_obj_set_size(g_buddy.antenna_orb, 8, 8);
    lv_obj_set_pos(g_buddy.antenna_orb, 76, 5);
    lv_obj_set_style_radius(g_buddy.antenna_orb, 4, LV_PART_MAIN);
    lv_obj_set_style_bg_color(g_buddy.antenna_orb, lv_color_make(0, 255, 0), LV_PART_MAIN);
    lv_obj_set_style_border_width(g_buddy.antenna_orb, 0, LV_PART_MAIN);
    
    // Create status label
    g_buddy.status_label = lv_label_create(scr);
    lv_label_set_text(g_buddy.status_label, "Initializing...");
    lv_obj_set_style_text_color(g_buddy.status_label, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_align(g_buddy.status_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(g_buddy.status_label, LV_ALIGN_BOTTOM_MID, 0, -15);
    
    // Initialize buddy state
    g_buddy.emotion = BUDDY_IDLE;
    g_buddy.mood = MOOD_CONTENT;
    g_buddy.is_animating = false;
    g_buddy.last_emotion_change = millis();
}

void buddy_update_appearance(void) {
    if (!g_buddy.container) return;
    
    // Update head color based on mood
    lv_color_t head_color = buddy_get_head_color(g_buddy.mood);
    lv_obj_set_style_bg_color(g_buddy.head, head_color, LV_PART_MAIN);
    
    // Update antenna color based on energy
    lv_color_t antenna_color = buddy_get_antenna_color(g_buddy.energy_level);
    lv_obj_set_style_bg_color(g_buddy.antenna_orb, antenna_color, LV_PART_MAIN);
    
    // Update mouth size based on happiness
    if (g_buddy.happiness_level > 70) {
        lv_obj_set_size(g_buddy.mouth, 60, 8);  // Big smile
        lv_obj_set_pos(g_buddy.mouth, 50, 98);
    } else if (g_buddy.happiness_level > 30) {
        lv_obj_set_size(g_buddy.mouth, 50, 6);  // Normal smile
        lv_obj_set_pos(g_buddy.mouth, 55, 100);
    } else {
        lv_obj_set_size(g_buddy.mouth, 40, 4);  // Small mouth
        lv_obj_set_pos(g_buddy.mouth, 60, 102);
    }
    
    // Update eye state based on emotion
    if (g_buddy.emotion == BUDDY_SLEEPING) {
        lv_obj_set_height(g_buddy.left_eye, 3);
        lv_obj_set_height(g_buddy.right_eye, 3);
    } else {
        lv_obj_set_height(g_buddy.left_eye, 15);
        lv_obj_set_height(g_buddy.right_eye, 15);
    }
}

void buddy_update_status_text(const char* text) {
    if (g_buddy.status_label && text) {
        lv_label_set_text(g_buddy.status_label, text);
    }
}

lv_color_t buddy_get_head_color(buddy_mood_t mood) {
    switch (mood) {
        case MOOD_CONTENT: return lv_color_make(255, 255, 100);    // Yellow
        case MOOD_PLAYFUL: return lv_color_make(255, 200, 100);    // Orange
        case MOOD_TIRED: return lv_color_make(200, 200, 200);      // Gray
        case MOOD_HUNGRY: return lv_color_make(255, 150, 150);     // Pink
        case MOOD_SICK: return lv_color_make(200, 255, 200);       // Green
        case MOOD_ENERGETIC: return lv_color_make(100, 255, 255);  // Cyan
        default: return lv_color_make(255, 255, 100);              // Default yellow
    }
}

lv_color_t buddy_get_antenna_color(uint8_t energy_level) {
    uint8_t brightness = 50 + (energy_level * 205 / 100);
    return lv_color_make(brightness/3, brightness, brightness/3);
}

void buddy_destroy_sprite(void) {
    if (g_buddy.container) {
        lv_obj_del(g_buddy.container);
        memset(&g_buddy, 0, sizeof(buddy_companion_t));
    }
}

#endif // BUDDY_SPRITE_IMPLEMENTATION

#endif // BUDDY_SPRITE_ARDUINO_H