
#include "esp_lcd_touch_axs15231b.h"
#include <Wire.h>
#include "TCA9554.h"

/* Pin assignments for ESP32-S3-Touch-LCD-3.5B */
#define LCD_QSPI_CS 12
#define LCD_QSPI_CLK 5
#define LCD_QSPI_D0 1
#define LCD_QSPI_D1 2
#define LCD_QSPI_D2 3
#define LCD_QSPI_D3 4
#define GFX_BL 6  // default backlight pin, you may replace DF_GFX_BL to actual backlight pin
#define I2C_SDA 8
#define I2C_SCL 7
#define TCA_ADDRESS 0x20

/* Used to initialize the 8-channel port expander */
#define DEV_DEVICE_INIT() \
  Wire.begin(I2C_SDA, I2C_SCL); \
  TCA.begin(); \
  TCA.pinMode1(1, OUTPUT); \
  TCA.write1(1, 1); \
  delay(10); \
  TCA.write1(1, 0); \
  delay(10); \
  TCA.write1(1, 1); \
  delay(200);

#define ROTATION 3
#define WIDTH 320
#define HEIGHT 480
#define CANVAS
#define ESP32

TCA9554 TCA(TCA_ADDRESS);

Arduino_DataBus *bus = new Arduino_ESP32QSPI(LCD_QSPI_CS, LCD_QSPI_CLK, LCD_QSPI_D0, LCD_QSPI_D1, LCD_QSPI_D2, LCD_QSPI_D3);
Arduino_GFX *g = new Arduino_AXS15231B(bus, -1 /* RST */, 0 /* rotation */, false, WIDTH, HEIGHT);    // Canvas DOES work properly
Arduino_Canvas *gfx = new Arduino_Canvas(WIDTH, HEIGHT, g, 0, 0, ROTATION);