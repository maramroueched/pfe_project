#ifndef FAULT_CODES_H
#define FAULT_CODES_H

/* Fault code format: 0xAABB where AA = domain, BB = code */
#define FAULT_DOMAIN_BCM    0x01
#define FAULT_DOMAIN_COMM   0x02
#define FAULT_DOMAIN_POWER  0x03
/* Scheduler domain */
#define FAULT_DOMAIN_SCHED  0x04
/* ACM domain */
#define FAULT_DOMAIN_ACM    0x05
/* SEAT domain */
#define FAULT_DOMAIN_SEAT   0x06
/* CAN / vehicle-bus domain */
#define FAULT_DOMAIN_CAN    0x07

/* Example fault codes */
#define FAULT_RAIN_SENSOR_STUCK   ((FAULT_DOMAIN_BCM << 8) | 0x01)
#define FAULT_SERVO_UNREACHABLE   ((FAULT_DOMAIN_BCM << 8) | 0x02)
#define FAULT_HEADLIGHT_BUTTON    ((FAULT_DOMAIN_BCM << 8) | 0x03)
#define FAULT_BCM_INIT_FAIL       ((FAULT_DOMAIN_BCM << 8) | 0x04)
#define FAULT_UART_TIMEOUT        ((FAULT_DOMAIN_COMM << 8) | 0x01)
#define FAULT_DATABUS_INIT_FAIL   ((FAULT_DOMAIN_COMM << 8) | 0x02)

/* Power / Watchdog Manager (WdgM) faults */
#define FAULT_WATCHDOG_TASK_STALL ((FAULT_DOMAIN_POWER << 8) | 0x01)

/* Scheduler faults */
#define FAULT_SCHEDULER_ADMISSION_FAIL ((FAULT_DOMAIN_SCHED << 8) | 0x01)
#define FAULT_SCHED_DEADLINE_MISS      ((FAULT_DOMAIN_SCHED << 8) | 0x02)

/* ACM faults */
#define FAULT_ACM_SENSOR_TIMEOUT    ((FAULT_DOMAIN_ACM << 8) | 0x01)
#define FAULT_ACM_MPU6050_FAIL      ((FAULT_DOMAIN_ACM << 8) | 0x02)
#define FAULT_ACM_MUTEX_TIMEOUT     ((FAULT_DOMAIN_ACM << 8) | 0x03)
#define FAULT_ACM_TASK_CREATE_FAIL  ((FAULT_DOMAIN_ACM << 8) | 0x04)

/* SEAT faults */
#define FAULT_SEAT_SERVO_FAIL       ((FAULT_DOMAIN_SEAT << 8) | 0x01)
#define FAULT_SEAT_ADC_FAIL         ((FAULT_DOMAIN_SEAT << 8) | 0x02)
#define FAULT_SEAT_FLASH_FAIL       ((FAULT_DOMAIN_SEAT << 8) | 0x03)
#define FAULT_SEAT_TASK_CREATE_FAIL ((FAULT_DOMAIN_SEAT << 8) | 0x04)

/* CAN / vehicle-bus faults */
#define FAULT_CAN_INIT_FAILED       ((FAULT_DOMAIN_CAN << 8) | 0x01)
#define FAULT_CAN_QUEUE_ERROR       ((FAULT_DOMAIN_CAN << 8) | 0x02)
#define FAULT_CAN_RX_OVERFLOW       ((FAULT_DOMAIN_CAN << 8) | 0x03)
#define FAULT_CAN_BUS_SILENT        ((FAULT_DOMAIN_CAN << 8) | 0x04)

/* VSS domain */
#define FAULT_DOMAIN_VSS    0x08

/* VSS / vehicle speed sensor faults */
#define FAULT_VSS_SENSOR_OPEN       ((FAULT_DOMAIN_VSS << 8) | 0x01)  /* Capteur ouvert (ADC < seuil bas)  */
#define FAULT_VSS_SENSOR_SHORT      ((FAULT_DOMAIN_VSS << 8) | 0x02)  /* Court-circuit (ADC > seuil haut) */
#define FAULT_VSS_JUMP_DETECTED     ((FAULT_DOMAIN_VSS << 8) | 0x03)  /* Variation > 30 km/h en 20 ms     */
#define FAULT_VSS_TASK_CREATE_FAIL  ((FAULT_DOMAIN_VSS << 8) | 0x04)  /* Echec création tâche             */

/* ECS domain — Environmental & Comfort System */
#define FAULT_DOMAIN_ECS    0x09

#define FAULT_ECS_SENSOR_TIMEOUT    ((FAULT_DOMAIN_ECS << 8) | 0x01)  /* Timeout I2C BME280               */
#define FAULT_ECS_BME280_FAIL       ((FAULT_DOMAIN_ECS << 8) | 0x02)  /* BME280 absent ou init échouée      */
#define FAULT_ECS_TASK_CREATE_FAIL  ((FAULT_DOMAIN_ECS << 8) | 0x03)  /* Echec création tâche             */

typedef enum {
    FAULT_SEVERITY_INFO = 0,
    FAULT_SEVERITY_WARNING = 1,
    FAULT_SEVERITY_CRITICAL = 2,
    FAULT_SEVERITY_FATAL = 3
} fault_severity_t;

#endif /* FAULT_CODES_H */
