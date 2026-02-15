/*
 * ESP32-2432S028R Touch Calibration Tool
 * 
 * This will help you get precise calibration values
 * by touching crosshairs at screen corners
 * 
 * Instructions:
 * 1. Upload this sketch
 * 2. Touch the crosshairs when prompted
 * 3. Copy the calibration values from Serial Monitor
 * 4. Use those values in your projects
 */

#include <TFT_eSPI.h>
#include <SPI.h>

// Touch pins
#define XPT2046_IRQ 36
#define XPT2046_MOSI 32
#define XPT2046_MISO 39
#define XPT2046_CLK 25
#define XPT2046_CS 33

#define XPT2046_CMD_X 0xD0
#define XPT2046_CMD_Y 0x90

TFT_eSPI tft = TFT_eSPI();
SPIClass touchSPI(VSPI);

// Calibration points (in screen coordinates)
const int CAL_MARGIN = 20;
struct CalPoint {
  int screenX, screenY;
  int rawX, rawY;
  const char* name;
};

CalPoint calPoints[] = {
  {CAL_MARGIN, CAL_MARGIN, 0, 0, "TOP LEFT"},
  {320 - CAL_MARGIN, CAL_MARGIN, 0, 0, "TOP RIGHT"},
  {320 - CAL_MARGIN, 240 - CAL_MARGIN, 0, 0, "BOTTOM RIGHT"},
  {CAL_MARGIN, 240 - CAL_MARGIN, 0, 0, "BOTTOM LEFT"},
  {160, 120, 0, 0, "CENTER"}
};
const int numCalPoints = 5;
int currentPoint = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n========================================");
  Serial.println("ESP32-2432S028R Calibration Tool");
  Serial.println("========================================\n");
  
  // Initialize display
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  
  // Initialize touch
  pinMode(XPT2046_IRQ, INPUT);
  pinMode(XPT2046_CS, OUTPUT);
  digitalWrite(XPT2046_CS, HIGH);
  touchSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  
  // Show instructions
  showInstructions();
  delay(3000);
  
  // Start calibration
  drawCalibrationPoint(currentPoint);
}

void loop() {
  if (digitalRead(XPT2046_IRQ) == LOW) {
    // Take multiple readings for accuracy
    int32_t sumX = 0, sumY = 0;
    const int samples = 10;
    
    for (int i = 0; i < samples; i++) {
      sumX += readTouchRaw(XPT2046_CMD_X);
      sumY += readTouchRaw(XPT2046_CMD_Y);
      delay(5);
    }
    
    int rawX = sumX / samples;
    int rawY = sumY / samples;
    
    // Store calibration point
    calPoints[currentPoint].rawX = rawX;
    calPoints[currentPoint].rawY = rawY;
    
    Serial.print("Point ");
    Serial.print(currentPoint + 1);
    Serial.print(" (");
    Serial.print(calPoints[currentPoint].name);
    Serial.print("): Raw X=");
    Serial.print(rawX);
    Serial.print(" Y=");
    Serial.println(rawY);
    
    // Visual feedback
    tft.fillCircle(calPoints[currentPoint].screenX, 
                   calPoints[currentPoint].screenY, 
                   15, TFT_GREEN);
    delay(500);
    
    // Move to next point
    currentPoint++;
    
    if (currentPoint < numCalPoints) {
      drawCalibrationPoint(currentPoint);
    } else {
      showResults();
    }
    
    delay(500);  // Debounce
  }
}

int16_t readTouchRaw(uint8_t command) {
  int16_t data = 0;
  
  touchSPI.beginTransaction(SPISettings(2500000, MSBFIRST, SPI_MODE0));
  digitalWrite(XPT2046_CS, LOW);
  
  touchSPI.transfer(command);
  data = touchSPI.transfer(0x00) << 8;
  data |= touchSPI.transfer(0x00);
  data >>= 3;
  
  digitalWrite(XPT2046_CS, HIGH);
  touchSPI.endTransaction();
  
  return data;
}

void showInstructions() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(2);
  
  tft.setCursor(40, 40);
  tft.println("Touch Calibration");
  
  tft.setTextSize(1);
  tft.setCursor(20, 80);
  tft.println("Touch the center of each");
  tft.setCursor(20, 95);
  tft.println("crosshair as accurately");
  tft.setCursor(20, 110);
  tft.println("as possible");
  
  tft.setCursor(20, 140);
  tft.println("Hold steady until the");
  tft.setCursor(20, 155);
  tft.println("crosshair turns GREEN");
  
  tft.setTextSize(2);
  tft.setCursor(60, 190);
  tft.println("Starting...");
}

void drawCalibrationPoint(int index) {
  tft.fillScreen(TFT_BLACK);
  
  int x = calPoints[index].screenX;
  int y = calPoints[index].screenY;
  
  // Draw crosshair
  tft.drawLine(x - 20, y, x + 20, y, TFT_WHITE);
  tft.drawLine(x, y - 20, x, y + 20, TFT_WHITE);
  tft.drawCircle(x, y, 10, TFT_RED);
  tft.drawCircle(x, y, 5, TFT_RED);
  tft.fillCircle(x, y, 2, TFT_RED);
  
  // Draw instruction
  tft.setTextSize(2);
  tft.setTextColor(TFT_YELLOW);
  tft.setCursor(20, 200);
  tft.print("Touch: ");
  tft.print(calPoints[index].name);
  
  // Draw progress
  tft.setTextSize(1);
  tft.setCursor(20, 220);
  tft.print("Point ");
  tft.print(index + 1);
  tft.print(" of ");
  tft.print(numCalPoints);
  
  Serial.print("\nTouch ");
  Serial.print(calPoints[index].name);
  Serial.println(" crosshair...");
}

void showResults() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(TFT_GREEN);
  tft.setCursor(40, 20);
  tft.println("Calibration");
  tft.setCursor(70, 45);
  tft.println("Complete!");
  
  // Find min/max values
  int minX = 4095, maxX = 0;
  int minY = 4095, maxY = 0;
  
  for (int i = 0; i < numCalPoints; i++) {
    if (calPoints[i].rawX < minX) minX = calPoints[i].rawX;
    if (calPoints[i].rawX > maxX) maxX = calPoints[i].rawX;
    if (calPoints[i].rawY < minY) minY = calPoints[i].rawY;
    if (calPoints[i].rawY > maxY) maxY = calPoints[i].rawY;
  }
  
  // Display on screen
  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE);
  tft.setCursor(10, 90);
  tft.println("Copy these values:");
  
  tft.setTextColor(TFT_CYAN);
  tft.setCursor(10, 110);
  tft.print("#define TS_MINX ");
  tft.println(minX);
  
  tft.setCursor(10, 125);
  tft.print("#define TS_MAXX ");
  tft.println(maxX);
  
  tft.setCursor(10, 140);
  tft.print("#define TS_MINY ");
  tft.println(minY);
  
  tft.setCursor(10, 155);
  tft.print("#define TS_MAXY ");
  tft.println(maxY);
  
  tft.setTextColor(TFT_YELLOW);
  tft.setCursor(10, 180);
  tft.println("Check Serial Monitor");
  tft.setCursor(10, 195);
  tft.println("for detailed results");
  
  // Print detailed results to serial
  Serial.println("\n\n========================================");
  Serial.println("CALIBRATION RESULTS");
  Serial.println("========================================\n");
  
  Serial.println("Calibration Points:");
  Serial.println("-------------------");
  for (int i = 0; i < numCalPoints; i++) {
    Serial.print(calPoints[i].name);
    Serial.print(": Screen(");
    Serial.print(calPoints[i].screenX);
    Serial.print(",");
    Serial.print(calPoints[i].screenY);
    Serial.print(") -> Raw(");
    Serial.print(calPoints[i].rawX);
    Serial.print(",");
    Serial.print(calPoints[i].rawY);
    Serial.println(")");
  }
  
  Serial.println("\n\nCALIBRATION VALUES TO USE:");
  Serial.println("==========================");
  Serial.print("#define TS_MINX ");
  Serial.println(minX);
  Serial.print("#define TS_MAXX ");
  Serial.println(maxX);
  Serial.print("#define TS_MINY ");
  Serial.println(minY);
  Serial.print("#define TS_MAXY ");
  Serial.println(maxY);
  
  Serial.println("\n\nROTATION MAPPING:");
  Serial.println("=================");
  Serial.println("If touch doesn't align with screen, use:");
  Serial.println("\n// Mode 1: 90° CW rotation (right=down, left=up)");
  Serial.println("int x = map(rawY, TS_MINY, TS_MAXY, 0, 320);");
  Serial.println("int y = map(rawX, TS_MAXX, TS_MINX, 0, 240);");
  Serial.println("\n// Mode 2: 180° rotation");
  Serial.println("int x = map(rawX, TS_MAXX, TS_MINX, 0, 320);");
  Serial.println("int y = map(rawY, TS_MAXY, TS_MINY, 0, 240);");
  Serial.println("\n// Mode 3: 270° CW rotation");
  Serial.println("int x = map(rawY, TS_MAXY, TS_MINY, 0, 320);");
  Serial.println("int y = map(rawX, TS_MINX, TS_MAXX, 0, 240);");
  
  Serial.println("\n\nCopy these into your sketch!");
  Serial.println("========================================\n");
  
  // Test accuracy
  Serial.println("\nAccuracy Analysis:");
  Serial.println("------------------");
  int xRange = maxX - minX;
  int yRange = maxY - minY;
  Serial.print("X Range: ");
  Serial.print(xRange);
  Serial.print(" (");
  Serial.print(xRange / 320.0, 2);
  Serial.println(" units per pixel)");
  Serial.print("Y Range: ");
  Serial.print(yRange);
  Serial.print(" (");
  Serial.print(yRange / 240.0, 2);
  Serial.println(" units per pixel)");
  
  if (xRange < 300 || yRange < 300) {
    Serial.println("\n⚠ WARNING: Range seems small.");
    Serial.println("  Touch might not be very accurate.");
    Serial.println("  Try recalibrating with corner touches.");
  } else {
    Serial.println("\n✓ Good calibration range!");
  }
}
