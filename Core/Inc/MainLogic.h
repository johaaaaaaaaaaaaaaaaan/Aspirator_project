#include "main.h"

#ifndef INC_MAINLOGIC_H_
#define INC_MAINLOGIC_H_

#include <stdbool.h>

// Étapes de l'initialisation
typedef enum {
	CRABBING,
	ALIGN,
} InitStep;

// Étapes de la montée de marche
typedef enum {
	CLIMB,
	SLIDE,
	CLIMB_B,
	SLIDE_B
} ClimbStep;

// Étapes du nétoyage de marche
typedef enum {
	INIT,
	SWIPE,
	ADVANCE,
	END
} StairStep;

enum {
	FLAT_END,
	CLIMB_END,
	NOTHING_END
};

//Étapes de gestion de palier 
typedef enum {
	CHOOSE_SIDE,
	MOVE_AWAY,
	PREPARE
}FlatStep;


typedef struct {
	InitStep init;
	ClimbStep climb;
	StairStep stair;
	FlatStep flat;

} RobotState;

// Contient l'état courant du robot
extern RobotState State;

//Valeurs de distances des capteurs
extern float d_front;
extern float d_bot;
extern float d_left;
extern float d_right;

void select_sensors(uint8_t sensors);
/*
 * Choisit les capteurs ultrasons mesurés en continu (ULTRASONIC_FRONT | ULTRASONIC_LEFT...)
 * et attend une mesure fraîche de chacun (bloquant, environ 80 ms par capteur)
 */

bool climb();
/*
 * Exécute une étape de la montée de marche
 * Renvoie true quand la marche est montée
 */

bool init();
/*
 * Exécute une étape de l'alignement avec le mur
 * Renvoie true quand le robot est arrivé devant la marche
 */

int stair();
/*
 * TODO
 */
bool flat();
/*
 * TODO
 */
#endif /* INC_MAINLOGIC_H_ */


