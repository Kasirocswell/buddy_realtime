/*
 * OpenAI TTS (Text-to-Speech) Integration for Buddy AI
 * Replaces GPT-4 Realtime audio output with reliable TTS API calls
 */

#ifndef BUDDY_TTS_H
#define BUDDY_TTS_H

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "Audio_PCM5101.h"

// TTS Configuration
struct TTSConfig {
    const char* voice;          // "alloy", "echo", "fable", "onyx", "nova", "shimmer"
    const char* model;          // "tts-1" or "tts-1-hd"
    float speed;                // 0.25 to 4.0
    const char* format;         // "mp3", "opus", "aac", "flac", "wav", "pcm"
};

// Default TTS configuration
static const TTSConfig BUDDY_TTS_CONFIG = {
    .voice = "alloy",           // Friendly voice
    .model = "tts-1",           // Standard quality (faster)
    .speed = 1.0f,              // Normal speed
    .format = "mp3"             // MP3 for compatibility with Audio library
};

class BuddyTTS {
private:
    String api_key;
    TTSConfig config;
    bool initialized;
    HTTPClient http;
    
    // Audio buffer management
    static const size_t AUDIO_BUFFER_SIZE = 4096;
    uint8_t audio_buffer[AUDIO_BUFFER_SIZE];
    
    // File management for streaming
    String temp_filename;
    int temp_file_counter;
    
public:
    BuddyTTS() : initialized(false), temp_file_counter(0) {}
    
    // Initialize TTS system
    bool init(const char* openai_api_key, const TTSConfig& tts_config = BUDDY_TTS_CONFIG) {
        if (!openai_api_key) return false;
        
        api_key = String(openai_api_key);
        config = tts_config;
        initialized = true;
        
        Serial.println("✅ TTS system initialized");
        return true;
    }
    
    // Generate and play speech from text
    bool speak(const char* text) {
        if (!initialized || !text || strlen(text) == 0) {
            Serial.println("❌ TTS not ready or no text provided");
            return false;
        }
        
        if (WiFi.status() != WL_CONNECTED) {
            Serial.println("❌ WiFi not connected for TTS");
            return false;
        }
        
        Serial.printf("🔊 TTS: Speaking \"%s\"\n", text);
        
        // Generate unique temp filename
        temp_filename = "/tts_temp_" + String(temp_file_counter++) + ".mp3";
        if (temp_file_counter > 999) temp_file_counter = 0;
        
        // Make TTS API request and stream to file
        if (generateSpeechToFile(text, temp_filename.c_str())) {
            // Play the generated audio file
            return playAudioFile(temp_filename.c_str());
        }
        
        return false;
    }
    
    // Generate speech and save to SD card file
    bool generateSpeechToFile(const char* text, const char* filename) {
        http.begin("https://api.openai.com/v1/audio/speech");
        http.addHeader("Content-Type", "application/json");
        http.addHeader("Authorization", "Bearer " + api_key);
        
        // Create JSON request
        DynamicJsonDocument doc(1024);
        doc["model"] = config.model;
        doc["input"] = text;
        doc["voice"] = config.voice;
        doc["speed"] = config.speed;
        doc["response_format"] = config.format;
        
        String json_string;
        serializeJson(doc, json_string);
        
        Serial.println("📡 Sending TTS request to OpenAI...");
        int httpResponseCode = http.POST(json_string);
        
        if (httpResponseCode == 200) {
            // Get the audio stream
            WiFiClient* stream = http.getStreamPtr();
            
            if (!stream) {
                Serial.println("❌ Failed to get audio stream");
                http.end();
                return false;
            }
            
            // Open file on SD card for writing
            File audioFile = SD_MMC.open(filename, FILE_WRITE);
            if (!audioFile) {
                Serial.printf("❌ Failed to create audio file: %s\n", filename);
                http.end();
                return false;
            }
            
            // Stream audio data directly to SD card
            size_t totalBytes = 0;
            size_t bufferSize = 512;
            uint8_t buffer[bufferSize];
            
            Serial.println("💾 Streaming TTS audio to SD card...");
            
            while (http.connected() && stream->available()) {
                size_t bytesRead = stream->readBytes(buffer, bufferSize);
                if (bytesRead > 0) {
                    audioFile.write(buffer, bytesRead);
                    totalBytes += bytesRead;
                    
                    // Show progress every 2KB
                    if (totalBytes % 2048 == 0) {
                        Serial.printf("📥 Streamed %d bytes...\n", totalBytes);
                    }
                }
                
                // Prevent watchdog timeout
                yield();
            }
            
            audioFile.close();
            http.end();
            
            Serial.printf("✅ TTS audio saved: %s (%d bytes)\n", filename, totalBytes);
            return totalBytes > 0;
            
        } else {
            Serial.printf("❌ TTS API request failed: %d\n", httpResponseCode);
            if (httpResponseCode > 0) {
                String error_response = http.getString();
                Serial.printf("Error response: %s\n", error_response.c_str());
            }
            http.end();
            return false;
        }
    }
    
    // Play audio file using existing Audio library
    bool playAudioFile(const char* filename) {
        if (!SD_MMC.exists(filename)) {
            Serial.printf("❌ Audio file not found: %s\n", filename);
            return false;
        }
        
        Serial.printf("🎵 Playing TTS audio: %s\n", filename);
        
        // Stop any currently playing audio
        if (audio.isRunning()) {
            audio.pauseResume();
        }
        
        // Play the TTS file
        bool success = audio.connecttoFS(SD_MMC, filename);
        if (success) {
            Serial.println("✅ TTS audio playback started");
            
            // Clean up temp file after a delay (non-blocking)
            // Note: In a real implementation, you'd want to clean up after playback completes
            
            return true;
        } else {
            Serial.printf("❌ Failed to play TTS audio: %s\n", filename);
            return false;
        }
    }
    
    // Check if TTS is currently speaking
    bool isSpeaking() {
        return audio.isRunning();
    }
    
    // Stop current speech
    void stop() {
        if (audio.isRunning()) {
            audio.pauseResume();
            Serial.println("🔇 TTS stopped");
        }
    }
    
    // Clean up temporary files
    void cleanup() {
        // Clean up old temp files
        for (int i = 0; i < 10; i++) {
            String old_file = "/tts_temp_" + String(i) + ".mp3";
            if (SD_MMC.exists(old_file.c_str())) {
                SD_MMC.remove(old_file.c_str());
                Serial.printf("🗑️ Cleaned up: %s\n", old_file.c_str());
            }
        }
    }
    
    // Update voice settings
    void setVoice(const char* voice_name) {
        if (voice_name) {
            config.voice = voice_name;
            Serial.printf("🎙️ TTS voice changed to: %s\n", voice_name);
        }
    }
    
    // Update speech speed
    void setSpeed(float speed) {
        if (speed >= 0.25f && speed <= 4.0f) {
            config.speed = speed;
            Serial.printf("⚡ TTS speed changed to: %.2f\n", speed);
        }
    }
    
    // Get available voices
    void printAvailableVoices() {
        Serial.println("🎙️ Available TTS voices:");
        Serial.println("  - alloy: Neutral, balanced");
        Serial.println("  - echo: Masculine, confident");
        Serial.println("  - fable: British accent, storytelling");
        Serial.println("  - onyx: Deep, authoritative");
        Serial.println("  - nova: Youthful, energetic");  
        Serial.println("  - shimmer: Gentle, soothing");
    }
};

// Global TTS instance
BuddyTTS tts;

// Convenience functions for easy integration
bool buddy_tts_init(const char* api_key) {
    return tts.init(api_key);
}

bool buddy_tts_speak(const char* text) {
    return tts.speak(text);
}

void buddy_tts_stop() {
    tts.stop();
}

bool buddy_tts_is_speaking() {
    return tts.isSpeaking();
}

void buddy_tts_set_voice(const char* voice) {
    tts.setVoice(voice);
}

void buddy_tts_cleanup() {
    tts.cleanup();
}

#endif // BUDDY_TTS_H

// Usage Example in your main sketch:
/*
#include "buddy_tts.h"

void setup() {
    // ... your existing setup code ...
    
    // Initialize TTS after WiFi and SD card are ready
    if (!buddy_tts_init(OPENAI_API_KEY)) {
        Serial.println("Failed to initialize TTS");
    }
}

void loop() {
    // ... your existing loop code ...
    
    // Instead of using GPT realtime audio, use TTS for responses
    if (got_text_response_from_gpt) {
        buddy_tts_speak(gpt_response_text);
    }
    
    // Check if TTS is still playing
    if (buddy_tts_is_speaking()) {
        // Don't start new conversations while speaking
        return;
    }
}
*/