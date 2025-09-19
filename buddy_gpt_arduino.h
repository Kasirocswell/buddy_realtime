#ifndef BUDDY_GPT_ARDUINO_H
#define BUDDY_GPT_ARDUINO_H

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "buddy_types_arduino.h"

// GPT system functions
void buddy_gpt_init(const char* api_key);
void buddy_gpt_set_response_callback(gpt_response_callback_t callback);
void buddy_gpt_process_tasks(void);
void buddy_gpt_start_conversation(void);
bool buddy_gpt_send_text(const char* text);

// Implementation
#ifdef BUDDY_GPT_IMPLEMENTATION

static char g_api_key[200] = {0};
static gpt_response_callback_t g_response_callback = NULL;
static bool g_gpt_initialized = false;
static bool g_conversation_active = false;
static unsigned long g_last_request_time = 0;
static const unsigned long REQUEST_COOLDOWN = 2000; // 2 second cooldown

void buddy_gpt_init(const char* api_key) {
    if (!api_key) return;
    
    strncpy(g_api_key, api_key, sizeof(g_api_key) - 1);
    g_gpt_initialized = true;
    
    Serial.println("GPT system initialized");
}

void buddy_gpt_set_response_callback(gpt_response_callback_t callback) {
    g_response_callback = callback;
}

void buddy_gpt_process_tasks(void) {
    // This function is called periodically from the GPT task
    // Handle any background GPT processing here
    
    // Check for timeout if conversation is active
    if (g_conversation_active) {
        static unsigned long conversation_start = 0;
        if (conversation_start == 0) {
            conversation_start = millis();
        }
        
        // 10 second timeout for conversation
        if (millis() - conversation_start > 10000) {
            Serial.println("Conversation timeout");
            g_conversation_active = false;
            conversation_start = 0;
            
            if (g_response_callback) {
                g_response_callback("Sorry, I didn't hear anything. Try saying 'Hey ESP' again.");
            }
        }
    }
}

void buddy_gpt_start_conversation(void) {
    if (!g_gpt_initialized) {
        Serial.println("GPT not initialized");
        return;
    }
    
    g_conversation_active = true;
    Serial.println("Starting conversation - simulating speech recognition...");
    
    // In a real implementation, you would:
    // 1. Start audio recording
    // 2. Process audio with speech-to-text
    // 3. Send text to GPT
    // 4. Get response
    // 5. Convert response to speech
    
    // For now, we'll simulate with a predefined conversation
    delay(2000); // Simulate listening time
    
    // Simulate different user inputs
    static int conversation_count = 0;
    const char* simulated_inputs[] = {
        "Hello Buddy, how are you?",
        "What's the weather like?",
        "Tell me a joke",
        "I'm feeling sad",
        "How's my energy level?"
    };
    
    const char* input = simulated_inputs[conversation_count % 5];
    conversation_count++;
    
    Serial.printf("Simulated user input: %s\n", input);
    buddy_gpt_send_text(input);
}

bool buddy_gpt_send_text(const char* text) {
    if (!g_gpt_initialized || !text) {
        return false;
    }
    
    // Check cooldown
    if (millis() - g_last_request_time < REQUEST_COOLDOWN) {
        Serial.println("GPT request on cooldown");
        return false;
    }
    
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi not connected");
        return false;
    }
    
    HTTPClient http;
    http.begin("https://api.openai.com/v1/chat/completions");
    http.addHeader("Content-Type", "application/json");
    
    String auth_header = "Bearer ";
    auth_header += g_api_key;
    http.addHeader("Authorization", auth_header);
    
    // Create JSON payload
    DynamicJsonDocument doc(1024);
    doc["model"] = "gpt-3.5-turbo";
    doc["max_tokens"] = 60;
    doc["temperature"] = 0.8;
    
    JsonArray messages = doc.createNestedArray("messages");
    
    JsonObject system_msg = messages.createNestedObject();
    system_msg["role"] = "system";
    system_msg["content"] = "You are Buddy, a friendly AI companion. Keep responses very short and cheerful. Respond in 1-2 sentences max.";
    
    JsonObject user_msg = messages.createNestedObject();
    user_msg["role"] = "user";
    user_msg["content"] = text;
    
    String json_string;
    serializeJson(doc, json_string);
    
    Serial.println("Sending GPT request...");
    int httpResponseCode = http.POST(json_string);
    
    g_last_request_time = millis();
    g_conversation_active = false;
    
    if (httpResponseCode == 200) {
        String response = http.getString();
        
        // Parse response
        DynamicJsonDocument response_doc(2048);
        deserializeJson(response_doc, response);
        
        if (response_doc.containsKey("choices") && response_doc["choices"].size() > 0) {
            const char* gpt_response = response_doc["choices"][0]["message"]["content"];
            
            if (gpt_response && g_response_callback) {
                g_response_callback(gpt_response);
            }
            
            http.end();
            return true;
        } else {
            Serial.println("Invalid GPT response format");
        }
    } else {
        Serial.printf("GPT request failed: %d\n", httpResponseCode);
        
        // Provide fallback responses
        if (g_response_callback) {
            const char* fallback_responses[] = {
                "Hi there! I'm doing well, thanks for asking!",
                "I can't check the weather right now, but I hope it's nice where you are!",
                "Why don't scientists trust atoms? Because they make up everything!",
                "I'm sorry you're feeling sad. Remember, every day is a new chance to feel better!",
                "You're doing great! Keep taking care of yourself!"
            };
            
            static int fallback_index = 0;
            g_response_callback(fallback_responses[fallback_index % 5]);
            fallback_index++;
        }
    }
    
    http.end();
    return false;
}

#endif // BUDDY_GPT_IMPLEMENTATION

#endif // BUDDY_GPT_ARDUINO_H