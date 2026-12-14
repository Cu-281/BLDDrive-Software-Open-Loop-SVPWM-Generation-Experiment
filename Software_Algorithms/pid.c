#include "stm32f10x.h"  // Device header
#include "pid.h"

void pid_init(PID_typedef* PID,float Kp,float Ki,float Kd,float limiti,float limit_out){
	PID->Kp = Kp;
	PID->Ki = Ki;
	PID->Kd = Kd;
	PID->limiti = limiti;
	PID->limit_out = limit_out;
	PID->lerror = 0.0f;
	PID->intergal = 0.0f;
}

float pid_use(float aim,float val,PID_typedef* PID){
	float r = 0;
	float error = aim - val;
	float P = error*(PID->Kp);
	
	PID->intergal += error*PID->Ki;
	if(PID->intergal > PID->limiti){PID->intergal = PID->limiti;}
	else if(PID->intergal < -PID->limiti){PID->intergal = -PID->limiti;}
	
	float D = (PID->Kd)*(error - PID->lerror);
	r = P + PID->intergal + D;
	
	PID->lerror = error;
	if(r > PID->limit_out){r = PID->limit_out;}
	else if(r < -PID->limit_out){r = -PID->limit_out;}
	return r;
}
