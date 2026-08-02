/* Renderer for rpp-infodash.
 *
 * Current work:
 * Copyright (C) 2024-2025 Arthur Antunes
 * 
 * Based on original work:
 * Copyright (C) 2022-2024  Luke Marzen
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
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <Units.h>

#include "renderer.h"
#include "api_response.h"
#include "config.h"
#include "display_utils.h"
#include "display_helper.h"
#include <fonts/FreeSans.h>

// icon header files
#include "icons/icons_48x48.h"
#include "icons/icons_196x196.h"

const char *shortWeekdays[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
const char *weekdays[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
const char *months[] = {"January", "February", "March", "April", "May", "June",
                        "July", "August", "September", "October", "November", "December"};

/* Returns the string width in pixels
 */
uint16_t getStringWidth(const String &text)
{
  int16_t x1, y1;
  uint16_t w, h;
  w = myScreen.stringSizeX(text);
  //display.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
  return w;
}

/* Returns the string height in pixels
 */
uint16_t getStringHeight(const String &text)
{
  int16_t x1, y1;
  uint16_t w, h;
  h = myScreen.characterSizeY();
  //display.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
  return h;
}

/* Draws a string with alignment
 */
void drawString(int16_t x, int16_t y, const String &text, alignment_t alignment,
                uint16_t color)
{
  int16_t x1, y1;
  uint16_t w, h;
  getDisplay().getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
  if (alignment == RIGHT)
  {
    x = x - w;
  }
  if (alignment == CENTER)
  {
    x = x - w / 2;
  }
  drawText(x, y, text, color);
  return;
} // end drawString

/* Draws a string that will flow into the next line when max_width is reached.
 * If a string exceeds max_lines an ellipsis (...) will terminate the last word.
 * Lines will break at spaces(' ') and dashes('-').
 *
 * Note: max_width should be big enough to accommodate the largest word that
 *       will be displayed. If an unbroken string of characters longer than
 *       max_width exist in text, then the string will be printed beyond
 *       max_width.
 */
uint16_t drawMultiLnString(int16_t x, int16_t y, const String &text,
                       alignment_t alignment, uint16_t max_width,
                       uint16_t max_lines, int16_t line_spacing,
                       uint16_t color)
{
  uint16_t current_line = 0;
  String textRemaining = text;
  // print until we reach max_lines or no more text remains
  while (current_line < max_lines && textRemaining.length() > 0)
  {
    int16_t  x1, y1;
    uint16_t w, h;

    getDisplay().getTextBounds(textRemaining, 0, 0, &x1, &y1, &w, &h);

    int endIndex = textRemaining.length();
    // check if remaining text is to wide, if it is then print what we can
    String subStr = textRemaining;
    int splitAt = 0;
    int keepLastChar = 0;
    while (w > max_width && splitAt != -1)
    {
      if (keepLastChar)
      {
        // if we kept the last character during the last iteration of this while
        // loop, remove it now so we don't get stuck in an infinite loop.
        subStr.remove(subStr.length() - 1);
      }

      // find the last place in the string that we can break it.
      if (current_line < max_lines - 1)
      {
        splitAt = (std::max)(subStr.lastIndexOf(" "),
                           subStr.lastIndexOf("-"));
      }
      else
      {
        // this is the last line, only break at spaces so we can add ellipsis
        splitAt = subStr.lastIndexOf(" ");
      }

      // if splitAt == -1 then there is an unbroken set of characters that is
      // longer than max_width. Otherwise if splitAt != -1 then we can continue
      // the loop until the string is <= max_width
      if (splitAt != -1)
      {
        endIndex = splitAt;
        subStr = subStr.substring(0, endIndex + 1);

        char lastChar = subStr.charAt(endIndex);
        if (lastChar == ' ')
        {
          // remove this char now so it is not counted towards line width
          keepLastChar = 0;
          subStr.remove(endIndex);
          --endIndex;
        }
        else if (lastChar == '-')
        {
          // this char will be printed on this line and removed next iteration
          keepLastChar = 1;
        }

        if (current_line < max_lines - 1)
        {
          // this is not the last line
          getDisplay().getTextBounds(subStr, 0, 0, &x1, &y1, &w, &h);
        }
        else
        {
          // this is the last line, we need to make sure there is space for
          // ellipsis
          getDisplay().getTextBounds(subStr + "...", 0, 0, &x1, &y1, &w, &h);
          if (w <= max_width)
          {
            // ellipsis fit, add them to subStr
            subStr = subStr + "...";
          }
        }
      } // end if (splitAt != -1)
    } // end inner while

    drawString(x, y + (current_line * line_spacing), subStr, alignment, color);

    // update textRemaining to no longer include what was printed
    // +1 for exclusive bounds, +1 to get passed space/dash
    textRemaining = textRemaining.substring(endIndex + 2 - keepLastChar);

    ++current_line;
  } // end outer while

  return current_line;
} // end drawMultiLnString

/* This function is responsible for drawing the current conditions and
 * associated icons.
 */
void drawCurrentConditions(const owm_current_t &current,
                           const owm_daily_t &today,
                           const gmaps_resp_t &gm_d_1,
                           const gmaps_resp_t &gm_d_2,
                           const SensorData &sensorData)
{
  String dataStr, unitStr;
  // current weather icon
  drawInvertedBitmap(0, 0,
                             getCurrentConditionsBitmap196(current, today),
                             196, 196, myColours.black);

  // current temp
  dataStr = String(static_cast<int>(
            std::round(K_TO_F(current.temp))));
  setFont(&FONT_48pt8b_temperature);
  drawString(196 + 164 / 2 - 20, 196 / 2 + 69 / 2, dataStr, CENTER);
  setFont(&FONT_14pt8b);
  drawString(getDisplay().getCursorX(), 196 / 2 - 69 / 2 + 20, "\260F", LEFT);
  // current feels like
  dataStr = String("Feels like") + ' '
            + String(static_cast<int>(std::round(
                     K_TO_C(current.temp)))) 
                     + "\260C";
  setFont(&FONT_12pt8b);
  drawString(196 + 164 / 2, 98 + 69 / 2 + 12 + 17, dataStr, CENTER);

  // line dividing top and bottom display areas
  // display.drawLine(0, 196, DISP_WIDTH - 1, 196, GxEPD_BLACK);

  // current weather data icons
  drawInvertedBitmap(0, 204 + (48 + 8) * 0,
                      wi_sunrise_48x48, 48, 48, myColours.black);
  drawInvertedBitmap(0, 204 + (48 + 8) * 1,
                      wi_strong_wind_48x48, 48, 48, myColours.black);
  // drawInvertedBitmap(0, 204 + (48 + 8) * 2,
  //                    wi_time_1_48x48, 48, 48, myColours.black);
  drawInvertedBitmap(0, 204 + (48 + 8) * 3,
                             air_filter_48x48, 48, 48, myColours.black);
  drawInvertedBitmap(0, 204 + (48 + 8) * 4,
                             house_thermometer_48x48, 48, 48, myColours.black);
  drawInvertedBitmap(170, 204 + (48 + 8) * 0,
                             wi_sunset_48x48, 48, 48, myColours.black);
  drawInvertedBitmap(170, 204 + (48 + 8) * 1,
                             wi_humidity_48x48, 48, 48, myColours.black);
  // drawInvertedBitmap(170, 204 + (48 + 8) * 2,
  //                            wi_time_1_48x48, 48, 48, myColours.black);
  drawInvertedBitmap(170, 204 + (48 + 8) * 3,
                             visibility_icon_48x48, 48, 48, myColours.black);
  drawInvertedBitmap(170, 204 + (48 + 8) * 4,
                             house_humidity_48x48, 48, 48, myColours.black);

  // current weather data labels
  setFont(&FONT_7pt8b);
  drawString(48, 204 + 10 + (48 + 8) * 0, "Sunrise", LEFT);
  drawString(48, 204 + 10 + (48 + 8) * 1, "Wind", LEFT);
  // drawString(48, 204 + 10 + (48 + 8) * 2, "Office #1", LEFT);
  drawString(48, 204 + 10 + (48 + 8) * 3, "Air Quality", LEFT);
  drawString(48, 204 + 10 + (48 + 8) * 4, "Temperature", LEFT);
  drawString(170 + 48, 204 + 10 + (48 + 8) * 0, "Sunset", LEFT);
  drawString(170 + 48, 204 + 10 + (48 + 8) * 1, "Humidity", LEFT);
  // drawString(170 + 48, 204 + 10 + (48 + 8) * 2, "Office #2", LEFT);
  drawString(170 + 48, 204 + 10 + (48 + 8) * 3, "VOC", LEFT);
  drawString(170 + 48, 204 + 10 + (48 + 8) * 4, "Humidity", LEFT);

  // sunrise
  setFont(&FONT_12pt8b);
  time_t ts = current.sunrise + UTC_IN_SECONDS;
  struct tm *timeInfo = localtime(&ts);
  String time = String(timeInfo->tm_hour) + ":" + String(timeInfo->tm_min);
  drawString(48, 204 + 17 / 2 + (48 + 8) * 0 + 48 / 2, time, LEFT);

  // wind
  dataStr = String(static_cast<int>(std::round(
      M_PER_S_TO_MI_PER_HR(current.wind_speed))));
  unitStr = " mph";
  drawString(48, 204 + 17 / 2 + (48 + 8) * 1 + 48 / 2, dataStr, LEFT);
  setFont(&FONT_8pt8b);
  drawString(getDisplay().getCursorX(), 204 + 17 / 2 + (48 + 8) * 1 + 48 / 2,
             unitStr, LEFT);

  // office #1
  // setFont(&FONT_12pt8b);
  // dataStr = gm_d_1.rows[0].elements[0].duration_in_traffic.text;
  // drawString(48, 204 + 17 / 2 + (48 + 8) * 2 + 48 / 2, dataStr, LEFT);

  // air quality index
  setFont(&FONT_12pt8b);
  dataStr = String(static_cast<int>(std::round(sensorData.massConcentrationPm2p5))) 
      + "-" + String(static_cast<int>(std::round(sensorData.massConcentrationPm10p0)));
  drawString(48, 204 + 17 / 2 + (48 + 8) * 3 + 48 / 2, dataStr, LEFT);
  setFont(&FONT_8pt8b);
  drawString(getDisplay().getCursorX(), 204 + 17 / 2 + (48 + 8) * 3 + 48 / 2,
             " " + sensorData.pmDescription, LEFT);

  //Indoor temperature
  setFont(&FONT_12pt8b);
  dataStr = String(static_cast<int>(std::round(C_TO_F(sensorData.ambientTemperature))));
  drawString(48, 204 + 17 / 2 + (48 + 8) * 4 + 48 / 2, dataStr, LEFT);
  setFont(&FONT_8pt8b);
  drawString(getDisplay().getCursorX(), 204 + 17 / 2 + (48 + 8) * 4 + 48 / 2,
             " F\260", LEFT);

  // sunset
  setFont(&FONT_12pt8b);
  ts = current.sunset + UTC_IN_SECONDS;
  timeInfo = localtime(&ts);
  time = String(timeInfo->tm_hour) + ":" + String(timeInfo->tm_min);
  drawString(170 + 48, 204 + 17 / 2 + (48 + 8) * 0 + 48 / 2, time, LEFT);

  // humidity
  setFont(&FONT_12pt8b);
  dataStr = String(current.humidity);
  drawString(170 + 48, 204 + 17 / 2 + (48 + 8) * 1 + 48 / 2, dataStr, LEFT);
  setFont(&FONT_8pt8b);
  drawString(getDisplay().getCursorX(), 204 + 17 / 2 + (48 + 8) * 1 + 48 / 2,
             " %", LEFT);

  // office #2
  // setFont(&FONT_12pt8b);
  // dataStr = gm_d_2.rows[0].elements[0].duration_in_traffic.text;
  // drawString(170 + 48, 204 + 17 / 2 + (48 + 8) * 2 + 48 / 2, dataStr, LEFT);
  // setFont(&FONT_8pt8b);
  // drawString(getDisplay().getCursorX(), 204 + 17 / 2 + (48 + 8) * 2 + 48 / 2,
  //            " mm", LEFT);

  // voc
  setFont(&FONT_12pt8b);
  dataStr = String(static_cast<int>(sensorData.vocIndex));
  drawString(170 + 48, 204 + 17 / 2 + (48 + 8) * 3 + 48 / 2, dataStr, LEFT);
  setFont(&FONT_8pt8b);
  drawString(getDisplay().getCursorX(), 204 + 17 / 2 + (48 + 8) * 3 + 48 / 2,
             " " + sensorData.vocIndexDescription, LEFT);

  // indoor humidity
  setFont(&FONT_12pt8b);
  dataStr = String(sensorData.ambientHumidity);
  drawString(170 + 48, 204 + 17 / 2 + (48 + 8) * 4 + 48 / 2, dataStr, LEFT);
  setFont(&FONT_8pt8b);
  drawString(getDisplay().getCursorX(), 204 + 17 / 2 + (48 + 8) * 4 + 48 / 2,
             " %", LEFT);

  return;
} // end drawCurrentConditions

/* The % operator in C++ is not a true modulo operator but it instead a
 * remainder operator. The remainder operator and modulo operator are equivalent
 * for positive numbers, but not for negatives. The follow implementation of the
 * modulo operator works for +/-a and +b.
 */
inline int modulo(int a, int b)
{
  const int result = a % b;
  return result >= 0 ? result : result + b;
}

/* This function is responsible for drawing the city string and date
 * information in the top right corner.
 */
void drawLocationDate(const String &city, const tm &timeInfo)
{
  // location, date
  setFont(&FONT_16pt8b);
  drawString(SCREEN_WIDTH - 2, 23, city, RIGHT, myColours.black);
  setFont(&FONT_12pt8b);
  String date = String(weekdays[timeInfo.tm_wday]) + ", " + String(months[timeInfo.tm_mon]) + " " + String(timeInfo.tm_mday);
  drawString(SCREEN_WIDTH - 2, 30 + 4 + 17, date, RIGHT);
  return;
} // end drawLocationDate

/* This function is responsible for drawing the five day forecast.
 */
void drawForecast(const owm_daily_t *daily, tm timeInfo)
{
  // 5 day, forecast
  String hiStr, loStr;
  String dataStr, unitStr;
  for (int i = 0; i < 5; ++i)
  {
    int x = 398 + (i * 82);

    // icons
    drawInvertedBitmap(x, 98 + 69 / 2 - 32 - 6,
                       getForecastBitmap64(daily[i]),
                       64, 64, myColours.black);
    // day of week label
    setFont(&FONT_11pt8b);
    drawString(x + 31 - 2, 98 + 69 / 2 - 32 - 26 - 6 + 16, shortWeekdays[timeInfo.tm_wday], CENTER);
    timeInfo.tm_wday = (timeInfo.tm_wday + 1) % 7; // increment to next day

    // high | low
    setFont(&FONT_8pt8b);
    drawString(x + 31, 98 + 69 / 2 + 38 - 6 + 12, "|", CENTER);

    hiStr = String(static_cast<int>(
                std::round(K_TO_F(daily[i].temp.max)))) +
            "\260";
    loStr = String(static_cast<int>(
                std::round(K_TO_F(daily[i].temp.min)))) +
            "\260";

    drawString(x + 31 - 4, 98 + 69 / 2 + 38 - 6 + 12, hiStr, RIGHT);
    drawString(x + 31 + 5, 98 + 69 / 2 + 38 - 6 + 12, loStr, LEFT);
  }

  return;
} // end drawForecast

void drawDashboard(const stoic_quote_t &quote, const gcal_resp_t &gcResponse,
                   bool hasCachedDailyContent, int wifiRSSI,
                   const tm &timeInfo)
{

  uint16_t x = 330;
  uint16_t y = 237;
  drawLine(x - 10, y - 28, 0, SCREEN_HEIGTH - (y - 28) - 2, myColours.black);

  // Use the full dashboard error only until daily content has been cached.
  if (wifiRSSI == 0 && !hasCachedDailyContent)
  {
    drawInvertedBitmap(x + ((SCREEN_WIDTH - 2 - x) - 196) / 2,
                       y + ((SCREEN_HEIGTH - 2 - y) - 196) / 2,
                       wifi_off_196x196, 196, 196, myColours.black);
    return;
  }

  // Quote
  if (quote.text.length() > 0)
  {
    setFont(&FONT_14pt8b);
    uint16_t lines = drawMultiLnString(x, y, quote.text, LEFT,
                                       SCREEN_WIDTH - x - 10, 5, 30,
                                       myColours.black);
    setFont(&FONT_8pt8b);
    drawString(SCREEN_WIDTH - 3, y + 16 + (lines - 1) * 30,
               "- " + quote.author, RIGHT);
  }

  // Events
  if (gcResponse.events.size() > 0) {
    drawInvertedBitmap(x, 204 + (48 + 8) * 3,
                       wi_calendar_48x48, 48, 48, myColours.black);
    setFont(&FONT_7pt8b);
    drawString(x + 48 + 2, 204 + 10 + (48 + 8) * 3 + 2, gcResponse.events[0].startDateTime, LEFT);
    setFont(&FONT_12pt8b);
    drawString(x + 48 + 2, 204 + 17 / 2 + (48 + 8) * 3 + 48 / 2 + 2, gcResponse.events[0].summary, LEFT);
  }

  if (gcResponse.events.size() > 1) {
    drawInvertedBitmap(x, 204 + (48 + 8) * 4,
                       wi_calendar_48x48, 48, 48, myColours.black);
    setFont(&FONT_7pt8b);
    drawString(x + 48 + 2, 204 + 10 + (48 + 8) * 4 + 2, gcResponse.events[1].startDateTime, LEFT);
    setFont(&FONT_12pt8b);
    drawString(x + 48 + 2, 204 + 17 / 2 + (48 + 8) * 4 + 48 / 2 + 2, gcResponse.events[1].summary, LEFT);
  }

  // Time
  setFont(&FONT_7pt8b);
  char buffer[30];
  strftime(buffer, sizeof(buffer), "Last updated on: %H:%M:%S", &timeInfo);
  drawString(SCREEN_WIDTH - 23, SCREEN_HEIGTH - 2, String(buffer), RIGHT);

  // wifi
  drawInvertedBitmap(SCREEN_WIDTH - 16 - 2, SCREEN_HEIGTH - 16, getWiFiBitmap16(wifiRSSI),
                     16, 16, myColours.black);

  return;
} // end drawDashboard
