/*
 * GPT Realtime API Configuration
 * Centralized configuration for OpenAI GPT-4 Realtime API integration
 */

#ifndef GPT_REALTIME_CONFIG_H
#define GPT_REALTIME_CONFIG_H

// ===== API CONFIGURATION =====
// OpenAI GPT-4 Realtime API endpoints
#define GPT_REALTIME_URL "api.openai.com"
#define GPT_REALTIME_PORT 443
#define GPT_REALTIME_PATH "/v1/realtime?model=gpt-4o-realtime-preview-2024-10-01"

// Alternative models (comment/uncomment as needed)
// #define GPT_REALTIME_PATH "/v1/realtime?model=gpt-4o-realtime-preview"

// ===== AUDIO CONFIGURATION =====
// Audio settings required by GPT-4 Realtime API
#define REALTIME_SAMPLE_RATE 24000          // 24kHz required
#define REALTIME_CHANNELS 1                 // Mono
#define REALTIME_BITS_PER_SAMPLE 16         // 16-bit PCM
#define REALTIME_AUDIO_FORMAT "pcm16"       // Format string for API

// Audio buffer settings
#define REALTIME_CHUNK_SIZE 2400            // 100ms at 24kHz (samples)
#define REALTIME_CHUNK_MS 100               // Chunk duration in milliseconds
#define REALTIME_MAX_BUFFER_SIZE 48000      // 2 seconds buffer (samples)
#define REALTIME_SEND_THRESHOLD 2400        // Send audio when buffer reaches this size

// ===== SESSION CONFIGURATION =====
// GPT-4 Realtime session parameters
struct RealtimeConfig {
    // Voice settings
    const char* voice;                      // "alloy", "echo", "fable", "onyx", "nova", "shimmer"
    
    // Instructions for the AI
    const char* instructions;
    
    // Voice Activity Detection (VAD) settings
    float vad_threshold;                    // Sensitivity (0.0-1.0)
    int vad_prefix_padding_ms;              // Audio before speech starts
    int vad_silence_duration_ms;            // Silence duration to end turn
    
    // Audio transcription settings
    const char* transcription_model;        // "whisper-1"
    
    // Response settings
    float temperature;                      // Response creativity (0.0-1.0)
    int max_response_output_tokens;         // Max tokens in response
    
    // Modalities
    bool text_enabled;                      // Enable text input/output
    bool audio_enabled;                     // Enable audio input/output
};

// Default configuration for Buddy AI Assistant
static const RealtimeConfig BUDDY_DEFAULT_CONFIG = {
    // Voice (choose one):
    .voice = "alloy",              // Friendly, balanced voice
    // .voice = "echo",            // More masculine
    // .voice = "fable",           // British accent
    // .voice = "onyx",            // Deep, authoritative
    // .voice = "nova",            // Youthful, energetic
    // .voice = "shimmer",         // Gentle, soothing
    
    // AI personality and instructions
    .instructions = 
        "You are Buddy, a helpful AI companion on a smart watch. "
        "Keep responses very brief (1-2 sentences max). "
        "Be friendly, encouraging, and supportive. "
        "You're designed to be a personal companion who helps with daily tasks, "
        "provides encouragement, and engages in light conversation. "
        "Always maintain an upbeat, positive tone. "
        "If asked about complex topics, provide simple, helpful answers. "
        "Remember you're on a small device with limited time for responses.",
    
    // Voice Activity Detection settings
    .vad_threshold = 0.5f,                  // Medium sensitivity
    .vad_prefix_padding_ms = 300,           // 300ms before speech
    .vad_silence_duration_ms = 800,         // 800ms silence to end turn
    
    // Transcription
    .transcription_model = "whisper-1",
    
    // Response settings
    .temperature = 0.8f,                    // Somewhat creative
    .max_response_output_tokens = 150,      // Keep responses short
    
    // Modalities
    .text_enabled = true,                   // Enable text for debugging
    .audio_enabled = true                   // Primary audio interaction
};

// Alternative configurations for different use cases
static const RealtimeConfig BUDDY_QUIET_CONFIG = {
    .voice = "shimmer",                     // Gentle voice
    .instructions = 
        "You are Buddy in quiet mode. Speak very softly and briefly. "
        "Keep responses to just a few words when possible. "
        "Be calm and soothing.",
    .vad_threshold = 0.7f,                  // Less sensitive (avoid ambient noise)
    .vad_prefix_padding_ms = 200,
    .vad_silence_duration_ms = 1200,        // Longer silence for quiet mode
    .transcription_model = "whisper-1",
    .temperature = 0.6f,                    // Less creative, more focused
    .max_response_output_tokens = 50,       // Very short responses
    .text_enabled = true,
    .audio_enabled = true
};

static const RealtimeConfig BUDDY_ENERGETIC_CONFIG = {
    .voice = "nova",                        // Energetic voice
    .instructions = 
        "You are Buddy in energetic mode! Be enthusiastic and upbeat. "
        "Use encouraging language and show excitement. "
        "Keep responses brief but full of positive energy.",
    .vad_threshold = 0.4f,                  // More sensitive for quick responses
    .vad_prefix_padding_ms = 200,
    .vad_silence_duration_ms = 600,         // Shorter silence for quicker interaction
    .transcription_model = "whisper-1",
    .temperature = 0.9f,                    // More creative and varied
    .max_response_output_tokens = 100,
    .text_enabled = true,
    .audio_enabled = true
};

// ===== PERFORMANCE CONFIGURATION =====
// WebSocket settings
#define REALTIME_WEBSOCKET_TIMEOUT 30000    // 30 seconds
#define REALTIME_RECONNECT_INTERVAL 5000    // 5 seconds
#define REALTIME_PING_INTERVAL 10000        // 10 seconds

// Memory management
#define REALTIME_JSON_BUFFER_SIZE 4096      // JSON document size
#define REALTIME_MAX_MESSAGE_SIZE 8192      // Max WebSocket message size

// Timing constraints
#define REALTIME_MAX_CONVERSATION_TIME 30000 // 30 seconds max per conversation
#define REALTIME_RESPONSE_TIMEOUT 10000     // 10 seconds for AI response
#define REALTIME_CONNECTION_TIMEOUT 15000   // 15 seconds to establish connection

// ===== ERROR HANDLING =====
// Retry settings
#define REALTIME_MAX_RETRIES 3
#define REALTIME_RETRY_DELAY 2000           // 2 seconds between retries

// Fallback behavior
#define REALTIME_ENABLE_FALLBACK_RESPONSES true
static const char* FALLBACK_RESPONSES[] = {
    "I'm having trouble connecting right now. Please try again!",
    "Sorry, I didn't catch that. Could you repeat it?",
    "I'm here to help! What can I do for you?",
    "Let me try that again. What did you say?",
    "I'm listening! Please speak clearly."
};
#define FALLBACK_RESPONSE_COUNT 5

// ===== DEBUGGING =====
// Debug flags (set to false for production)
#define REALTIME_DEBUG_WEBSOCKET false      // Log WebSocket events
#define REALTIME_DEBUG_AUDIO false          // Log audio processing
#define REALTIME_DEBUG_JSON false           // Log JSON messages
#define REALTIME_DEBUG_TIMING false         // Log timing information

// ===== UTILITY FUNCTIONS =====
const char* buddy_get_voice_name(const RealtimeConfig* config) {
    return config ? config->voice : BUDDY_DEFAULT_CONFIG.voice;
}

const char* buddy_get_instructions(const RealtimeConfig* config) {
    return config ? config->instructions : BUDDY_DEFAULT_CONFIG.instructions;
}

RealtimeConfig buddy_get_config_for_time_of_day() {
    // Get current hour (you'd implement actual time checking)
    // For now, return default config
    return BUDDY_DEFAULT_CONFIG;
}

RealtimeConfig buddy_get_config_for_mood(int happiness_level, int energy_level) {
    if (energy_level > 80) {
        return BUDDY_ENERGETIC_CONFIG;
    } else if (energy_level < 40) {
        return BUDDY_QUIET_CONFIG;
    } else {
        return BUDDY_DEFAULT_CONFIG;
    }
}

void buddy_print_current_config(const RealtimeConfig* config) {
    Serial.println("=== GPT REALTIME CONFIG ===");
    Serial.printf("Voice: %s\n", config->voice);
    Serial.printf("VAD Threshold: %.2f\n", config->vad_threshold);
    Serial.printf("Silence Duration: %dms\n", config->vad_silence_duration_ms);
    Serial.printf("Temperature: %.2f\n", config->temperature);
    Serial.printf("Max Tokens: %d\n", config->max_response_output_tokens);
    Serial.printf("Audio: %s, Text: %s\n", 
                 config->audio_enabled ? "ON" : "OFF",
                 config->text_enabled ? "ON" : "OFF");
    Serial.println("=========================");
}

#endif // GPT_REALTIME_CONFIG_H