#ifndef SENSOR_H
#define SENSOR_H

float hcsr04_read_distance_cm(void);
void distance_task(void *pvParameters);

void sensor_init(void);

#endif // SENSOR_H