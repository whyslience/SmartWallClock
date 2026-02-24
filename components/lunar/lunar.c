/*
 * lunar.c - Lunar Calendar Conversion (Ho Ngoc Duc Algorithm)
 * Converts solar date to Vietnamese Lunar date (Can Chi, Thien Can, Dia Chi).
 */

#include "lunar.h"
#include "esp_log.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

static const char *TAG = "LUNAR";

// --- Ho Ngoc Duc Lunar Calendar Algorithm ---

static double SunLongitude(double jdn);
static double NewMoon(int k);
static int GetSunLongitude(int dayNumber, int timeZone);
static int GetNewMoonDay(int k, int timeZone);
static int getLunarMonth11(int yy, int timeZone);
static int getLeapMonthOffset(int a11, int timeZone);

static double SunLongitude(double jdn) {
    double T = (jdn - 2451545.0) / 36525;
    double T2 = T * T;
    double dr = M_PI / 180;
    double M = 357.52910 + 35999.05030 * T - 0.0001559 * T2 - 0.00000048 * T * T2;
    double L0 = 280.46646 + 36000.76983 * T + 0.0003032 * T2;
    double DL = (1.914600 - 0.004817 * T - 0.000014 * T2) * sin(dr * M);
    DL += (0.019993 - 0.000101 * T) * sin(dr * 2 * M);
    DL += 0.000290 * sin(dr * 3 * M);
    double L = L0 + DL;
    L = L - 360 * (int)(L / 360);
    return L;
}

static double NewMoon(int k) {
    double T = (double)k / 1236.85;
    double T2 = T * T;
    double T3 = T2 * T;
    double dr = M_PI / 180;
    double Jd1 = 2415020.75933 + 29.53058868 * k + 0.0001178 * T2 - 0.000000155 * T3;
    Jd1 += 0.00033 * sin((166.56 + 132.87 * T - 0.009173 * T2) * dr);
    double M = 359.2242 + 29.10535608 * k - 0.0000333 * T2 - 0.00000347 * T3;
    double Mpr = 306.0253 + 385.81691806 * k + 0.0107306 * T2 + 0.00001236 * T3;
    double F = 21.2964 + 390.67050646 * k - 0.0016528 * T2 - 0.00000239 * T3;
    double C1 = (0.1734 - 0.000393 * T) * sin(M * dr) + 0.0021 * sin(2 * dr * M);
    C1 -= 0.4068 * sin(Mpr * dr) + 0.0161 * sin(2 * dr * Mpr);
    C1 -= 0.0004 * sin(3 * dr * Mpr);
    C1 += 0.0104 * sin(2 * dr * F) - 0.0051 * sin((M + Mpr) * dr);
    C1 -= 0.0074 * sin((M - Mpr) * dr) + 0.0004 * sin((2 * F + M) * dr);
    C1 -= 0.0004 * sin((2 * F - M) * dr) - 0.0006 * sin((2 * F + Mpr) * dr);
    C1 += 0.0010 * sin((2 * F - Mpr) * dr) + 0.0005 * sin((M + 2 * Mpr) * dr);
    double delta_T;
    if (T < -11) {
        delta_T = 0.001 + 0.000839 * T + 0.0002261 * T2 - 0.00000845 * T3 - 0.000000081 * T * T3;
    } else {
        delta_T = -0.000278 + 0.000265 * T + 0.000262 * T2;
    }
    double JdNew = Jd1 + C1 - delta_T;
    return JdNew;
}

static int GetSunLongitude(int dayNumber, int timeZone) {
    return (int)(SunLongitude(dayNumber - 0.5 - timeZone / 24.0) / 30);
}

static int GetNewMoonDay(int k, int timeZone) {
    return (int)(NewMoon(k) + 0.5 + timeZone / 24.0);
}

static int jdFromDate(int dd, int mm, int yy) {
    int a = (int)((14 - mm) / 12);
    int y = yy + 4800 - a;
    int m = mm + 12 * a - 3;
    int jd = dd + (int)((153 * m + 2) / 5) + 365 * y + (int)(y / 4) - (int)(y / 100) + (int)(y / 400) - 32045;
    if (jd < 2299161) {
        jd = dd + (int)((153 * m + 2) / 5) + 365 * y + (int)(y / 4) - 32083;
    }
    return jd;
}

static int getLunarMonth11(int yy, int timeZone) {
    int off = jdFromDate(31, 12, yy) - 2415021;
    int k = (int)(off / 29.530588853);
    int nm = GetNewMoonDay(k, timeZone);
    int sunLong = GetSunLongitude(nm, timeZone);
    if (sunLong >= 9) k--;
    return GetNewMoonDay(k, timeZone);
}

static int getLeapMonthOffset(int a11, int timeZone) {
    int k = (int)((a11 - 2415021.076998695) / 29.530588853 + 0.5);
    int last = 0;
    int i = 1;
    int arc = GetSunLongitude(GetNewMoonDay(k + i, timeZone), timeZone);
    do {
        last = arc;
        i++;
        arc = GetSunLongitude(GetNewMoonDay(k + i, timeZone), timeZone);
    } while (arc != last && i < 14);
    return i - 1;
}

typedef struct {
    int day;
    int month;
    int year;
    int leap;
    int jd;
} LunarDate;

static LunarDate solar2Lunar(int dd, int mm, int yy, int timeZone) {
    LunarDate result = {0};
    int dayNumber = jdFromDate(dd, mm, yy);
    int k = (int)((dayNumber - 2415021.076998695) / 29.530588853);
    int monthStart = GetNewMoonDay(k + 1, timeZone);
    if (monthStart > dayNumber) {
        monthStart = GetNewMoonDay(k, timeZone);
    }
    int a11 = getLunarMonth11(yy, timeZone);
    int b11 = a11;
    int lunarYear;
    if (a11 >= monthStart) {
        lunarYear = yy;
        a11 = getLunarMonth11(yy - 1, timeZone);
    } else {
        lunarYear = yy + 1;
        b11 = getLunarMonth11(yy + 1, timeZone);
    }
    result.day = dayNumber - monthStart + 1;
    int diff = (int)((monthStart - a11) / 29);
    result.leap = 0;
    result.month = diff + 11;
    if (b11 - a11 > 365) {
        int leapMonthDiff = getLeapMonthOffset(a11, timeZone);
        if (diff >= leapMonthDiff) {
            result.month = diff + 10;
            if (diff == leapMonthDiff) result.leap = 1;
        }
    }
    if (result.month > 12) result.month -= 12;
    if (result.month >= 11 && diff < 4) lunarYear -= 1;
    result.year = lunarYear;
    result.jd = dayNumber;
    return result;
}

// ============================================================

static const char *CAN[]  = {"Giáp","Ất","Bính","Đinh","Mậu","Kỷ","Canh","Tân","Nhâm","Quý"};
static const char *CHI[]  = {"Tý","Sửu","Dần","Mão","Thìn","Tỵ","Ngọ","Mùi","Thân","Dậu","Tuất","Hợi"};

void lunar_init(void) {
    ESP_LOGI(TAG, "Lunar module initialized (Ho Ngoc Duc algorithm).");
}

void lunar_get_strings(int solar_day, int solar_month, int solar_year, 
                       char *out_year, size_t year_len,
                       char *out_date, size_t date_len,
                       char *out_detail, size_t detail_len) {
    LunarDate ld = solar2Lunar(solar_day, solar_month, solar_year, 7); // UTC+7

    // Can Chi năm
    int year_can = (ld.year + 6) % 10;
    int year_chi = (ld.year + 8) % 12;

    // Can Chi ngày: dựa trên Julian Day Number
    // JDN % 10 → Thiên Can, JDN % 12 → Địa Chi (offset chuẩn)
    int day_can = (ld.jd + 9) % 10;
    int day_chi = (ld.jd + 1) % 12;

    // Can Chi tháng: Thiên Can tháng phụ thuộc Can năm + tháng âm
    // Công thức: (năm_âm * 12 + tháng_âm + 3) % 10
    int month_can = (ld.year * 12 + ld.month + 3) % 10;
    int month_chi = (ld.month + 1) % 12;

    snprintf(out_year, year_len, "%s %s    %d", CAN[year_can], CHI[year_chi], solar_year);
    snprintf(out_date, date_len, "%02d / %02d%s", ld.day, ld.month, ld.leap ? " Nhuận" : "");
    snprintf(out_detail, detail_len, "Ngày:  %s %s\nTháng: %s %s", CAN[day_can], CHI[day_chi], CAN[month_can], CHI[month_chi]);
}
