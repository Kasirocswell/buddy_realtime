#ifndef BUDDY_ANIMATION_ARDUINO_H
#define BUDDY_ANIMATION_ARDUINO_H

#include "buddy_types_arduino.h"

// Animation functions
void buddy_start_animations(buddy_emotion_t emotion);
void buddy_stop_all_animations(void);
void buddy_update_animations(void);

// Animation callbacks
void buddy_head_bob_anim(void *obj, int32_t val);
void buddy_eye_blink_anim(void *obj, int32_t val);
void buddy_antenna_glow_anim(void *obj, int32_t val);

// Implementation
#ifdef BUDDY_ANIMATION_IMPLEMENTATION

static unsigned long g_last_blink = 0;
static unsigned long g_last_head_movement = 0;
static int g_head_direction = 1;
static int g_head_offset = 0;

void buddy_update_animations(void) {
    if (!g_buddy.container) return;
    
    unsigned long now = millis();
    
    // Handle blinking based on emotion
    unsigned long blink_interval = 3000; // Default 3 seconds
    if (g_buddy.emotion == BUDDY_EXCITED) blink_interval = 1000;
    else if (g_buddy.emotion == BUDDY_SLEEPING) blink_interval = 10000;
    
    if (now - g_last_blink > blink_interval) {
        buddy_eye_blink_anim(g_buddy.left_eye, 3);
        buddy_eye_blink_anim(g_buddy.right_eye, 3);
        g_last_blink = now;
        
        // Reset eyes after blink
        static unsigned long blink_start = 0;
        blink_start = now;
        // You would typically use a timer or callback here
    }
    
    // Handle head movement based on emotion
    unsigned long head_interval = 100;
    if (now - g_last_head_movement > head_interval) {
        switch (g_buddy.emotion) {
            case BUDDY_THINKING:
                g_head_offset += g_head_direction;
                if (g_head_offset > 5 || g_head_offset < -5) {
                    g_head_direction *= -1;
                }
                buddy_head_bob_anim(g_buddy.head, g_head_offset);
                break;
                
            case BUDDY_HAPPY:
                g_head_offset += g_head_direction * 2;
                if (g_head_offset > 8 || g_head_offset < -8) {
                    g_head_direction *= -1;
                }
                buddy_head_bob_anim(g_buddy.head, g_head_offset);
                break;
                
            case BUDDY_EXCITED:
                g_head_offset += g_head_direction * 3;
                if (g_head_offset > 10 || g_head_offset < -10) {
                    g_head_direction *= -1;
                }
                buddy_head_bob_anim(g_buddy.head, g_head_offset);
                break;
                
            case BUDDY_IDLE:
            case BUDDY_LISTENING:
                // Gentle movement
                g_head_offset += g_head_direction;
                if (g_head_offset > 3 || g_head_offset < -3) {
                    g_head_direction *= -1;
                }
                if (g_head_offset != 0) { // Only animate if there's movement
                    buddy_head_bob_anim(g_buddy.head, g_head_offset);
                }
                break;
                
            default:
                // Reset head to center for other emotions
                if (g_head_offset != 0) {
                    g_head_offset += (g_head_offset > 0) ? -1 : 1;
                    buddy_head_bob_anim(g_buddy.head, g_head_offset);
                }
                break;
        }
        g_last_head_movement = now;
    }
    
    // Handle antenna glowing based on energy and emotion
    if (g_buddy.antenna_orb) {
        static int glow_value = 100;
        static int glow_direction = 1;
        
        if (g_buddy.emotion == BUDDY_THINKING || g_buddy.emotion == BUDDY_LISTENING) {
            glow_value += glow_direction * 5;
            if (glow_value > 255 || glow_value < 100) {
                glow_direction *= -1;
            }
            buddy_antenna_glow_anim(g_buddy.antenna_orb, glow_value);
        }
    }
}

void buddy_start_animations(buddy_emotion_t emotion) {
    g_buddy.is_animating = true;
    g_buddy.last_emotion_change = millis();
    
    // Reset animation parameters
    g_head_offset = 0;
    g_head_direction = 1;
    
    // Emotion-specific setup
    switch (emotion) {
        case BUDDY_EXCITED:
            // Faster, more energetic movements
            break;
        case BUDDY_SLEEPING:
            // Close eyes
            if (g_buddy.left_eye && g_buddy.right_eye) {
                lv_obj_set_height(g_buddy.left_eye, 2);
                lv_obj_set_height(g_buddy.right_eye, 2);
            }
            break;
        case BUDDY_SPEAKING:
            // Mouth animation could be added here
            break;
        default:
            // Normal animation setup
            break;
    }
}

void buddy_stop_all_animations(void) {
    g_buddy.is_animating = false;
    g_head_offset = 0;
    
    // Reset to base positions
    if (g_buddy.head) {
        lv_obj_set_pos(g_buddy.head, 20, g_buddy.base_head_y);
    }
    
    // Reset eyes to normal
    if (g_buddy.left_eye && g_buddy.right_eye) {
        lv_obj_set_height(g_buddy.left_eye, 15);
        lv_obj_set_height(g_buddy.right_eye, 15);
    }
}

void buddy_head_bob_anim(void *obj, int32_t val) {
    if (!obj) return;
    lv_coord_t new_y = g_buddy.base_head_y + (val * 2);
    lv_obj_set_pos(obj, 20, new_y);
}

void buddy_eye_blink_anim(void *obj, int32_t val) {
    if (!obj) return;
    lv_obj_set_height(obj, val);
    
    // Schedule eye to return to normal after 150ms
    // In a real implementation, you'd use a timer
    static unsigned long blink_time = 0;
    if (val == 3) { // Start of blink
        blink_time = millis();
    }
    
    // This is a simplified approach - in practice you'd use LVGL timers
    if (millis() - blink_time > 150 && val == 3) {
        lv_obj_set_height(obj, 15); // Return to normal
    }
}

void buddy_antenna_glow_anim(void *obj, int32_t val) {
    if (!obj) return;
    
    uint8_t brightness = val;
    if (brightness > 255) brightness = 255;
    if (brightness < 50) brightness = 50;
    
    lv_color_t glow_color = lv_color_make(brightness/3, brightness, brightness/3);
    lv_obj_set_style_bg_color(obj, glow_color, LV_PART_MAIN);
    
    // Set opacity based on brightness
    uint8_t opa = brightness;
    if (opa > 255) opa = 255;
    lv_obj_set_style_opa(obj, opa, LV_PART_MAIN);
}

#endif // BUDDY_ANIMATION_IMPLEMENTATION

#endif // BUDDY_ANIMATION_ARDUINO_H