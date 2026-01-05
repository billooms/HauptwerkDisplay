/**
 * Display multiple lines of text from Hauptwer VPO to a small display. 
 * This is specifically written for a Waveshare ESP32-S3-Touch-LCD-3.5B display 
 * board but could be adapted to other similar boards. See the latest documentation
 * for the ESP32-S3-Touch-LCD-3.5B board to make sure you are using the correct 
 * versions of the LVGL library (v9.2.2) and GFX Library (v1.6.0). Later versions
 * might not work. 
 *
 * @author Bill Ooms. Copyright 2026 Studio of Bill Ooms. All rights reserved.
 * 
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 * 
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 * 
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
  
#include <lvgl.h>
#include <Arduino_GFX_Library.h>
#include <Control_Surface.h>  // Include the Control Surface library

/*****************
 * Board_Setup.h defines the pins, DEV_DEVICE_INIT() to initialize port expander,
 * defines the display size and orientation, and creates the bus, and gfx canvas. 
 *****************/
#include "Board_Setup.h"

/* The display and draw buffer */
lv_display_t *display;
lv_color_t *disp_draw_buf;

/* Instantiate a MIDI over USB interface */
USBMIDI_Interface midi;

/* Return the elapsed time in milliseconds */
uint32_t my_get_millis(void) {
  return millis();
}

/* LVGL calls this when a rendered image needs to copied to the display */
void my_disp_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
  uint32_t w = lv_area_get_width(area);
  uint32_t h = lv_area_get_height(area);
  gfx->draw16bitRGBBitmap(area->x1, area->y1, (uint16_t *)px_map, w, h);
  lv_disp_flush_ready(disp);  //Call it to tell LVGL you are ready
}

/* Read the touchpad */
void my_touchpad_read(lv_indev_t *indev, lv_indev_data_t *data) {
  touch_data_t touch_data;
  bsp_touch_read();
  if (bsp_touch_get_coordinates(&touch_data)) {
    data->state = LV_INDEV_STATE_PRESSED;
    data->point.x = touch_data.coords[0].x;  // Set the coordinates
    data->point.y = touch_data.coords[0].y;
  } else {
    data->state = LV_INDEV_STATE_RELEASED;
  }
}

/* Create the main GUI */ lv_obj_t *all_labels[8];  // save pointers to the labels after they are created
void lv_create_main_gui(void) {
  static int32_t col_desc[] = { LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST };
  static int32_t row_desc[] = { LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST };

  /*Create a container with grid*/
  lv_obj_t *cont = lv_obj_create(lv_screen_active());
  lv_obj_set_size(cont, gfx->width(), gfx->height());
  lv_obj_center(cont);
  lv_obj_set_grid_dsc_array(cont, col_desc, row_desc);
  lv_obj_set_style_pad_top(cont, 2, LV_PART_MAIN);
  lv_obj_set_style_pad_bottom(cont, 2, LV_PART_MAIN);
  lv_obj_set_style_pad_left(cont, 2, LV_PART_MAIN);
  lv_obj_set_style_pad_right(cont, 2, LV_PART_MAIN);
  lv_obj_set_style_pad_row(cont, 1, 0);
  lv_obj_set_style_pad_column(cont, 1, 0);

  lv_obj_t *label;
  lv_obj_t *obj;

  for (int i = 0; i < 8; i++) {
    uint8_t col = i % 2;
    uint8_t row = i / 2;

    obj = lv_obj_create(cont);
    /*Stretch the cell horizontally and vertically too
         *Set span to 1 to make the cell 1 column/row sized*/
    lv_obj_set_grid_cell(obj, LV_GRID_ALIGN_STRETCH, col, 1,
                         LV_GRID_ALIGN_STRETCH, row, 1);

    label = lv_label_create(obj);
    all_labels[i] = label;
    lv_label_set_text_fmt(label, "Panel%d line%d", row, col);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_24, 0);
    lv_obj_align(label, LV_ALIGN_LEFT_MID, 0, 0);
  }
}

// Custom MIDI callback that displays incoming SysEx messages.
struct MyMIDI_Callbacks : MIDI_Callbacks {
  // This callback function is called when a SysEx message is received.
  void onSysExMessage(MIDI_Interface &, SysExMessage sysex) override {
    if ((sysex.data[1] == 0x7D) && (sysex.data[2] == 0x01)) {  // Only process Hauptwerk LCD sysex
      int panel = sysex.data[3];
      if ((panel >= 0) && (panel <= 3)) {  // Only process first 4 possible panels
        char line1[17], line2[17];
        strncpy(line1, (char *)sysex.data + 6, 16);
        line1[sizeof(line1) - 1] = '\0';
        strncpy(line2, (char *)sysex.data + 22, 16);
        line2[sizeof(line2) - 1] = '\0';
        lv_label_set_text(all_labels[panel * 2], line1);
        lv_label_set_text(all_labels[panel * 2 + 1], line2);
      }
    }
  }
} callback{};

/* Initial Setup */
void setup() {
#ifdef DEV_DEVICE_INIT
  DEV_DEVICE_INIT();
#endif

  // Serial.begin(115200);
  // Serial.println("Button Matrix example ");

  // Init Display
  if (!gfx->begin()) {
    // Serial.println("gfx->begin() failed!");
  }
  gfx->fillScreen(RGB565_RED);

#ifdef GFX_BL
  pinMode(GFX_BL, OUTPUT);
  digitalWrite(GFX_BL, HIGH);
#endif

  // Init touch device
  bsp_touch_init(&Wire, -1, gfx->getRotation(), gfx->width(), gfx->height());

  lv_init();

  /* Set a tick source so that LVGL will know how much time elapsed. */
  lv_tick_set_cb(my_get_millis);

  uint32_t screenWidth = gfx->width();
  uint32_t screenHeight = gfx->height();
  uint32_t bufSize = screenWidth * 40;
  disp_draw_buf = (lv_color_t *)heap_caps_malloc(bufSize * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!disp_draw_buf) {
    // remove MALLOC_CAP_INTERNAL flag try again
    disp_draw_buf = (lv_color_t *)heap_caps_malloc(bufSize * 2, MALLOC_CAP_8BIT);
  }
  if (!disp_draw_buf) {
    // Serial.println("LVGL disp_draw_buf allocate failed!");
  } else {
    display = lv_display_create(screenWidth, screenHeight);
    lv_display_set_flush_cb(display, my_disp_flush);
    lv_display_set_buffers(display, disp_draw_buf, NULL, bufSize * 2, LV_DISPLAY_RENDER_MODE_PARTIAL);

    /*Initialize the (dummy) input device driver*/
    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER); /*Touchpad should have POINTER type*/
    lv_indev_set_read_cb(indev, my_touchpad_read);

    // Function to draw the GUI (text, buttons and sliders)
    lv_create_main_gui();
  }

  midi.begin();  // initialize the MIDI interface
  midi.setCallbacks(callback);

  // Serial.println("Setup done");
}

/* Main loop */
void loop() {
  lv_task_handler(); /* let the GUI do its work */
  gfx->flush();      // need this because of canvas

  // Read incoming MIDI data and call the callback if a new
  // SysEx message has been received.
  midi.update();
  delay(5);
}
