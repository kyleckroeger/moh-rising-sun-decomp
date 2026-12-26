#ifndef EATIMER_H
#define EATIMER_H

/* The thread that runs the timer functions (timerthread.cpp). Its messages: 0 runs the timers, 1 the vertical-retrace
   timers, 2 stops it. The enumerators' names are not known. */
enum TIMERMSG {};

void ttInit();
void ttKill();
void ttMsg(TIMERMSG message);
void ttDoTimerMsg();
void ttDoVTimerMsg();
void InitAlarm();

#endif
