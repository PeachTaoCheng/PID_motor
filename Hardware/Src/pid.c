#include "pid.h"

void PID_Init(PID_Struct *pid, float kp, float ki, float kd, float output_max)
{
    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd;

    pid->error = 0.0f;
    pid->integral = 0.0f;
    pid->last_error = 0.0f;

    pid->output_max = output_max;
    // pid->integral_max = integral_max;
    pid->integral_max = output_max / pid->ki;
}

void pid_set_target(PID_Struct *pid, float target)
{
    pid->target = target;
}


float pid_calc(PID_Struct *pid, float actual)
{
    pid->actual = actual;
    pid->error = pid->target - pid->actual;
    pid->integral_max = pid->output_max / pid->ki;

    if(pid->error <= 10.0f && pid->error >= -10.0f){
    pid->integral += pid->error;
    if(pid->integral >= pid->integral_max)
    {
        pid->integral = pid->integral_max;
    }
    else if(pid->integral <= -pid->integral_max)
    {
        pid->integral = -pid->integral_max;
    }
    }
    else 
    {
        pid->integral = 0.0f;
    }   

    pid->output = (pid->kp * pid->error) + (pid->ki * pid->integral) + (pid->kd * (pid->error - pid->last_error));
    pid->last_error = pid->error;

    if(pid->output >= pid->output_max)
    {
        pid->output = pid->output_max;
    }
    else if(pid->output <= -pid->output_max)
    {
        pid->output = -pid->output_max;
    }

    return pid->output;
   }

void pid_update(PID_Struct *pid, float kp, float ki, float kd)
{
    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd;
}
