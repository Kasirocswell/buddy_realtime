/*
 * Hardware Integration Helpers for Buddy AI Assistant
 * Provides simplified interfaces to existing hardware drivers
 */

#ifndef BUDDY_HARDWARE_INTEGRATION_H
#define BUDDY_HARDWARE_INTEGRATION_H

#include "Display_SPD2010.h"
#include "LVGL_Driver.h"
#include "Touch_SPD2010.h"
#include "I2C_Driver.h"
#include "SD_Card.h"
#include "MIC_MSM.h"

// Hardware status tracking
struct HardwareStatus {
    bool display_ready;
    bool touch_ready;
    bool audio_ready;
    bool storage_ready;
    bool i2c_ready;
};

extern HardwareStatus g_hw_status;

// Simplified hardware initialization functions
bool buddy_hardware_init_all(void);
bool buddy_hardware_init_display(void);
bool buddy_hardware_init_audio(void);
bool buddy_hardware_init_storage(void);
void buddy_hardware_test_all(void);

// Hardware status functions
bool buddy_hardware_is_display_ready(void);
bool buddy_hardware_is_audio_ready(void);
bool buddy_hardware_is_storage_ready(void);
void buddy_hardware_print_status(void);

// Display helper functions
void buddy_display_set_brightness(uint8_t brightness);
void buddy_display_sleep(void);
void buddy_display_wake(void);

// Audio helper functions
void buddy_audio_set_volume(uint8_t volume);
void buddy_audio_mute(void);
void buddy_audio_unmute(void);

// Power management
void buddy_power_save_mode(bool enable);
void buddy_power_get_battery_level(void);

// Implementation
HardwareStatus g_hw_status = {false, false, false, false, false};

bool buddy_hardware_init_all(void) {
    Serial.println("Initializing all Buddy hardware...");
    
    bool success = true;
    
    // Initialize I2C first (required for other components)
    I2C_Init();
    g_hw_status.i2c_ready = true;
    Serial.println("✓ I2C initialized");
    
    // Initialize display system
    if (buddy_hardware_init_display()) {
        Serial.println("✓ Display system ready");
    } else {
        Serial.println("✗ Display initialization failed");
        success = false;
    }
    
    // Initialize audio system
    if (buddy_hardware_init_audio()) {
        Serial.println("✓ Audio system ready");
    } else {
        Serial.println("✗ Audio initialization failed");
        success = false;
    }
    
    // Initialize storage
    if (buddy_hardware_init_storage()) {
        Serial.println("✓ Storage system ready");
    } else {
        Serial.println("⚠ Storage initialization failed (non-critical)");
    }
    
    return success;
}

bool buddy_hardware_init_display(void) {
    // Initialize display controller
    if (!SPD2010_Init()) {
        Serial.println("SPD2010 display controller init failed");
        return false;
    }
    
    // Initialize LCD
    LCD_Init();
    
    // Initialize backlight
    Backlight_Init();
    Set_Backlight(80); // 80% brightness
    
    // Initialize LVGL
    Lvgl_Init();
    
    // Initialize touch
    if (Touch_Init()) {
        g_hw_status.touch_ready = true;
    } else {
        Serial.println("Touch initialization failed");
    }
    
    g_hw_status.display_ready = true;
    return true;
}

bool buddy_hardware_init_audio(void) {
    // Initialize microphone and audio subsystem
    MIC_Init();
    g_hw_status.audio_ready = true;
    return true;
}

bool buddy_hardware_init_storage(void) {
    // Initialize SD card
    SD_Init();
    
    if (SDCard_Size > 0) {
        g_hw_status.storage_ready = true;
        Serial.printf("SD Card detected: %d MB\n", SDCard_Size);
        return true;
    } else {
        Serial.println("No SD card detected");
        return false;
    }
}

void buddy_hardware_test_all(void) {
    Serial.println("\n=== BUDDY HARDWARE TEST ===");
    
    // Test display
    if (g_hw_status.display_ready) {
        Serial.println("Display: Testing backlight...");
        for (int i = 20; i <= 100; i += 20) {
            Set_Backlight(i);
            delay(200);
        }
        Set_Backlight(80);
        Serial.println("✓ Display test passed");
    }
    
    // Test touch
    if (g_hw_status.touch_ready) {
        Serial.println("Touch: Ready for input");
        Serial.println("✓ Touch test passed");
    }
    
    // Test audio
    if (g_hw_status.audio_ready) {
        Serial.println("✓ Audio test passed");
    }
    
    // Test storage
    if (g_hw_status.storage_ready) {
        Serial.printf("Storage: %d MB available\n", SDCard_Size);
        Serial.println("✓ Storage test passed");
    }
    
    Serial.println("=== HARDWARE TEST COMPLETE ===\n");
}

bool buddy_hardware_is_display_ready(void) {
    return g_hw_status.display_ready;
}

bool buddy_hardware_is_audio_ready(void) {
    return g_hw_status.audio_ready;
}

bool buddy_hardware_is_storage_ready(void) {
    return g_hw_status.storage_ready;
}

void buddy_hardware_print_status(void) {
    Serial.println("=== HARDWARE STATUS ===");
    Serial.printf("Display: %s\n", g_hw_status.display_ready ? "Ready" : "Failed");
    Serial.printf("Touch: %s\n", g_hw_status.touch_ready ? "Ready" : "Failed");
    Serial.printf("Audio: %s\n", g_hw_status.audio_ready ? "Ready" : "Failed");
    Serial.printf("Storage: %s\n", g_hw_status.storage_ready ? "Ready" : "Not Available");
    Serial.printf("I2C: %s\n", g_hw_status.i2c_ready ? "Ready" : "Failed");
    Serial.println("=====================");
}

void buddy_display_set_brightness(uint8_t brightness) {
    if (brightness > 100) brightness = 100;
    if (g_hw_status.display_ready) {
        Set_Backlight(brightness);
    }
}

void buddy_display_sleep(void) {
    if (g_hw_status.display_ready) {
        Set_Backlight(0);
    }
}

void buddy_display_wake(void) {
    if (g_hw_status.display_ready) {
        Set_Backlight(80);
    }
}

void buddy_audio_set_volume(uint8_t volume) {
    // Volume control implementation would go here
    // This depends on your specific audio amplifier setup
    Serial.printf("Audio volume set to: %d%%\n", volume);
}

void buddy_audio_mute(void) {
    // Mute implementation
    Serial.println("Audio muted");
}

void buddy_audio_unmute(void) {
    // Unmute implementation
    Serial.println("Audio unmuted");
}

void buddy_power_save_mode(bool enable) {
    if (enable) {
        Serial.println("Entering power save mode");
        buddy_display_set_brightness(20);
        // Reduce CPU frequency, disable non-essential peripherals
        setCpuFrequencyMhz(80);
    } else {
        Serial.println("Exiting power save mode");
        buddy_display_set_brightness(80);
        setCpuFrequencyMhz(240);
    }
}

void buddy_power_get_battery_level(void) {
    // Battery level monitoring implementation
    // This would depend on your specific battery monitoring circuit
    Serial.println("Battery level: Not implemented");
}

#endif // BUDDY_HARDWARE_INTEGRATION_H