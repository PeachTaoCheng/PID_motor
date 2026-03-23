#ifndef __PID_H__
#define __PID_H__

#include "main.h"

typedef struct
{
    float kp;
    float ki;
    float kd;

    float error;
    float integral;
    float last_error;

    float target;
    float actual;
    float output;

    float output_max;
    float integral_max;
}PID_Struct;

void PID_Init(PID_Struct *pid, float kp, float ki, float kd, float output_max, float integral_max);
void pid_set_target(PID_Struct *pid, float target);
float pid_calc(PID_Struct *pid, float actual);
void pid_update(PID_Struct *pid, float kp, float ki, float kd);

#endif
