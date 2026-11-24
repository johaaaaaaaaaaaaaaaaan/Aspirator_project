#include "UltrasonicSensor.h"

UltrasonicSensorsHandler ultrasonic_sensors;

// Indices des ultrasons
#define ULTRASONIC_INDEX_FRONT 0
#define ULTRASONIC_INDEX_BOTTOM 1
#define ULTRASONIC_INDEX_LEFT 2
#define ULTRASONIC_INDEX_RIGHT 3
// Dernière mesure effectuée ou en cours
static volatile uint8_t current_mesure = ULTRASONIC_INDEX_RIGHT;

// États possibles des mesures
#define ULTRASONIC_MESURE_WAITING 0
#define ULTRASONIC_MESURE_RECEIVING 1
#define ULTRASONIC_MESURE_ENDED 2
// État de la mesure en cours
static volatile uint8_t mesure_step = ULTRASONIC_MESURE_ENDED;

void ultrasonic_sensor_init(){
	// __next_mesure();
}

void ultrasonic_sensor_mesure_all(){
	while (mesure_step != ULTRASONIC_MESURE_ENDED){
		// Attendre la fin des autres mesures
	}
	current_mesure = ULTRASONIC_INDEX_RIGHT; // On met le compteur au max
	// On fait la mesure (donc pour le premier capteur car le compteur est au max)
	ultrasonic_sensor_next_mesure();

	// On attend d'avoir fait tous les capteurs
	while (current_mesure != ULTRASONIC_INDEX_RIGHT){
		ultrasonic_sensor_next_mesure();
	}
}


void ultrasonic_multi_sensor(uint8_t sensors){

	// Ne fait rien si une mesure est déjà en cours
	if (mesure_step != ULTRASONIC_MESURE_ENDED || (sensors & ULTRASONIC_ALL) == 0){
		return;
	}

	// On trouve le capteur suivant pour lequel il
	// faut faire la mesure
	do {
		current_mesure = (current_mesure + 1) % 4;
	} while ((sensors & (1 << current_mesure)) == 0);

	// Le timer démarre dès le trigger : s'il déborde (echo jamais reçu
	// ou jamais terminé), la mesure est abandonnée
	__HAL_TIM_SET_COUNTER(ultrasonic_sensors.timer, 0);
	HAL_TIM_Base_Start_IT(ultrasonic_sensors.timer);

	// Lancement de la mesure pour l'ultrason correspondant
	switch (current_mesure){
	case ULTRASONIC_INDEX_FRONT:
		HAL_GPIO_WritePin(ultrasonic_sensors.port_trigger_front, ultrasonic_sensors.pin_trigger_front, GPIO_PIN_SET);
		mesure_step = ULTRASONIC_MESURE_WAITING;
		HAL_Delay(10);
		HAL_GPIO_WritePin(ultrasonic_sensors.port_trigger_front, ultrasonic_sensors.pin_trigger_front, GPIO_PIN_RESET);
		break;
	case ULTRASONIC_INDEX_BOTTOM:
		HAL_GPIO_WritePin(ultrasonic_sensors.port_trigger_bottom, ultrasonic_sensors.pin_trigger_bottom, GPIO_PIN_SET);
		mesure_step = ULTRASONIC_MESURE_WAITING;
		HAL_Delay(10);
		HAL_GPIO_WritePin(ultrasonic_sensors.port_trigger_bottom, ultrasonic_sensors.pin_trigger_bottom, GPIO_PIN_RESET);
		break;
	case ULTRASONIC_INDEX_LEFT:
		HAL_GPIO_WritePin(ultrasonic_sensors.port_trigger_left, ultrasonic_sensors.pin_trigger_left, GPIO_PIN_SET);
		mesure_step = ULTRASONIC_MESURE_WAITING;
		HAL_Delay(10);
		HAL_GPIO_WritePin(ultrasonic_sensors.port_trigger_left, ultrasonic_sensors.pin_trigger_left, GPIO_PIN_RESET);
		break;
	case ULTRASONIC_INDEX_RIGHT:
		HAL_GPIO_WritePin(ultrasonic_sensors.port_trigger_right, ultrasonic_sensors.pin_trigger_right, GPIO_PIN_SET);
		mesure_step = ULTRASONIC_MESURE_WAITING;
		HAL_Delay(10);
		HAL_GPIO_WritePin(ultrasonic_sensors.port_trigger_right, ultrasonic_sensors.pin_trigger_right, GPIO_PIN_RESET);
		break;
	default:
		break;
	}
}

// ========================== Interruptions ==========================


void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	// Interruption echo
	// On a reçu un retour, on en déduit la distance

	if(GPIO_Pin == ultrasonic_sensors.pin_echo_front && current_mesure == ULTRASONIC_INDEX_FRONT) {
		// Front montant
		// On mesure le temps de la pulsation
		if (HAL_GPIO_ReadPin(ultrasonic_sensors.port_echo_front, ultrasonic_sensors.pin_echo_front) == GPIO_PIN_SET
				&& mesure_step == ULTRASONIC_MESURE_WAITING){
			__HAL_TIM_SET_COUNTER(ultrasonic_sensors.timer, 0);
			mesure_step = ULTRASONIC_MESURE_RECEIVING;
		// Front descendant
		// On déduit du temps de pulsation la distance
		}else if (HAL_GPIO_ReadPin(ultrasonic_sensors.port_echo_front, ultrasonic_sensors.pin_echo_front) == GPIO_PIN_RESET
				&& mesure_step == ULTRASONIC_MESURE_RECEIVING){
			ultrasonic_sensors.distance_front = __HAL_TIM_GET_COUNTER(ultrasonic_sensors.timer) * DISTANCE_COEFFICIENT;
			HAL_TIM_Base_Stop_IT(ultrasonic_sensors.timer);
			mesure_step = ULTRASONIC_MESURE_ENDED;
		}

	}else if(GPIO_Pin == ultrasonic_sensors.pin_echo_bottom && current_mesure == ULTRASONIC_INDEX_BOTTOM) {
		// Front montant
		if (HAL_GPIO_ReadPin(ultrasonic_sensors.port_echo_bottom, ultrasonic_sensors.pin_echo_bottom) == GPIO_PIN_SET
				&& mesure_step == ULTRASONIC_MESURE_WAITING){
			__HAL_TIM_SET_COUNTER(ultrasonic_sensors.timer, 0);
			mesure_step = ULTRASONIC_MESURE_RECEIVING;
		// Front descendant
		}else if (HAL_GPIO_ReadPin(ultrasonic_sensors.port_echo_bottom, ultrasonic_sensors.pin_echo_bottom) == GPIO_PIN_RESET
				&& mesure_step == ULTRASONIC_MESURE_RECEIVING){
			ultrasonic_sensors.distance_bottom = __HAL_TIM_GET_COUNTER(ultrasonic_sensors.timer) * DISTANCE_COEFFICIENT;
			HAL_TIM_Base_Stop_IT(ultrasonic_sensors.timer);
			mesure_step = ULTRASONIC_MESURE_ENDED;
		}

	}else if(GPIO_Pin == ultrasonic_sensors.pin_echo_left && current_mesure == ULTRASONIC_INDEX_LEFT) {
		// Front montant
		if (HAL_GPIO_ReadPin(ultrasonic_sensors.port_echo_left, ultrasonic_sensors.pin_echo_left) == GPIO_PIN_SET
				&& mesure_step == ULTRASONIC_MESURE_WAITING){
			__HAL_TIM_SET_COUNTER(ultrasonic_sensors.timer, 0);
			mesure_step = ULTRASONIC_MESURE_RECEIVING;
		// Front descendant
		}else if (HAL_GPIO_ReadPin(ultrasonic_sensors.port_echo_left, ultrasonic_sensors.pin_echo_left) == GPIO_PIN_RESET
				&& mesure_step == ULTRASONIC_MESURE_RECEIVING){
			ultrasonic_sensors.distance_left = __HAL_TIM_GET_COUNTER(ultrasonic_sensors.timer) * DISTANCE_COEFFICIENT;
			HAL_TIM_Base_Stop_IT(ultrasonic_sensors.timer);
			mesure_step = ULTRASONIC_MESURE_ENDED;
		}

	}else if(GPIO_Pin == ultrasonic_sensors.pin_echo_right && current_mesure == ULTRASONIC_INDEX_RIGHT) {
		// Front montant
		if (HAL_GPIO_ReadPin(ultrasonic_sensors.port_echo_right, ultrasonic_sensors.pin_echo_right) == GPIO_PIN_SET
				&& mesure_step == ULTRASONIC_MESURE_WAITING){
			__HAL_TIM_SET_COUNTER(ultrasonic_sensors.timer, 0);
			mesure_step = ULTRASONIC_MESURE_RECEIVING;
		// Front descendant
		}else if (HAL_GPIO_ReadPin(ultrasonic_sensors.port_echo_right, ultrasonic_sensors.pin_echo_right) == GPIO_PIN_RESET
				&& mesure_step == ULTRASONIC_MESURE_RECEIVING){
			ultrasonic_sensors.distance_right = __HAL_TIM_GET_COUNTER(ultrasonic_sensors.timer) * DISTANCE_COEFFICIENT;
			HAL_TIM_Base_Stop_IT(ultrasonic_sensors.timer);
			mesure_step = ULTRASONIC_MESURE_ENDED;
		}
	}
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef* htim)
{
	// Interruption Timer 4 overflow

	// On dépasse la valeur max du compteur
	// -> Mesure de distance très éloignée
	// On annule la mesure pour ne pas bloquer les autres capteurs

	if (htim == ultrasonic_sensors.timer){
		HAL_TIM_Base_Stop_IT(ultrasonic_sensors.timer);
		mesure_step = ULTRASONIC_MESURE_ENDED;
	}
}
