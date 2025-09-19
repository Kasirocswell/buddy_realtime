/*
 * Buddy AI - Complete GPT-4 Realtime Speech-to-Speech
 * Uses separate I2S for mic input and direct I2S for PCM5101 output
 */

#include <WiFi.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>
#include "ESP_I2S.h"

// ===== CONFIGURATION =====
const char* WIFI_SSID = "";
const char* WIFI_PASSWORD = "";
const char* OPENAI_API_KEY = "";

#define SAMPLE_RATE 24000
#define BUTTON_PIN 0
#define AUDIO_CHUNK_SIZE 2400  // 100ms at 24kHz

// Microphone I2S Pins (separate from PCM5101)
#define MIC_I2S_BCK   15
#define MIC_I2S_WS    2  
#define MIC_I2S_DIN   39

// PCM5101 I2S Pins (from your Audio_PCM5101.h)
#define I2S_DOUT      47
#define I2S_BCLK      48  
#define I2S_LRC       38

// ===== GLOBALS =====
I2SClass micI2S;  // Microphone input
I2SClass speakerI2S; // Speaker output
WebSocketsClient webSocket;
bool isConnected = false;
bool isRecording = false;
bool isPlaying = false;
bool audioOutputReady = false;
unsigned long lastButtonPress = 0;

// Static buffers to avoid stack overflow
static int16_t audioBuffer[AUDIO_CHUNK_SIZE];
static int16_t monoBuffer[AUDIO_CHUNK_SIZE / 2];

// ===== BASE64 FUNCTIONS =====
const char b64_chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

String base64_encode(const uint8_t* data, size_t len) {
  String result;
  result.reserve(((len + 2) / 3) * 4);
  
  for (size_t i = 0; i < len; i += 3) {
    uint32_t val = (uint32_t)data[i] << 16;
    if (i + 1 < len) val |= (uint32_t)data[i + 1] << 8;
    if (i + 2 < len) val |= (uint32_t)data[i + 2];

    result += b64_chars[(val >> 18) & 0x3F];
    result += b64_chars[(val >> 12) & 0x3F];
    result += (i + 1 < len) ? b64_chars[(val >> 6) & 0x3F] : '=';
    result += (i + 2 < len) ? b64_chars[val & 0x3F] : '=';
  }
  return result;
}

int base64_decode(uint8_t* output, const char* input, size_t max_output) {
  if (!input || !output || max_output < 4) return 0;
  
  auto decode_char = [](char c) -> int {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    if (c == '=') return -1;
    return -2;
  };

  size_t len = strlen(input);
  if (len % 4 != 0 || len == 0) return 0;
  
  size_t out_pos = 0;
  for (size_t i = 0; i < len && out_pos < max_output - 4; i += 4) {
    int v0 = decode_char(input[i]);
    int v1 = decode_char(input[i + 1]);
    int v2 = decode_char(input[i + 2]);
    int v3 = decode_char(input[i + 3]);
    
    if (v0 < 0 || v1 < 0) break;
    
    uint32_t val = (v0 << 18) | (v1 << 12);
    if (out_pos < max_output) output[out_pos++] = (val >> 16) & 0xFF;
    
    if (v2 >= 0) {
      val |= (v2 << 6);
      if (out_pos < max_output) output[out_pos++] = (val >> 8) & 0xFF;
    }
    if (v3 >= 0) {
      val |= v3;
      if (out_pos < max_output) output[out_pos++] = val & 0xFF;
    }
  }
  
  return (int)out_pos;
}

// ===== AUDIO PLAYBACK =====
void playAudioChunk(const char* base64Audio) {
  if (!base64Audio || !audioOutputReady) {
    Serial.println("Audio playback skipped: not ready or no data");
    return;
  }
  
  size_t b64_len = strlen(base64Audio);
  Serial.printf("Attempting to play audio chunk: %d chars\n", (int)b64_len);
  
  // Size buffer based on incoming data, not fixed AUDIO_CHUNK_SIZE
  size_t needed = (b64_len / 4) * 3 + 8; // Base64 decode size + safety
  static uint8_t* decodedBytes = nullptr;
  static size_t bufferSize = 0;
  
  if (needed > bufferSize) {
    free(decodedBytes);
    decodedBytes = (uint8_t*)malloc(needed);
    bufferSize = needed;
  }
  
  int decodedLen = base64_decode(decodedBytes, base64Audio, needed);
  
  if (decodedLen > 0) {
    // Ensure even number of bytes for PCM16
    if (decodedLen % 2 != 0) {
      decodedLen--;
    }
    
    if (decodedLen > 0) {
      size_t monoSamples = decodedLen / 2;
      
      Serial.printf("Decoded %d bytes (%d samples), converting to stereo...\n", decodedLen, (int)monoSamples);
      
      // Convert mono to stereo for PCM5101
      static int16_t* stereoBuffer = nullptr;
      static size_t stereoBufferSize = 0;
      size_t stereoSamples = monoSamples * 2;
      
      if (stereoSamples > stereoBufferSize) {
        free(stereoBuffer);
        stereoBuffer = (int16_t*)malloc(stereoSamples * sizeof(int16_t));
        stereoBufferSize = stereoSamples;
      }
      
      int16_t* monoData = (int16_t*)decodedBytes;
      for (size_t i = 0; i < monoSamples; i++) {
        int16_t sample = monoData[i];
        stereoBuffer[i * 2] = sample;     // Left
        stereoBuffer[i * 2 + 1] = sample; // Right
      }
      
      // Write all bytes to I2S
      size_t bytesToWrite = stereoSamples * sizeof(int16_t);
      size_t bytesWritten = 0;
      uint8_t* writePtr = (uint8_t*)stereoBuffer;
      
      while (bytesWritten < bytesToWrite) {
        size_t written = speakerI2S.write(writePtr + bytesWritten, bytesToWrite - bytesWritten);
        if (written == 0) break;
        bytesWritten += written;
      }
      
      Serial.printf("Successfully wrote %d/%d bytes to I2S\n", (int)bytesWritten, (int)bytesToWrite);
      
      if (!isPlaying) {
        isPlaying = true;
        Serial.println("Started AI audio playback");
      }
    }
  } else {
    Serial.printf("Audio decode failed: %d bytes\n", decodedLen);
  }
}

// ===== WEBSOCKET EVENT HANDLER =====
void webSocketEvent(WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_DISCONNECTED:
      Serial.println("WebSocket disconnected");
      isConnected = false;
      break;
      
    case WStype_CONNECTED:
      Serial.println("WebSocket connected");
      isConnected = false; // Wait for session ready
      
      // Wait a moment for stability
      delay(100);
      
      // Initialize simple I2S output for PCM5101 (without Audio library)
      Serial.println("Initializing I2S audio output...");
      speakerI2S.setPins(I2S_BCLK, I2S_LRC, I2S_DOUT, -1); // PCM5101 pins
      
      // Try simpler I2S configuration
      if (speakerI2S.begin(I2S_MODE_STD, SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
        audioOutputReady = true;
        Serial.println("I2S audio output initialized (stereo mode)");
        
        // Test write a few zero bytes to ensure I2S is working
        uint8_t testData[4] = {0, 0, 0, 0};
        size_t testWrite = speakerI2S.write(testData, 4);
        Serial.printf("I2S test write: %d bytes\n", (int)testWrite);
        
      } else {
        Serial.println("I2S audio output failed");
      }
      
      // Configure session for speech-to-speech using DynamicJsonDocument
      {
        DynamicJsonDocument sessionDoc(1024);
        sessionDoc["type"] = "session.update";
        
        JsonObject session = sessionDoc.createNestedObject("session");
        JsonArray modalities = session.createNestedArray("modalities");
        modalities.add("audio");
        modalities.add("text");
        
        session["voice"] = "alloy";
        session["instructions"] = "You are Buddy, a helpful AI companion. Keep responses brief and friendly.";
        session["input_audio_format"] = "pcm16";
        session["output_audio_format"] = "pcm16";
        
        JsonObject turnDetection = session.createNestedObject("turn_detection");
        turnDetection["type"] = "server_vad";
        turnDetection["threshold"] = 0.5;
        turnDetection["prefix_padding_ms"] = 300;
        turnDetection["silence_duration_ms"] = 800;
        
        String sessionMsg;
        serializeJson(sessionDoc, sessionMsg);
        webSocket.sendTXT(sessionMsg);
        Serial.println("Session config sent");
      }
      break;
      
    case WStype_TEXT:
      {
        // Handle potential large audio messages that could crash WebSocket
        if (length > 3000) {
          Serial.printf("Large message received (%d bytes) - processing carefully\n", length);
        }
        
        // Increase buffer size for large audio payloads
        DynamicJsonDocument doc(4096); // Even larger buffer for audio messages
        DeserializationError error = deserializeJson(doc, payload, length);
        
        if (error) {
          Serial.printf("JSON parse error: %s (payload size: %d)\n", error.c_str(), length);
          return; // Don't break the connection, just skip this message
        }
        
        const char* eventType = doc["type"];
        if (!eventType) {
          Serial.println("No event type in message");
          return;
        }
        
        Serial.printf("Event: %s\n", eventType);
        
        if (strcmp(eventType, "session.updated") == 0) {
          Serial.println("Session ready - press BOOT button to talk");
          isConnected = true;
          
        } else if (strcmp(eventType, "input_audio_buffer.speech_started") == 0) {
          Serial.println("AI detected speech start");
          
        } else if (strcmp(eventType, "input_audio_buffer.speech_stopped") == 0) {
          Serial.println("AI detected speech end - processing...");
          
        } else if (strcmp(eventType, "response.audio_transcript.delta") == 0) {
          const char* transcript = doc["delta"];
          if (transcript) Serial.printf("AI transcript: %s", transcript);
          
        } else if (strcmp(eventType, "response.text.delta") == 0) {
          const char* textDelta = doc["delta"];
          if (textDelta) {
            Serial.printf("AI: %s", textDelta);
          }
          
        } else if (strcmp(eventType, "response.text.done") == 0) {
          Serial.println("\nAI text response complete");
          
        } else if (strcmp(eventType, "response.output_text.delta") == 0) {
          const char* textDelta = doc["delta"];
          if (textDelta) {
            Serial.printf("AI: %s", textDelta);
          }
          
        } else if (strcmp(eventType, "response.output_text.done") == 0) {
          Serial.println("\nAI text response complete");
          
        // *** ONLY CHANGE: Fixed event name ***
        } else if (strcmp(eventType, "response.audio.delta") == 0) {
          Serial.println("Attempting to process audio delta...");
          const char* audioData = doc["delta"];
          if (audioData && audioOutputReady) {
            Serial.printf("Audio delta size: %d chars\n", (int)strlen(audioData));
            
            // Try to process audio with error protection
            playAudioChunk(audioData);
          } else {
            Serial.println("Skipping audio - not ready or no data");
          }
          
        } else if (strcmp(eventType, "response.audio.done") == 0) {
          Serial.println("AI audio response complete");
          isPlaying = false;
          
        } else if (strcmp(eventType, "response.done") == 0) {
          Serial.println("AI response complete");
          isPlaying = false;
          
        } else if (strcmp(eventType, "error") == 0) {
          const char* error = doc["error"]["message"];
          Serial.printf("Error: %s\n", error ? error : "unknown");
        }
      }
      break;
      
    case WStype_ERROR:
      Serial.println("WebSocket error");
      break;
      
    default:
      break;
  }
}

// ===== AUDIO FUNCTIONS =====
void startRecording() {
  if (!isConnected || isRecording) return;
  isRecording = true;
  Serial.println("Recording - speak now!");
}

void stopRecording() {
  if (!isRecording) return;
  isRecording = false;
  
  // Tell server we're done sending audio
  webSocket.sendTXT("{\"type\":\"input_audio_buffer.commit\"}");
  
  // Request AUDIO response (the whole point of GPT Realtime!)
  webSocket.sendTXT("{\"type\":\"response.create\",\"response\":{\"modalities\":[\"audio\",\"text\"]}}");
  
  Serial.println("Stopped recording - committed audio buffer and requested AUDIO response");
}

void processAudio() {
  if (!isRecording) return;
  
  size_t bytesRead = micI2S.readBytes((char*)audioBuffer, sizeof(audioBuffer));
  
  if (bytesRead > 0) {
    size_t samplesRead = bytesRead / 2;
    
    // Extract only non-zero samples to fix the channel issue
    size_t monoCount = 0;
    for (size_t i = 0; i < samplesRead && monoCount < (AUDIO_CHUNK_SIZE / 2); i++) {
      if (audioBuffer[i] != 0) {
        monoBuffer[monoCount++] = audioBuffer[i];
      }
    }
    
    if (monoCount > 600) { // At least 25ms of audio at 24kHz
      // Calculate volume
      int32_t avgVol = 0;
      for (size_t i = 0; i < monoCount; i++) {
        avgVol += abs(monoBuffer[i]);
      }
      avgVol /= monoCount;
      
      if (avgVol > 50) {
        String encoded = base64_encode((uint8_t*)monoBuffer, monoCount * 2);
        
        DynamicJsonDocument doc(300);
        doc["type"] = "input_audio_buffer.append";
        doc["audio"] = encoded;
        
        String msg;
        serializeJson(doc, msg);
        
        webSocket.sendTXT(msg);
        Serial.printf("%d samples, vol: %d\n", (int)monoCount, (int)avgVol);
      }
    }
  }
}

// ===== SETUP =====
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("=== Buddy AI - GPT-4 Realtime ===");
  
  // Initialize microphone I2S (input only)
  micI2S.setPins(MIC_I2S_BCK, MIC_I2S_WS, -1, MIC_I2S_DIN);
  if (!micI2S.begin(I2S_MODE_STD, SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) {
    Serial.println("Microphone I2S failed");
    return;
  }
  Serial.println("Microphone I2S initialized");
  
  // Connect WiFi FIRST
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\nWiFi: %s\n", WiFi.localIP().toString().c_str());
  
  // Configure WebSocket BEFORE audio output system
  webSocket.beginSSL("api.openai.com", 443, "/v1/realtime?model=gpt-4o-realtime-preview-2024-12-17");
  webSocket.onEvent(webSocketEvent);
  
  String headers = "Authorization: Bearer " + String(OPENAI_API_KEY) + "\r\nOpenAI-Beta: realtime=v1";
  webSocket.setExtraHeaders(headers.c_str());
  
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  
  Serial.println("System ready! WebSocket will connect shortly...");
  
  // Note: PCM5101 initialization will happen after WebSocket connects
}

// ===== MAIN LOOP =====
void loop() {
  webSocket.loop();
  
  // Handle button (only when not playing AI response)
  bool buttonPressed = (digitalRead(BUTTON_PIN) == LOW);
  
  if (!isPlaying) {  // Only handle button when not playing audio
    if (buttonPressed && !isRecording && millis() - lastButtonPress > 300) {
      startRecording();
      lastButtonPress = millis();
    } else if (!buttonPressed && isRecording) {
      stopRecording();
    }
    
    // Process audio input only when recording
    if (isRecording) {
      processAudio();
    }
  }
  
  delay(10);
}