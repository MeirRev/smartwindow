/* config.h - Smart Window default settings, shared by all source files.
 * These are the built-in defaults (FR-19).
 * /etc/smartwindow.conf can override them at startup (FR-18). */
#ifndef CONFIG_H
#define CONFIG_H

/* Winter mode (FR-02, FR-03), degrees C */
#define WINTER_OPEN_C       19.0   /* open when outdoor >= this  */
#define WINTER_CLOSE_C      17.0   /* close when outdoor <= this */

/* Summer mode (FR-04, FR-05), degrees C */
#define SUMMER_DIFF_C        2.0   /* open/close margin vs indoor */


/* Window movement (FR-13): never less than 3 s */
#define MOVE_TIME_S          3
/* Servo: pulse length in ns. To be measured on the window */
#define SERVO_PWM_PATH      "/sys/class/pwm/pwmchip0"
#define SERVO_CLOSED_NS     1000000
#define SERVO_OPEN_NS       2000000
#define SERVO_MIN_NS         500000   /* servo limits, from the datasheet */
#define SERVO_MAX_NS        2500000

/* Rain (FR-07, FR-08) */
#define RAIN_CONFIRM_S       5
#define RAIN_STOP_S         60

/* Temperature sensors (FR-16) */
#define TEMP_READ_S          5
#define MAX_FAILURES         3
#define INDOOR_SENSOR_PATH  "/sys/bus/iio/devices/iio:device0/in_temp_input"
#define OUTDOOR_SENSOR_PATH "/sys/bus/w1/devices/28-000000d8764d/w1_slave"

/* Config file */
#define CONFIG_PATH         "/etc/smartwindow.conf"

/* The saved state: mode, close-on-rain, window (FR-15) */
#define STATE_PATH          "/etc/smartwindow.state"

/* All runtime settings in one place */
struct config {

    int  temp_read_s;
    int  max_failures;
    char indoor_sensor[128];
    char outdoor_sensor[128];
    char state_file[128];   /* where the state is saved (FR-15) */

    int  rain_confirm_s;    /* wet this long = rain (FR-07) */
    int  rain_stop_s;       /* dry this long = rain stopped (FR-08) */

    int  move_time_s;
     /* Folder that controls the motor: /sys/class/pwm/pwmchip0 on the board.
     * On the VM there is no motor, so the tests put another folder here. */
    char servo_pwm[128];
    int  servo_closed_ns;   /* pulse length when closed (0 deg) */
    int  servo_open_ns;     /* pulse length when open (90 deg) */
    int  servo_min_ns;      /* never send a pulse shorter than this */
    int  servo_max_ns;      /* never send a pulse longer than this */

    double winter_open_c;
    double winter_close_c;
    double summer_diff_c;
};

/* Fill cfg with defaults, then override from the file at path (FR-18, FR-19) */
void load_config(const char *path, struct config *cfg);

#endif /* CONFIG_H */