#include "MainLogic.h"
#include "Scissors.h"
#include "ServoMotor.h"
#include "Slide.h"
#include "LimitSwitch.h"
#include "UltrasonicSensor.h"

RobotState State = {CRABBING, CLIMB, INIT, CHOOSE_SIDE};

// ========== Variable capteurs de distance ==========

float d_front = 0;
float d_bot = 0;
float d_left = 0;
float d_right = 0;

// Capteurs mesurés en continu, modifiés uniquement par select_sensors()
static uint8_t selected_sensors = ULTRASONIC_LEFT;

void select_sensors(uint8_t sensors)
{
    selected_sensors = sensors;

    // Une mesure par capteur sélectionné, + 1 si une mesure de l'ancienne sélection est encore en cours
    int nb_mesures = 1;
    for (int i = 0; i < 4; i++)
    {
        if (sensors & (1 << i))
        {
            nb_mesures++;
        }
    }

    for (int i = 0; i < nb_mesures; i++)
    {
        ultrasonic_multi_sensor(sensors);
        HAL_Delay(80); // une mesure dure au plus ~65 ms (débordement du timer)
    }
}

// Lance la mesure suivante et met à jour les distances
static void update_distances(void)
{
    ultrasonic_multi_sensor(selected_sensors);
    d_front = ultrasonic_sensors.distance_front;
    d_bot = ultrasonic_sensors.distance_bottom;
    d_left = ultrasonic_sensors.distance_left;
    d_right = ultrasonic_sensors.distance_right;
}


// ========== Variables internes à l'alignement ==========

#define INIT_ROTATE_TIME_MIN 10 // Durée minimale d'une rotation de correction (ms)

// Durée d'une rotation de correction (ms), divisée par 2 à chaque changement de sens
static float init_rotate_time = 100;

// La correction de trajectoire n'est faite qu'un appel sur 6
static int align_counter = 0;

// Sens de la dernière rotation de correction
static enum
{
    ROTATION_RIGHT,
    ROTATION_LEFT
} last_rotation = ROTATION_RIGHT;

// ========== Variable interne au nettoyage de marche ==========

// Sens de déplacment du robot sur la marche
static enum 
{
    SWIPE_RIGHT,
    SWIPE_LEFT
} movement_direction = SWIPE_RIGHT;

bool stair_detected_flag = false; // drapeau pour savoir quand l'escalier est detecté
int number_of_litle_step = 0; // compteur pour savoir combien de petit pas on été fait
int number_of_advance = 0; // compteur pour savoir combien d'avance on été faites avant de détecté l'escalier

// ========== Variable interne à la gestion de palier ==========

// Mur dont le robot s'écarte sur le palier, choisi une seule fois dans CHOOSE_SIDE
static enum
{
    WALL_LEFT,
    WALL_RIGHT
} flat_wall_side = WALL_LEFT;

bool init()
{   
    
    update_distances();
    switch (State.init)
    {
    case CRABBING: // 0 Approche du mur par la gauche
        if (d_left < 80)
        {
            robot_stop();
            State.init = ALIGN;
            select_sensors(ULTRASONIC_FRONT | ULTRASONIC_LEFT); // Devant et gauche pour la phase d'alignement
        }
        else
        {
            robot_left();
        }
        break;

    case ALIGN: // 1 Avance le long du mur jusqu'à la marche
        if (d_front < 50)
        {
            // Arrivé devant la marche
            robot_stop();
            select_sensors(ULTRASONIC_FRONT); //capteur de devant pour la phase de monter de marche
            State.init = CRABBING;
            return true;
        }

        if (align_counter == 5)
        {
            if (d_left < 40)
            {
                // Trop près du mur, on tourne à droite
                robot_stop();
                HAL_Delay(100);
                robot_right(); // TODO pas la bonne fonction : il faut une rotation à droite, pas un déplacement
                HAL_Delay(init_rotate_time);
                if (last_rotation == ROTATION_LEFT && init_rotate_time > INIT_ROTATE_TIME_MIN)
                {
                    init_rotate_time = init_rotate_time / 2;
                }
                last_rotation = ROTATION_RIGHT;
            }
            else if (d_left > 60)
            {
                // Trop loin du mur, on tourne à gauche
                robot_stop();
                HAL_Delay(100);
                robot_left(); // TODO pas la bonne fonction : il faut une rotation à gauche, pas un déplacement
                HAL_Delay(init_rotate_time);
                if (last_rotation == ROTATION_RIGHT && init_rotate_time > INIT_ROTATE_TIME_MIN)
                {
                    init_rotate_time = init_rotate_time / 2;
                }
                last_rotation = ROTATION_LEFT;
            }
        }

        // On repart tout droit (aussi après une correction)
        robot_forward();
        align_counter = (align_counter + 1) % 6;
        break;
    }
    return false;
}

bool climb()
{
    update_distances();
    switch (State.climb)
    {
    case CLIMB: // 0 Monter
        // Étend les ciseaux tant qu'on n'est pas en haut de la marche
        if (d_front <= 100)
        {
            scissors_extend();
        }
        else
        {
            HAL_Delay(3000); // Petit délai, le temps que les roues soient au-dessus de la marche
            scissors_stop();
            State.climb = SLIDE;
        }
        break;

    case SLIDE: // 1 Translater
        // Glissière au max
        if (is_limit_switch_active(LIMIT_SWITCH_SLIDE_OUT))
        {
            slide_stop();
            robot_stop();
            State.climb = CLIMB_B;
        }
        else
        {
            slide_extend();
            robot_forward();
        }
        break;

    case CLIMB_B: // 2 Ranger ciseaux
        // Rétraction ciseaux au max
        if (is_limit_switch_active(LIMIT_SWITCH_SCISSORS))
        {
            scissors_stop();
            State.climb = SLIDE_B;
        }
        else
        {
            scissors_retract();
        }
        break;

    case SLIDE_B: // 3 Ranger glissière
        // Rétraction glissière au max
        if (is_limit_switch_active(LIMIT_SWITCH_SLIDE_IN))
        {
            slide_extend();
            HAL_Delay(500); // petite sécu pour ne pas rester contre le capteur
            slide_stop();
            State.climb = CLIMB; // Prêt pour la marche suivante
            select_sensors(ULTRASONIC_LEFT | ULTRASONIC_RIGHT); //besoin des capteurs droite et gauche pour se situer sur la marche
            return true;
        }
        else
        {
            slide_retract();
        }
        break;
    }
    return false;
}

int stair(){
    update_distances();

    switch(State.stair){
        case INIT: //savoir si on est collé au mur de droite ou de gauche
            if (d_left > d_right){
                movement_direction = SWIPE_LEFT;
                select_sensors(ULTRASONIC_LEFT); //Capteur de gauche uniquement pour détecter le mur
                State.stair = SWIPE;
            }
            else{
                movement_direction = SWIPE_RIGHT;
                select_sensors(ULTRASONIC_RIGHT); //Capteur de droite uniquementpour détecter le mur
                State.stair = SWIPE;
            }
        break;

        case SWIPE:
            // TODO ligne faire tourner l'aspirateur
            if (movement_direction == SWIPE_LEFT) {
                if (d_left < 40){//TODO déterminer la distance d'arret
                    robot_stop();
                    // TODO ligne arreter l'aspirateur
                    if (stair_detected_flag){
                        State.stair = END;
                    }
                    else{
                        movement_direction = SWIPE_RIGHT;
                        select_sensors(ULTRASONIC_FRONT); // Capteur de devant pour détecter la marche
                        State.stair = ADVANCE;
                    }

                }
                else{
                    robot_left();
                }
            }
            else{
                if (d_right < 40){//TODO déterminer la distance d'arret
                    robot_stop();
                    // TODO ligne arreter l'aspirateur
                    if (stair_detected_flag){
                        State.stair = END;
                    }
                    else{
                        movement_direction = SWIPE_LEFT;
                        select_sensors(ULTRASONIC_FRONT); // Capteur de devant pour détecter la marche
                        State.stair = ADVANCE;
                    }


                }
                else{
                    robot_right();
                }
            }

        break;

        case ADVANCE:
            robot_forward();
            HAL_Delay(10); // TODO déterminer le pas de temps d'avance
            robot_stop();
            if (d_front < 40){//TODO déterminer la distance d'arret 
                // si on arrive en face de la marche il reste quand même une bande d'escalier non néttoyé, on la nettoie donc et après on a finis pour cette marche
                stair_detected_flag = true; //Raise un flag pour dire que la marche a été détecté
                number_of_litle_step = 5; // Pour ne pas avoir la 
            }
            
            if (number_of_litle_step == 5){ //TODO déterminer le bon nombre de petit pas
                if (movement_direction == SWIPE_LEFT){
                    select_sensors(ULTRASONIC_LEFT); // Capteur de gauche si on nettoie vers la gauche
                }
                else{
                    select_sensors(ULTRASONIC_RIGHT); // Capteur de droite si on nettoie vers la droite
                }
                State.stair = SWIPE;
                number_of_litle_step = 0;
                number_of_advance += 1;
            }
            else{
                number_of_litle_step += 1;
            }
        break;
        
        case END:
            stair_detected_flag = false;
            if (number_of_advance > 7){ //TODO déterminer le bon nombre of advance
            // Si on a trop fait la partie d'avance cela veut dire qu'on est sur un palier
            number_of_advance = 0;
            State.stair = INIT;
            select_sensors(ULTRASONIC_LEFT | ULTRASONIC_RIGHT);
            return FLAT_END; // TODO, peut être mettre des noms plus pertinents
            }
            number_of_advance = 0;
            select_sensors(ULTRASONIC_FRONT); // Capteur de devant pour la montée de marche
            State.stair = INIT;
            return CLIMB_END;
        break;
    }
    return NOTHING_END;
}

bool flat(){
    update_distances();

    switch (State.flat)
    {
    case CHOOSE_SIDE: // savoir si on est collé au mur de gauche ou de droite
        if (d_left < d_right){
            flat_wall_side = WALL_LEFT;
        }
        else{
            flat_wall_side = WALL_RIGHT;
        }
        State.flat = MOVE_AWAY;
    break;

    case MOVE_AWAY: // s'écarter du mur choisi dans CHOOSE_SIDE
        if (flat_wall_side == WALL_LEFT){
            if (d_left > 60){
                robot_stop();
                State.flat = PREPARE;
            }
            else{
                robot_right();
            }
        }
        else{
            if (d_right > 60){
                robot_stop();
                State.flat = PREPARE;
            }
            else{
                robot_left();
        }
        }
    break;

    case PREPARE:
        robot_backward();
        HAL_Delay(1000);//TODO trouver le bon temps
        robot_stop();
        robot_spin_cw();
        HAL_Delay(1000);//TODO trouver le bon temps
        robot_stop();
        State.flat = CHOOSE_SIDE; // Prêt pour le palier suivant
        select_sensors(ULTRASONIC_LEFT);
        return true;
    break;
    }
    return false;
}
