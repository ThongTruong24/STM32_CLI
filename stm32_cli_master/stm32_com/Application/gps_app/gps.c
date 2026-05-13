#include "gps.h"
#include <string.h>
#include "ringbuffer.h"

#define GPS_APP_RX_BUFFER_SIZE 256U
#define GPS_APP_LINE_SIZE GPS_APP_LAST_SENTENCE_SIZE

static uint8_t g_rx_storage[GPS_APP_RX_BUFFER_SIZE];
static ringbuffer_t g_rx_buffer;
static char g_line[GPS_APP_LINE_SIZE];
static uint8_t g_line_len;
static uint8_t g_rx_overflow;
static gps_app_status_t g_status;

static uint8_t ascii_to_nibble(char c, uint8_t *value)
{
    if ((c >= '0') && (c <= '9')) {
        *value = (uint8_t)(c - '0');
        return 1;
    }

    if ((c >= 'a') && (c <= 'f')) {
        *value = (uint8_t)(c - 'a' + 10);
        return 1;
    }

    if ((c >= 'A') && (c <= 'F')) {
        *value = (uint8_t)(c - 'A' + 10);
        return 1;
    }

    return 0;
}

static uint8_t sentence_is_type(const char *field, const char *type)
{
    if ((field == 0) || (type == 0) || (strlen(field) < 5U)) {
        return 0;
    }

    return (strcmp(&field[2], type) == 0) ? 1U : 0U;
}

static void copy_field(char *dst, uint8_t dst_size, const char *src)
{
    if ((dst == 0) || (dst_size == 0U)) {
        return;
    }

    if (src == 0) {
        dst[0] = '\0';
        return;
    }

    strncpy(dst, src, dst_size - 1U);
    dst[dst_size - 1U] = '\0';
}

static uint8_t field_has_text(const char *field)
{
    return ((field != 0) && (field[0] != '\0')) ? 1U : 0U;
}

static uint8_t parse_u8_field(const char *field)
{
    uint8_t value = 0;

    if (field == 0) {
        return 0;
    }

    while ((*field >= '0') && (*field <= '9')) {
        value = (uint8_t)((value * 10U) + (uint8_t)(*field - '0'));
        field++;
    }

    return value;
}

static uint8_t parse_coord_e7(const char *field, char hemisphere, uint8_t degree_digits,
                              int32_t *coord_e7)
{
    uint32_t degrees = 0;
    uint32_t minutes = 0;
    uint32_t fraction = 0;
    uint32_t scale = 1000000UL;
    uint32_t total_minutes_e7;
    uint32_t value_e7;
    uint8_t i;

    if ((field == 0) || (coord_e7 == 0) || (field[0] == '\0')) {
        return 0;
    }

    for (i = 0; i < degree_digits; i++) {
        if ((field[i] < '0') || (field[i] > '9')) {
            return 0;
        }

        degrees = (degrees * 10UL) + (uint32_t)(field[i] - '0');
    }

    field += degree_digits;

    if ((*field < '0') || (*field > '9')) {
        return 0;
    }

    while ((*field >= '0') && (*field <= '9')) {
        minutes = (minutes * 10UL) + (uint32_t)(*field - '0');
        field++;
    }

    if (minutes >= 60UL) {
        return 0;
    }

    if (*field == '.') {
        field++;

        while ((*field >= '0') && (*field <= '9') && (scale > 0UL)) {
            fraction += (uint32_t)(*field - '0') * scale;
            scale /= 10UL;
            field++;
        }
    }

    if ((hemisphere != 'N') && (hemisphere != 'S') &&
        (hemisphere != 'E') && (hemisphere != 'W')) {
        return 0;
    }

    total_minutes_e7 = (minutes * 10000000UL) + fraction;
    value_e7 = (degrees * 10000000UL) + ((total_minutes_e7 + 30UL) / 60UL);

    if ((hemisphere == 'S') || (hemisphere == 'W')) {
        *coord_e7 = -(int32_t)value_e7;
    } else {
        *coord_e7 = (int32_t)value_e7;
    }

    return 1;
}

static void update_position(char **fields, uint8_t field_count, uint8_t lat_index,
                            uint8_t ns_index, uint8_t lon_index, uint8_t ew_index)
{
    int32_t lat_e7;
    int32_t lon_e7;

    if ((field_count <= ew_index) ||
        (field_has_text(fields[lat_index]) == 0U) ||
        (field_has_text(fields[ns_index]) == 0U) ||
        (field_has_text(fields[lon_index]) == 0U) ||
        (field_has_text(fields[ew_index]) == 0U)) {
        g_status.position_valid = 0;
        return;
    }

    if ((parse_coord_e7(fields[lat_index], fields[ns_index][0], 2U, &lat_e7) == 0U) ||
        (parse_coord_e7(fields[lon_index], fields[ew_index][0], 3U, &lon_e7) == 0U)) {
        g_status.position_valid = 0;
        return;
    }

    g_status.latitude_e7 = lat_e7;
    g_status.longitude_e7 = lon_e7;
    g_status.ns = fields[ns_index][0];
    g_status.ew = fields[ew_index][0];
    copy_field(g_status.latitude_raw, sizeof(g_status.latitude_raw), fields[lat_index]);
    copy_field(g_status.longitude_raw, sizeof(g_status.longitude_raw), fields[lon_index]);
    g_status.position_valid = 1;
}

static uint8_t nmea_checksum_valid(const char *sentence, char **checksum)
{
    uint8_t calculated = 0;
    uint8_t high;
    uint8_t low;
    const char *cursor;

    if ((sentence == 0) || (sentence[0] != '$') || (checksum == 0)) {
        return 0;
    }

    *checksum = strchr(sentence, '*');

    if (*checksum == 0) {
        return 1;
    }

    if (((*checksum)[1] == '\0') || ((*checksum)[2] == '\0')) {
        return 0;
    }

    cursor = &sentence[1];

    while ((cursor < *checksum) && (*cursor != '\0')) {
        calculated ^= (uint8_t)*cursor;
        cursor++;
    }

    if ((ascii_to_nibble((*checksum)[1], &high) == 0U) ||
        (ascii_to_nibble((*checksum)[2], &low) == 0U)) {
        return 0;
    }

    return (calculated == (uint8_t)((high << 4) | low)) ? 1U : 0U;
}

static uint8_t split_fields(char *body, char **fields, uint8_t max_fields)
{
    uint8_t field_count = 0;
    char *cursor = body;

    if ((body == 0) || (fields == 0) || (max_fields == 0U)) {
        return 0;
    }

    fields[field_count++] = cursor;

    while (*cursor != '\0') {
        if (*cursor == ',') {
            *cursor = '\0';

            if (field_count < max_fields) {
                fields[field_count++] = cursor + 1;
            }
        }

        cursor++;
    }

    return field_count;
}

static void parse_rmc(char **fields, uint8_t field_count)
{
    if (field_count > 1U) {
        copy_field(g_status.utc_time, sizeof(g_status.utc_time), fields[1]);
    }

    if (field_count > 2U) {
        g_status.rmc_status = fields[2][0];
        g_status.fix_valid = (fields[2][0] == 'A') ? 1U : 0U;
    }

    update_position(fields, field_count, 3U, 4U, 5U, 6U);

    if (field_count > 7U) {
        copy_field(g_status.speed_knots, sizeof(g_status.speed_knots), fields[7]);
    }

    if (field_count > 8U) {
        copy_field(g_status.course_deg, sizeof(g_status.course_deg), fields[8]);
    }

    if (field_count > 9U) {
        copy_field(g_status.date, sizeof(g_status.date), fields[9]);
    }

    if (field_count > 12U) {
        g_status.mode = fields[12][0];
    }
}

static void parse_gga(char **fields, uint8_t field_count)
{
    if (field_count > 1U) {
        copy_field(g_status.utc_time, sizeof(g_status.utc_time), fields[1]);
    }

    update_position(fields, field_count, 2U, 3U, 4U, 5U);

    if (field_count > 6U) {
        g_status.fix_quality = parse_u8_field(fields[6]);
        g_status.fix_valid = (fields[6][0] > '0') ? 1U : 0U;
    }

    if (field_count > 7U) {
        g_status.satellites = parse_u8_field(fields[7]);
    }

    if (field_count > 8U) {
        copy_field(g_status.hdop, sizeof(g_status.hdop), fields[8]);
    }

    if (field_count > 9U) {
        copy_field(g_status.altitude_m, sizeof(g_status.altitude_m), fields[9]);
    }
}

static void parse_gll(char **fields, uint8_t field_count)
{
    update_position(fields, field_count, 1U, 2U, 3U, 4U);

    if (field_count > 5U) {
        copy_field(g_status.utc_time, sizeof(g_status.utc_time), fields[5]);
    }

    if (field_count > 6U) {
        g_status.rmc_status = fields[6][0];
        g_status.fix_valid = (fields[6][0] == 'A') ? 1U : 0U;
    }

    if (field_count > 7U) {
        g_status.mode = fields[7][0];
    }
}

static void parse_gsa(char **fields, uint8_t field_count)
{
    if (field_count > 2U) {
        g_status.fix_type = parse_u8_field(fields[2]);
    }

    if (field_count > 16U) {
        copy_field(g_status.hdop, sizeof(g_status.hdop), fields[16]);
    }
}

static void parse_gsv(char **fields, uint8_t field_count)
{
    if (field_count > 3U) {
        g_status.satellites_in_view = parse_u8_field(fields[3]);
    }
}

static void parse_vtg(char **fields, uint8_t field_count)
{
    if (field_count > 1U) {
        copy_field(g_status.course_deg, sizeof(g_status.course_deg), fields[1]);
    }

    if (field_count > 5U) {
        copy_field(g_status.speed_knots, sizeof(g_status.speed_knots), fields[5]);
    }

    if (field_count > 9U) {
        g_status.mode = fields[9][0];
    }
}

static void parse_sentence(char *sentence)
{
    char *fields[20];
    uint8_t field_count = 0;
    char *checksum;

    if ((sentence == 0) || (sentence[0] != '$')) {
        g_status.parse_errors++;
        return;
    }

    if (nmea_checksum_valid(sentence, &checksum) == 0U) {
        g_status.parse_errors++;
        return;
    }

    if (checksum != 0) {
        *checksum = '\0';
    }

    field_count = split_fields(&sentence[1], fields, 20U);

    if (field_count == 0U) {
        g_status.parse_errors++;
        return;
    }

    if (sentence_is_type(fields[0], "RMC") != 0U) {
        parse_rmc(fields, field_count);
    } else if (sentence_is_type(fields[0], "GGA") != 0U) {
        parse_gga(fields, field_count);
    } else if (sentence_is_type(fields[0], "GLL") != 0U) {
        parse_gll(fields, field_count);
    } else if (sentence_is_type(fields[0], "GSA") != 0U) {
        parse_gsa(fields, field_count);
    } else if (sentence_is_type(fields[0], "GSV") != 0U) {
        parse_gsv(fields, field_count);
    } else if (sentence_is_type(fields[0], "VTG") != 0U) {
        parse_vtg(fields, field_count);
    }
}

static void commit_line(void)
{
    char parse_copy[GPS_APP_LINE_SIZE];

    if (g_line_len == 0U) {
        return;
    }

    g_line[g_line_len] = '\0';
    strncpy(g_status.last_sentence, g_line, sizeof(g_status.last_sentence) - 1U);
    g_status.last_sentence[sizeof(g_status.last_sentence) - 1U] = '\0';

    strncpy(parse_copy, g_line, sizeof(parse_copy) - 1U);
    parse_copy[sizeof(parse_copy) - 1U] = '\0';

    g_status.sentences++;
    parse_sentence(parse_copy);
    g_line_len = 0;
}

void gps_app_init(void)
{
    memset(&g_status, 0, sizeof(g_status));
    g_line_len = 0;
    g_rx_overflow = 0;
    ringbuffer_init(&g_rx_buffer, g_rx_storage, sizeof(g_rx_storage));
}

void gps_app_update(void)
{
    uint8_t byte;

    if (g_rx_overflow != 0U) {
        g_rx_overflow = 0;
        g_status.overflow_count++;
    }

    while (ringbuffer_pop(&g_rx_buffer, &byte) != 0U) {
        if (byte == '$') {
            commit_line();
            g_line[g_line_len++] = (char)byte;
        } else if ((byte == '\r') || (byte == '\n') || (byte == ' ') || (byte == '\t')) {
            commit_line();
        } else if (g_line_len == 0U) {
            /* Ignore noise until the next NMEA sentence start. */
        } else if (g_line_len < (GPS_APP_LINE_SIZE - 1U)) {
            g_line[g_line_len++] = (char)byte;
        } else {
            g_line_len = 0;
            g_status.overflow_count++;
        }
    }
}

void gps_app_rx_byte(uint8_t byte)
{
    g_status.rx_bytes++;

    if (ringbuffer_push(&g_rx_buffer, byte) == 0U) {
        g_rx_overflow = 1;
    }
}

void gps_app_get_status(gps_app_status_t *status)
{
    if (status != 0) {
        memcpy(status, &g_status, sizeof(*status));
    }
}
