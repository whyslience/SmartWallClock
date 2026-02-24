#ifndef LUNAR_H
#define LUNAR_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Initialize the lunar module (logging only).
void lunar_init(void);

// Convert a solar date to formatted lunar strings.
void lunar_get_strings(int solar_day, int solar_month, int solar_year, 
                       char *out_year, size_t year_len,
                       char *out_date, size_t date_len,
                       char *out_detail, size_t detail_len);

#ifdef __cplusplus
}
#endif

#endif // LUNAR_H
