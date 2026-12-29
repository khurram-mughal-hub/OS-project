#ifndef ELEVATOROS_UI_H
#define ELEVATOROS_UI_H

#include "elevator.h"
#include "scheduler.h"
#include "request_queue.h"

void ui_init(void);
void ui_shutdown(void);
void ui_enable_line_input(void);
void ui_enable_key_input(void);
void ui_show_banner(void);
void ui_show_menu(void);
void ui_draw_live(Elevator *elevators, int elevator_count,
                  RequestQueue *queue, Scheduler *scheduler,
                  int served, double average_wait);
void ui_add_event(const char *text, RequestPriority priority);

#endif

