#include <Arduino.h>
#include <SPI.h>
#include <DHT.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

// =====================================================
// CPS NODE V1 - LOCKED GPIO MAP
// =====================================================

#define MQ2_PIN       4
#define DHT_PIN       5
#define FLAME_PIN     6

#define TFT_RST       8
#define TFT_DC        9
#define TFT_CS        10
#define TFT_MOSI      11
#define TFT_CLK       12

#define SERVO_PIN     16
#define TRIG_PIN      14
#define ECHO_PIN      15

// =====================================================
// SENSOR / DISPLAY SETUP
// =====================================================

#define DHTTYPE DHT22

DHT dht(DHT_PIN, DHTTYPE);
Adafruit_ST7735 tft(TFT_CS, TFT_DC, TFT_RST);

// Change to false only if flame logic appears reversed.
const bool FLAME_ACTIVE_LOW = true;

// =====================================================
// FINAL VERIFIED SERVO CALIBRATION
// =====================================================

#define SERVO_LEFT_US   700
#define SERVO_FRONT_US  1500
#define SERVO_RIGHT_US  2300

// =====================================================
// GLOBAL SENSOR VALUES
// =====================================================

float temperature = NAN;
float humidity = NAN;

int mq2Raw = 0;
bool flameDetected = false;

float distanceLeft = -1;
float distanceFront = -1;
float distanceRight = -1;

// =====================================================
// EXACT SERVO METHOD THAT ALREADY WORKED
// =====================================================

void servoPulse(int pulseUs)
{
    // 60 × 20 ms ≈ 1.2 seconds of servo control pulses
    for (int i = 0; i < 60; i++)
    {
        digitalWrite(SERVO_PIN, HIGH);
        delayMicroseconds(pulseUs);

        digitalWrite(SERVO_PIN, LOW);
        delayMicroseconds(20000 - pulseUs);
    }
}

// =====================================================
// HC-SR04
// =====================================================

float readDistance()
{
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(3);

    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);

    digitalWrite(TRIG_PIN, LOW);

    unsigned long duration =
        pulseIn(ECHO_PIN, HIGH, 30000);

    if (duration == 0)
    {
        return -1.0;
    }

    return duration * 0.0343f / 2.0f;
}

// =====================================================
// MOVE SERVO + READ DISTANCE
// =====================================================

float scanDirection(
    const char* direction,
    int pulseUs)
{
    Serial.println();

    Serial.print("Moving ");
    Serial.print(direction);

    Serial.print(" | Pulse: ");
    Serial.print(pulseUs);
    Serial.println(" us");

    // Exact proven servo-control method
    servoPulse(pulseUs);

    // Let ultrasonic head settle
    delay(250);

    float distance = readDistance();

    Serial.print(direction);
    Serial.print(" distance: ");

    if (distance < 0)
    {
        Serial.println("NO ECHO");
    }
    else
    {
        Serial.print(distance, 1);
        Serial.println(" cm");
    }

    return distance;
}

// =====================================================
// MQ-2
// =====================================================

int readMQ2()
{
    long total = 0;

    for (int i = 0; i < 10; i++)
    {
        total += analogRead(MQ2_PIN);
        delay(5);
    }

    return total / 10;
}

// =====================================================
// ENVIRONMENTAL SENSORS
// =====================================================

void readEnvironment()
{
    temperature = dht.readTemperature();
    humidity = dht.readHumidity();

    mq2Raw = readMQ2();

    int flameRaw = digitalRead(FLAME_PIN);

    if (FLAME_ACTIVE_LOW)
    {
        flameDetected = (flameRaw == LOW);
    }
    else
    {
        flameDetected = (flameRaw == HIGH);
    }
}

// =====================================================
// TFT DISPLAY
// =====================================================

void showBootScreen()
{
    tft.fillScreen(ST77XX_BLACK);

    tft.setTextColor(ST77XX_CYAN);
    tft.setTextSize(2);

    tft.setCursor(10, 18);
    tft.println("CPS NODE V1");

    tft.setTextColor(ST77XX_WHITE);
    tft.setTextSize(1);

    tft.setCursor(28, 53);
    tft.println("ESP32-S3 N16R8");

    tft.setTextColor(ST77XX_YELLOW);

    tft.setCursor(35, 70);
    tft.println("FULL TEST");

    tft.setTextColor(ST77XX_GREEN);

    tft.setCursor(45, 90);
    tft.println("BOOTING...");
}

void updateDisplay()
{
    tft.fillScreen(ST77XX_BLACK);

    // Header
    tft.setTextSize(1);
    tft.setTextColor(ST77XX_CYAN);

    tft.setCursor(4, 4);
    tft.print("CPS NODE V1");

    tft.drawLine(
        0,
        15,
        159,
        15,
        ST77XX_BLUE
    );

    // Temperature
    tft.setTextColor(ST77XX_WHITE);

    tft.setCursor(4, 22);
    tft.print("TEMP:");

    if (isnan(temperature))
    {
        tft.print(" ERR");
    }
    else
    {
        tft.print(" ");
        tft.print(temperature, 1);
        tft.print("C");
    }

    // Humidity
    tft.setCursor(85, 22);
    tft.print("HUM:");

    if (isnan(humidity))
    {
        tft.print("ERR");
    }
    else
    {
        tft.print((int)humidity);
        tft.print("%");
    }

    // Gas
    tft.setCursor(4, 38);
    tft.print("GAS RAW:");

    tft.setTextColor(ST77XX_YELLOW);
    tft.print(" ");
    tft.print(mq2Raw);

    // Flame
    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(4, 54);
    tft.print("FLAME:");

    if (flameDetected)
    {
        tft.setTextColor(ST77XX_RED);
        tft.print(" DETECTED");
    }
    else
    {
        tft.setTextColor(ST77XX_GREEN);
        tft.print(" CLEAR");
    }

    // Distance section
    tft.setTextColor(ST77XX_CYAN);

    tft.setCursor(4, 73);
    tft.print("DISTANCE SCAN");

    tft.setTextColor(ST77XX_WHITE);

    // Left
    tft.setCursor(4, 90);
    tft.print("L:");

    if (distanceLeft < 0)
        tft.print("---");
    else
        tft.print(distanceLeft, 0);

    tft.print("cm");

    // Front
    tft.setCursor(56, 90);
    tft.print("F:");

    if (distanceFront < 0)
        tft.print("---");
    else
        tft.print(distanceFront, 0);

    tft.print("cm");

    // Right
    tft.setCursor(108, 90);
    tft.print("R:");

    if (distanceRight < 0)
        tft.print("---");
    else
        tft.print(distanceRight, 0);

    tft.print("cm");

    // System status
    tft.setTextColor(ST77XX_GREEN);

    tft.setCursor(4, 112);
    tft.print("SYSTEM: ONLINE");
}

// =====================================================
// SERIAL REPORT
// =====================================================

void printReport()
{
    Serial.println();
    Serial.println("==================================");
    Serial.println("CPS NODE V1 - FULL SENSOR REPORT");
    Serial.println("==================================");

    Serial.print("Temperature : ");

    if (isnan(temperature))
    {
        Serial.println("ERROR");
    }
    else
    {
        Serial.print(temperature, 1);
        Serial.println(" C");
    }

    Serial.print("Humidity    : ");

    if (isnan(humidity))
    {
        Serial.println("ERROR");
    }
    else
    {
        Serial.print(humidity, 1);
        Serial.println(" %");
    }

    Serial.print("MQ-2 Raw    : ");
    Serial.print(mq2Raw);
    Serial.println(" / 4095");

    Serial.print("Flame       : ");

    if (flameDetected)
        Serial.println("DETECTED");
    else
        Serial.println("CLEAR");

    Serial.println();

    Serial.println("Directional Distance:");

    Serial.print("LEFT  : ");
    Serial.print(distanceLeft, 1);
    Serial.println(" cm");

    Serial.print("FRONT : ");
    Serial.print(distanceFront, 1);
    Serial.println(" cm");

    Serial.print("RIGHT : ");
    Serial.print(distanceRight, 1);
    Serial.println(" cm");

    Serial.println();

    Serial.print("Free Heap   : ");
    Serial.print(ESP.getFreeHeap());
    Serial.println(" bytes");

    Serial.print("Free PSRAM  : ");
    Serial.print(ESP.getFreePsram());
    Serial.println(" bytes");

    Serial.println("==================================");
}

// =====================================================
// SETUP
// =====================================================

void setup()
{
    Serial.begin(115200);

    delay(1200);

    Serial.println();
    Serial.println("==================================");
    Serial.println("CPS NODE V1 FULL HARDWARE TEST");
    Serial.println("==================================");

    // Sensors
    pinMode(MQ2_PIN, INPUT);
    pinMode(FLAME_PIN, INPUT);

    // Ultrasonic
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);

    digitalWrite(TRIG_PIN, LOW);

    // Servo
    pinMode(SERVO_PIN, OUTPUT);
    digitalWrite(SERVO_PIN, LOW);

    // DHT
    dht.begin();

    // TFT
    SPI.begin(
        TFT_CLK,
        -1,
        TFT_MOSI,
        TFT_CS
    );

    tft.initR(INITR_BLACKTAB);

    // Verified orientation
    tft.setRotation(3);

    showBootScreen();

    // Start servo facing FRONT
    Serial.println("Centering ultrasonic head...");

    servoPulse(SERVO_FRONT_US);

    delay(1000);

    Serial.println("Initialization complete.");
}

// =====================================================
// MAIN LOOP
// =====================================================

void loop()
{
    Serial.println();
    Serial.println("========== NEW SCAN ==========");

    // ---------------------------------
    // Environmental measurements
    // ---------------------------------

    readEnvironment();

    // ---------------------------------
    // LEFT
    // ---------------------------------

    distanceLeft =
        scanDirection(
            "LEFT",
            SERVO_LEFT_US
        );

    delay(300);

    // ---------------------------------
    // FRONT
    // ---------------------------------

    distanceFront =
        scanDirection(
            "FRONT",
            SERVO_FRONT_US
        );

    delay(300);

    // ---------------------------------
    // RIGHT
    // ---------------------------------

    distanceRight =
        scanDirection(
            "RIGHT",
            SERVO_RIGHT_US
        );

    delay(300);

    // ---------------------------------
    // Return sensor head FRONT
    // ---------------------------------

    Serial.println();
    Serial.println("Returning FRONT...");

    servoPulse(SERVO_FRONT_US);

    // ---------------------------------
    // Display + Serial
    // ---------------------------------

    updateDisplay();

    printReport();

    // Keep values visible before new scan
    delay(3000);
}
