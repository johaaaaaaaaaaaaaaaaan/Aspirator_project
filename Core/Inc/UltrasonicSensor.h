#include "main.h"

#ifndef INC_ULTRASONICSENSOR_H_
#define INC_ULTRASONICSENSOR_H_

#define DISTANCE_COEFFICIENT 0.17f // coef qui convertit les ticks du timer en mm

typedef struct {
	TIM_HandleTypeDef *timer;

	GPIO_TypeDef *port_trigger_back;
	uint16_t pin_trigger_back;
	GPIO_TypeDef *port_echo_back;
	uint16_t pin_echo_back;
	uint32_t distance_back;

	GPIO_TypeDef *port_trigger_bottom;
	uint16_t pin_trigger_bottom;
	GPIO_TypeDef *port_echo_bottom;
	uint16_t pin_echo_bottom;
	uint32_t distance_bottom;


	uint32_t distance_left;
	uint32_t distance_right;
} UltrasonicSensorsHandler;

// Contient toutes les données des capteurs ultrasons
extern UltrasonicSensorsHandler ultrasonic_sensors;

// Sélection des capteurs, à combiner avec | (ex. ULTRASONIC_BACK | ULTRASONIC_LEFT)
#define ULTRASONIC_BACK   (1 << 0)
#define ULTRASONIC_BOTTOM (1 << 1)
#define ULTRASONIC_LEFT   (1 << 2)
#define ULTRASONIC_RIGHT  (1 << 3)
#define ULTRASONIC_ALL    (ULTRASONIC_BACK | ULTRASONIC_BOTTOM | ULTRASONIC_LEFT | ULTRASONIC_RIGHT)




void ultrasonic_sensor_init();
/*
 * Initialise les ultrasons
 */

void ultrasonic_sensor_mesure_all();
/*
 * Effectue toutes les mesures des 4 capteurs
 */

void ultrasonic_multi_sensor(uint8_t sensors);
/*
 * Effectue à chaque exécution la mesure du capteur suivant
 * parmi ceux sélectionnés dans sensors
 */

#endif /* INC_ULTRASONICSENSOR_H_ */
