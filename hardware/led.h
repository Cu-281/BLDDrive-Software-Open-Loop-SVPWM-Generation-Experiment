#ifndef __led_h
#define __led_h
#define ON 1
#define OFF 0
void led_Init(void);
void led_control(uint16_t x,uint8_t onoroff);
void led_turn(uint16_t x);
void led_turn1(uint16_t x);

#endif
