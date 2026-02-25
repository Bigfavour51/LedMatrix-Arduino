#include <Arduino.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>

// ===== HARDWARE SPI MESSAGE DISPLAY =====
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MSG_DEVICES   4       // number of 8x8 modules
#define MSG_CS        PB1     // CS pin for SPI (must match your wiring)

MD_Parola MsgDisplay(HARDWARE_TYPE, MSG_CS, MSG_DEVICES);

// Message to scroll
char message[] = "ENGR. IJEOMA ENE CHIJIOKE  ";

void setup() {
  Serial.begin(115200);

  // Initialize the display
  MsgDisplay.begin();
  MsgDisplay.setIntensity(5);      // brightness 0-15
  MsgDisplay.displayClear();

  // Start scrolling text
  MsgDisplay.displayScroll(message, PA_LEFT, PA_SCROLL_LEFT, 50);
}

void loop() {
  // Animate scrolling
  if (MsgDisplay.displayAnimate()) {
    // Reset to loop continuously
    MsgDisplay.displayReset();
  }
}
