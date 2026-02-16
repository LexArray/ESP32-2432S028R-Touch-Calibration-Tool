/*
 * Full Recalibration Tool
 * 
 * This will show you the ACTUAL ranges for both axes
 * Touch ALL FOUR CORNERS and the center
 */

#include <TFT_eSPI.h>
#include <SPI.h>

#define XPT2046_IRQ  36
#define XPT2046_MOSI 32
#define XPT2046_MISO 39
#define XPT2046_CLK  25
#define XPT2046_CS   33

TFT_eSPI tft = TFT_eSPI();
SPIClass touchSPI(VSPI);

int minRawX = 4095, maxRawX = 0;
int minRawY = 4095, maxRawY = 0;
int sampleCount = 0;

void setup() {
  Serial.begin(115200);
  
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  
  pinMode(XPT2046_IRQ, INPUT);
  pinMode(XPT2046_CS, OUTPUT);
  digitalWrite(XPT2046_CS, HIGH);
  touchSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  
  drawInstructions();
  
  Serial.println("\n========================================");
  Serial.println("FULL RECALIBRATION");
  Serial.println("========================================");
  Serial.println("Touch ALL FOUR CORNERS of the screen");
  Serial.println("Hold each corner for 1-2 seconds");
  Serial.println("========================================\n");
}

void loop() {
  if (digitalRead(XPT2046_IRQ) == LOW) {
    int rawX = readRaw(0xD0);
    int rawY = readRaw(0x90);
    
    if (rawX < minRawX) minRawX = rawX;
    if (rawX > maxRawX) maxRawX = rawX;
    if (rawY < minRawY) minRawY = rawY;
    if (rawY > maxRawY) maxRawY = rawY;
    
    sampleCount++;
    
    // Update display every 10 samples
    if (sampleCount % 10 == 0) {
      updateDisplay(rawX, rawY);
    }
    
    // Print to serial
    Serial.print("Raw X: ");
    Serial.print(rawX);
    Serial.print("\tRaw Y: ");
    Serial.print(rawY);
    Serial.print("\t| Range X: ");
    Serial.print(minRawX);
    Serial.print("-");
    Serial.print(maxRawX);
    Serial.print(" (");
    Serial.print(maxRawX - minRawX);
    Serial.print(")");
    Serial.print("\tY: ");
    Serial.print(minRawY);
    Serial.print("-");
    Serial.print(maxRawY);
    Serial.print(" (");
    Serial.print(maxRawY - minRawY);
    Serial.println(")");
    
    delay(50);
  }
  
  delay(10);
}

int16_t readRaw(uint8_t cmd) {
  int16_t data = 0;
  touchSPI.beginTransaction(SPISettings(2500000, MSBFIRST, SPI_MODE0));
  digitalWrite(XPT2046_CS, LOW);
  touchSPI.transfer(cmd);
  data = touchSPI.transfer(0x00) << 8;
  data |= touchSPI.transfer(0x00);
  data >>= 3;
  digitalWrite(XPT2046_CS, HIGH);
  touchSPI.endTransaction();
  return data;
}

void drawInstructions() {
  tft.setTextColor(TFT_YELLOW);
  tft.setTextSize(2);
  tft.setCursor(40, 20);
  tft.println("RECALIBRATION");
  
  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE);
  tft.setCursor(10, 50);
  tft.println("Touch and HOLD each corner:");
  
  // Draw corner indicators
  tft.setTextColor(TFT_RED);
  tft.setCursor(10, 70);
  tft.println("1. TOP-LEFT");
  tft.drawRect(0, 0, 30, 30, TFT_RED);
  
  tft.setCursor(210, 70);
  tft.println("2. TOP-RIGHT");
  tft.drawRect(290, 0, 30, 30, TFT_RED);
  
  tft.setCursor(10, 200);
  tft.println("3. BOTTOM-LEFT");
  tft.drawRect(0, 210, 30, 30, TFT_RED);
  
  tft.setCursor(170, 200);
  tft.println("4. BOTTOM-RIGHT");
  tft.drawRect(290, 210, 30, 30, TFT_RED);
  
  tft.setTextColor(TFT_CYAN);
  tft.setCursor(60, 110);
  tft.println("Watch Serial Monitor");
  tft.setCursor(80, 125);
  tft.println("for values!");
}

void updateDisplay(int rawX, int rawY) {
  // Clear update area
  tft.fillRect(10, 150, 300, 40, TFT_BLACK);
  
  tft.setTextColor(TFT_GREEN);
  tft.setTextSize(1);
  tft.setCursor(10, 150);
  tft.print("Current: X=");
  tft.print(rawX);
  tft.print(" Y=");
  tft.println(rawY);
  
  tft.setCursor(10, 165);
  tft.print("Range: X=");
  tft.print(minRawX);
  tft.print("-");
  tft.print(maxRawX);
  tft.print(" Y=");
  tft.print(minRawY);
  tft.print("-");
  tft.println(maxRawY);
  
  // Show range sizes
  tft.setCursor(10, 180);
  tft.setTextColor(TFT_YELLOW);
  tft.print("Size: X=");
  tft.print(maxRawX - minRawX);
  tft.print(" Y=");
  tft.print(maxRawY - minRawY);
}
