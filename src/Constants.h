#include "fonts/ChakraPetch-Regular22.h"
#include "fonts/ChakraPetch-Regular28.h"

#define FONT_DEFAULT ChakraPetchRegular22
#define FONT_LARGE ChakraPetchRegular28

#define APP_VERSION "v1.2.1"

#define AP_NAME "AWTRIX STREAM-Setup"
#define AP_PASSWORD "12345678"

#define AWTRIX_V3_API_PATH "/api/screen"
#define AWTRIX_NG_API_PATH "/api/v1/display/screen"

// How long a connection hiccup is tolerated before showing any visual feedback.
#define AWTRIX_ERROR_HINT_DELAY_MS 1500
// Total time a connection has to recover before the "No HTTP response" alert is shown.
#define AWTRIX_ERROR_ALERT_DELAY_MS 5000
// Pause between retries while a connection attempt is failing.
#define AWTRIX_ERROR_RETRY_INTERVAL_MS 150

#define ORANGE 0xfc00
#define BLUE 0x05b9
#define WHITE 0xffff
#define BLACK 0x0000
#define RED 0xc800
#define DARKGREY 0x39c7
#define LIGHTGREY 0xbdf7
#define GREEN 0x07e0
#define LIGHTBLUE 0x6f7f


#define RECT_SIZE 8
#define RECT_SPACING 1
#define AWTRIX_WIDTH 32
#define DATA_LENGTH 256
#define HORIZONTAL_OFFSET 16
#define VERTICAL_OFFSET 50

#define DISPLAY_WIDTH 320
#define DISPLAY_HEIGHT 172
