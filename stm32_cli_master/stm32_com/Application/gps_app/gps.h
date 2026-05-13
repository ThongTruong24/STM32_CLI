#ifndef GPS_H
#define GPS_H

#include <stdint.h>

#define GPS_APP_LAST_SENTENCE_SIZE 96U
#define GPS_APP_FIELD_SIZE 16U

typedef struct {
    uint32_t rx_bytes;
    uint32_t sentences;
    uint32_t parse_errors;
    uint32_t overflow_count;
    uint8_t fix_valid;
    uint8_t position_valid;
    uint8_t fix_quality;
    uint8_t fix_type;
    uint8_t satellites;
    uint8_t satellites_in_view;
    int32_t latitude_e7;
    int32_t longitude_e7;
    char rmc_status;
    char mode;
    char ns;
    char ew;
    char utc_time[GPS_APP_FIELD_SIZE];
    char date[GPS_APP_FIELD_SIZE];
    char latitude_raw[GPS_APP_FIELD_SIZE];
    char longitude_raw[GPS_APP_FIELD_SIZE];
    char hdop[GPS_APP_FIELD_SIZE];
    char altitude_m[GPS_APP_FIELD_SIZE];
    char speed_knots[GPS_APP_FIELD_SIZE];
    char course_deg[GPS_APP_FIELD_SIZE];
    char last_sentence[GPS_APP_LAST_SENTENCE_SIZE];
} gps_app_status_t;

void gps_app_init(void);
void gps_app_update(void);
void gps_app_rx_byte(uint8_t byte);
void gps_app_get_status(gps_app_status_t *status);

#endif
