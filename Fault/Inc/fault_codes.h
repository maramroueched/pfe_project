#ifndef FAULT_CODES_H
#define FAULT_CODES_H

/* Fault code format: 0xAABB where AA = domain, BB = code */
#define FAULT_DOMAIN_BCM    0x01
#define FAULT_DOMAIN_COMM   0x02
#define FAULT_DOMAIN_POWER  0x03
/* Scheduler domain */
#define FAULT_DOMAIN_SCHED  0x04

/* Example fault codes */
#define FAULT_RAIN_SENSOR_STUCK   ((FAULT_DOMAIN_BCM << 8) | 0x01)
#define FAULT_SERVO_UNREACHABLE   ((FAULT_DOMAIN_BCM << 8) | 0x02)
#define FAULT_HEADLIGHT_BUTTON    ((FAULT_DOMAIN_BCM << 8) | 0x03)
#define FAULT_UART_TIMEOUT        ((FAULT_DOMAIN_COMM << 8) | 0x01)

/* Scheduler faults */
#define FAULT_SCHEDULER_ADMISSION_FAIL ((FAULT_DOMAIN_SCHED << 8) | 0x01)
#define FAULT_SCHED_DEADLINE_MISS      ((FAULT_DOMAIN_SCHED << 8) | 0x02)

typedef enum {
    FAULT_SEVERITY_INFO = 0,
    FAULT_SEVERITY_WARNING = 1,
    FAULT_SEVERITY_CRITICAL = 2,
    FAULT_SEVERITY_FATAL = 3
} fault_severity_t;

#endif /* FAULT_CODES_H */
