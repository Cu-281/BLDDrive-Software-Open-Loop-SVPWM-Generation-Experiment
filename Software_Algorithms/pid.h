#ifndef __PID_H
#define __PID_H
typedef struct {
	float Kp;
	float Ki;
	float Kd;
	float limiti;
	float limit_out;
	float lerror;
	float intergal;
	
} PID_typedef;

void pid_init(PID_typedef* PID,float Kp,float Ki,float Kd,float limiti,float limit_out);
float pid_use(float aim,float val,PID_typedef* PID);




#endif
