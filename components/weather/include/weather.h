#ifndef WEATHER_H
#define WEATHER_H

#ifdef __cplusplus
extern "C" {
#endif

// Initialize weather fetcher. Starts a background task that
// fetches weather every 30 minutes and updates UI via ui_set_weather().
void weather_init(void);

#ifdef __cplusplus
}
#endif

#endif // WEATHER_H
